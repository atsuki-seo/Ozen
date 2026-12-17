# A key written twice is one error: `NAM014` for every field, key, axis, argument and name written twice (plan B1)

- Written: 2026-12-17
- Source: the owner's review of 2026-12-16 and 2026-12-17 (the criteria U1 to U7 and G1 to G7, and the answers Q1 to
  Q14, all as recommended). This plan carries U5 as widened ("a field, a key, an axis or an argument written twice is
  the same error everywhere; no place decides its own winner") and Q2 ("`NAM014 duplicateArgument` is widened to every
  place, is an error, and cannot be relaxed; the parts of `NAM003`, `TYP008` and `TYP017` that report a duplicate move
  to it; a diner's `allergies` are no longer merged"). Facts of the review outside the repository are cited as
  "findings" (its list of defects: L5, N8-4, N8-5, N8-6, N8-13, N8-17) and "the registry" (its table of the 53 places
  where something can be written twice); probes written for this plan are cited as "probe `b1now/NAME`", kept in a
  scratch folder, not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`, after plan A (`ozen-gate-exceptions.md`) and plan G
  (`ozen-docs-one-place.md`); the next plan, B2 (`ozen-safety-closed.md`), reuses this plan's code and fixed mark.
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, red-first, separation). The standing goals of the earlier
  plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes the language's checks. Every output that differs between the range start and `HEAD` is a
  `- Changed output:` line of §9 with its reason, and nothing else differs (`G-DU-SAME`); the folders the plan does not
  touch are listed in `G-DU-SURFACE`. No version changes: `0.9.0` is released at the end of plan B2 (D2).
- It has three parts, ordered by what they depend on (D4). **The fixed mark and the registry** (Phase 1): a table of
  codes whose severity no relaxation changes, read by `core/src/levels.c` and holding `NAM014` (D7), and a registry of
  every keyed place of the syntax, with a lint that wants a golden of a key written twice for each row (D8, D17).
  **The one check** (Phase 2): one function walks every parsed file and reports each key written twice as `NAM014`
  (D6, D10 to D13, D16). **What is read** (Phase 3): every reader of a keyed place reads the first written (D9), and
  the plan's sweep of duplicate mutants finds no safety judgement that disappears silently (D17). Phase 4 audits and
  ends.
- Each task ends in a command whose result decides it. The goals `G-DU-*` (§5) check only what the plan reaches; they
  run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1); this plan
  adds one, `G-CORE-DUPLICATES` (lint).
- §2 has 18 decisions, all **[decided]**: 10 settled by the owner's answers or the repository's rules, and 8 (D7 to
  D13, D16) decided by the owner as recommended on 2026-12-17, with no question asked one by one; each keeps its
  alternatives and the tasks whose content it changes (§7). P0-1 checks them again against the facts at the range
  start.
- The independent audit of the draft (24 findings, all taken; §5.3, end) made `action.variant` a keyed `EACH` field,
  rewrote the sweep's kinds, moved the annotations' check to where a `property` is resolved, replaced the bundle's
  round trip by a refusal, added the layer check's exclusion of D13, and added seven existing goldens to §4.8.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the not-run list, the phase gates, the changed outputs and the end.
- Words: a **keyed place** is a construct whose children are told apart by a key the writer chooses (a field's name in
  a declaration, a record's key, a type argument's axis, a call's argument name, a parameter's name, a name a block
  binds); the **key** is that text; a key is **written twice** when two children of one keyed place have the same key.
  The **registry** is `core/src/fields.def`, `core/src/estimate_fields.def`, `core/src/annotations.def` and the new
  `core/src/keys.def` together (D8). A **fixed** code is one whose severity no relaxation lowers or hides (D7).

---

## 1. Goal and scope

**Goal.** Writing the same field, key, axis, argument or name twice in one place is the same error everywhere:
`NAM014 duplicateArgument`, which no flag, annotation or options block lowers or hides, at the second occurrence. No
place keeps the first, the last or both silently any more, so a second `diners:` cannot drop an allergic diner, a
second `doneness:` cannot make raw chicken done, and a second `leaves:` cannot drop the raw-meat dirt. A lint ties
every keyed place of the syntax to a golden that writes its key twice, so a new syntax cannot add a place that is not
checked.

### In scope

- **The 45 language rows of the registry** (the findings' 53 places: 12 where the first wins, 7 where the later wins,
  5 that merge, 15 with some diagnostic, 14 other or unchecked; the 8 of them that are CLI flags are plan C's): each
  is a keyed place of `core/src/keys.def` or a row of the field tables, and each gives `NAM014` (D6, D10 to D13).
- **The findings L5** (a dish's field twice), **N8-4** (`diners:` twice), **N8-5** (`initial:` twice and an axis twice
  in one `initial`), **N8-6** (`Chicken<doneness: raw, doneness: done>`), **N8-13** (`Pot { count: 1, count: 3 }`, a
  kitchen's resource listed twice), **N8-17** (`leaves:` twice).
- **The moves of Q2**: the duplicate parts of `NAM003 rebind` (parameters, ingredients lines, `let (a, a)`),
  `TYP008 axisDefinition` (an axis value twice), `TYP017 annotationTarget` (two serving annotations) and `NAM013
  unknownArgument` (`Allergen<kind: a, kind: b>`) move to `NAM014`; each code keeps its other uses (D6).
- **A diner's `allergies` written twice** is `NAM014`, not merged (Q2, D14).
- **The fixed mark** for a code (D7), built so that plan B2 adds the `SYN` errors, the `MAC` limits and the safety
  material to the same table.
- **The gate of R8.4.3**: the registry × duplicate goldens lint (`G-CORE-DUPLICATES`, commit time), and the plan's
  sweep of duplicate mutants (`G-DU-SWEEP`, by hand; plan B2 makes the safety sweep a CI goal).

### Out of scope (why)

- **The CLI's flags written twice** (N8-10: `--options` twice and the other value flags, `--allow X --deny X`,
  `--emit` twice): plan C. This plan changes the language's syntax only.
- **Safety closed by structure** (Q1: a safety material that does not resolve is "cannot judge"; `SYN` errors and the
  `MAC` limits fixed; a dependency's errors as one line, Q3; the std's ingredients shadowed, Q4; the allergen dirt from
  the trait, Q5): plan B2. This plan's fixed table holds `NAM014` only; B2 adds its rows (D7). A dependency's `NAM014`
  is shown in the meantime as a fixed diagnostic is (D15).
- **A module's declaration written twice** (`NAM004` at `core/src/resolve.c:463`) and **`extend ingredient` written
  twice** (`EST006`): two declarations, not a key inside one construct; unchanged (D6, D13).
- **`PKG014 checkCodeDuplicate`** (one check code given to two `check` lines): two keys with the same value, not one key
  written twice; unchanged.
- **The same name in two of an options' `allow:`, `warn:` and `deny:`** (`NAM014` at `core/src/sema.c:3151`): already
  `NAM014`; unchanged.
- **A plate that names a value twice** (`plate … { x, x }`, `LIN001 doubleUse`): a use of a value twice, not a key;
  unchanged (S42).
- **A related span that points at the first occurrence**: `related` has the kind `via` only
  (`core/src/render.c:311`–`:317`); a new kind is a change of `schemas/`, left to the candidate C3 of
  `plans/ozen-authoring-support.md`.
- **`EST010`, `EST012`, `nominalCutSize` and `Hardness`** (Q9 removes them): plan G removed them all before this plan
  started; nothing of `EST012` is left to move (D13).
- **The sources the CLI and the bindings compose** (`<options>` from `--cooks`, `--servings` and the other flags beside
  an options block, `cli/src/main.c:626`–`:690`; `<kitchen>` and `<options>` copies of a block a binding names,
  `core/src/defcheck.c:1414`–`:1430`): the walk skips them, since the precedence of a flag over a block's field is
  plan C's rule, and checks the files they were made from (S74).
- **Two levels for one name on one target** (`@allow(a) @warn(a)`): two annotations, not one key written twice; the
  innermost-wins rule of `reference/language.md` decides; unchanged.
- **The safety sweep as a standing goal** (`G-CORE-SAFETY-SWEEP`, R8.4.3): plan B2. This plan runs its duplicate part by
  hand (`G-DU-SWEEP`).
- **The version and the release**: no bump; `0.9.0` at the end of B2 (Q7, D2).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits (`G-REPO-SEPARATION`,
  `scripts/separation-rules.txt`: a commit that touches `tests/golden/*.out` touches no file of `core/src`, `phrases`
  or `stdlib`); a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`); a golden green
  when added is a commit of its own, named in `scripts/red-first-exceptions.txt` in a later commit with the reason in
  the form plan A gave the file (Q11: why it cannot be written to fail first). (2026-12-17, settled by the repository's
  rules and plans 7 and 8.)

### D2. Version and release [decided]

- **Decision:** `VERSION`, `stdlib/package.ozen` and `estimates/package.ozen` do not change; the std and the estimates
  package gain no definition (§3: neither writes a key twice). The changed behaviour is released in `0.9.0` at the end
  of plan B2. (2026-12-17, the owner's Q7.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-DU-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-DU-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file, in
  the line form plan A leaves the script (G7: no `* | PATH` line without a pattern; P0-1 reads it). `G-DU-SURFACE`
  wants no change in the folders the plan does not touch and, in `core/`, none outside §4.10's files. `G-DU-TIME` and
  `G-DU-PUBLIC` are plan 8's forms; when plan A's §5.1 made standing goals of the time and of the personal paths
  (R8.4.3), P0-1 replaces these two blocks with a line naming A's goals, which `G-DU-PUSH` then runs. (P0-1, 2026-12-17:
  A made `G-CORE-SPEED`, against the newest tag, and `G-REPO-PUBLIC`; §5's rows of `G-DU-TIME` and `G-DU-PUBLIC` run
  them.) The plan's goals
  run by hand at the tasks and the phase gates and leave with this file; the one standing goal it adds is
  `G-CORE-DUPLICATES` (D17). (2026-12-17, the form of plans 7 and 8, which ran green through their gates.)

### D4. Order of the stages [decided]

- **Decision:** the fixed mark and the registry (Phase 1: D7, D8) → the one check (Phase 2: D6, D10 to D13, D16) →
  what is read and the sweep (Phase 3: D9, D17) → the audit and the end (Phase 4: D18). Each phase ends at a gate
  (D1). (2026-12-17, the overview's rule "order the work by what it depends on": the check reports a fixed code, so
  the mark comes first; the lint reads the registry the check walks; the readers' change is visible only once every
  duplicate is an error, and the sweep measures the last state.)

### D5. What plan B1 does and leaves [decided]

- **Decision:** the rows of the registry and the findings of §1 "In scope" are fixed with their goldens; their changed
  outputs are lines of §9. The items of §1 "Out of scope" are left as they are and named in §8 where a person decides
  them. (2026-12-17, the review's split of R8.6: B1 is the language's syntax, C the CLI, B2 the safety material.)

### D6. One code: `NAM014`, an error, fixed; what the other codes keep [decided]

- **Decision:** a key written twice in a keyed place is `NAM014 duplicateArgument`, severity error, fixed (D7), at the
  second occurrence and at each later one, with the arguments `[OWNER, KEY]` (S3). The code keeps its name and number
  (a name is part of the output's contract, `core/tests/diag-names.txt`); no code is added, so `G-CORE-DIAG-APPEND`
  and the retired list are untouched. The duplicate parts of four codes move to it, and each code keeps its other uses,
  so none is retired (`core/src/diag_retired.def` unchanged):
  - `NAM003 rebind` (`bind`, `core/src/resolve.c:1244`, `:1246`): its duplicates are an ingredients line's name
    (`:1376`), a parameter's name (`bind_params`, `:1548`) and a name twice in one `let (a, b)` (`:1417`); its other
    use, a `let` that binds a name already bound (`:1408`, `:1417`; `names/let-rebind`,
    `control/untaken-checks`), stays.
  - `TYP008 axisDefinition`: an axis value written twice is reported today only by chance, as `"unreachable"` for the
    later values (`core/src/state.c:1522`); its uses "contradiction" (`:1496`) and "unreachable" for a value no action
    reaches stay.
  - `TYP017 annotationTarget`: its duplicate is a second serving annotation on one place (`core/src/defcheck.c:1368`,
    `USE_SERVING && *serving > 0`; D12); its other uses (an annotation on a target it does not take, `:1369`;
    `@useWithin` on a label's food, `core/src/sema.c:6050`; `@sameVessel` unmet, `:6163`) stay.
  - `NAM013 unknownArgument`: its duplicate is a slot of `Allergen<…>` already taken (`enum_args`,
    `core/src/defcheck.c:201`–`:204`); its other uses (an unknown name, a positional argument too many, an unknown
    field of a record, of an options block or of a kitchen's construct, a named argument of a built-in) stay.
  The existing `NAM014` sites keep their outputs: a call's argument (`core/src/sema.c:4544`, `:7442`), a value's
  argument (`core/src/state.c:2006`), an annotation's argument (`core/src/defcheck.c:1324`), `minDoneness` in one
  `props` (`:1534`, removed in favour of the one check with the same output) and a name in two of `allow`/`warn`/`deny`
  (`core/src/sema.c:3151`). (2026-12-17, the owner's Q2; the uses that remain were read at writing, §3.)

### D7. The form of the fixed mark [decided]

- **Decision:** a table `core/src/diag_fixed.def` of rows `OZNI_DIAG_FIXED(CODE, "REASON")`, one per code,
  included by `core/src/levels.c`, which treats a diagnostic of a listed code as it treats `SAF` today (`levels.c:355`:
  no relaxation lowers or hides it, the relaxation that tries gives `SAF002 fixedSeverity` at the annotation or at the
  start of the file, and a dependency's error of the code is not hidden, `:374`). B1's table holds one row, `NAM014`.
  The row form is by code; plan B2 lists the `SYN` errors and the `MAC` codes the same way, or adds a category row form
  if it needs one. `scripts/check-tables.py` refuses a row whose code is not a live code of `core/src/diag_codes.def`;
  `tools/refgen/refgen.py` prints `- Fixed: yes` under the severity of each listed code and of each live `SAF` code
  whose default severity is error or warning (`levels.c:355` leaves out an info, so not `SAF002`) in
  `reference/diagnostics.md`; a unit test in `core/tests/unit/test_levels.c` asserts the table's codes (B2 extends it
  for `SYN` and `MAC`, R8.4.3). The per-diagnostic mark of plans 6 and 7 (`ozni_diag.fixed`, `core/src/ctx.h:31`, set
  by `report_kept` and `fixed_at`) stays for the diagnostics that are fixed only in a context (a diner's allergy, the
  std's `Allergen`'s argument). (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) set `ozni_diag.fixed` at each site that reports `NAM014` (plan 7's D9 form): no new table, but
  every new site must remember the mark, and B2 would repeat it for every `SYN` and `MAC` site. (b) a fifth column of
  `OZNI_DIAG` in `core/src/diag_codes.def`: one place per code, but every reader of the registry (`check-tables.py`,
  `check-diag-registry.sh`, `rules_core.py diag-registry`, `refgen.py`, `check-severity-table.py`, the bindings' code
  tables) changes, and the append-only rule of `G-CORE-DIAG-APPEND` reads the row's text.
- **Reason:** a code-level table is one fact in one place (U3), covers every present and future site of the code, and
  is the place B2 needs for whole categories; the context-level mark keeps its narrower job.
- **Tasks it changes:** P1-1.

### D8. The one check and the registry [decided]

- **Decision:** one function, `ozni_check_keys` in a new file `core/src/keys.c` (layer `check`), walks every
  file the user wrote or a package holds (the project's modules, the dependencies', the std, the estimates package, a
  file given to `--options` or `--kitchen`, a package manifest, a bundle file) once, after parsing and before
  `ozni_defcheck`'s declarations (`core/src/defcheck.c:1814`), and reports each key written twice in a keyed place.
  It skips the sources the CLI and the bindings compose (`<options>`, `<kitchen>`, and the copies `copied()` skips,
  `core/src/defcheck.c:1829`), so a key is reported once, at the file it was written in. The places come from the
  registry:
  - `core/src/fields.def` and `core/src/estimate_fields.def` gain a sixth column, `ONCE` or `EACH`: a declaration's
    field is `ONCE` (one per owner, whether written as `name: value` or as `name { … }`, which are one key), except
    `action.variant`, keyed by the variant's name (`stdlib/prelude.ozen:719`–`:735`'s `cookRice` has three; 14 actions
    of the repository have two or more), and the lines of an action's and a variant's `leaves:`, keyed by their dirt
    and target (D10; `defs/kind-leaves-lines` writes three), which are `EACH`.
  - `core/src/keys.def` (new) has a row `OZNI_KEYS(NAME, CONTAINER, CHILD, KEY, OWNER)` for each keyed place the field
    tables do not hold (a record's keys, a construct's keys, type arguments, call and annotation arguments, parameters,
    the names of `let (…)`, ingredients lines and blocks, serve blocks, an options block's fields, a kitchen's entries
    and calibration keys, a type's fields, enum and axis values, `finer` groups, `check` names, import names, a dish's
    concentration keys, part names, a bundle file's header fields, the set-like lists of D10), with the rule that names
    the owner of `NAM014`'s first argument (§4.1's table), and a row `OZNI_UNKEYED(KIND, "REASON")` for each node kind
    of `OZNI_NODE_KINDS` (`core/src/ast.h:7`–`:18`) that is neither a child of a row nor a child the field tables
    hold, with the reason it has no key (an operator's operands, a value, a statement).
  - `core/src/annotations.def` gains a column `ONCE`, `GROUP_SERVING`, `GROUP_VESSEL` or `BY` (D12; a bare token, since
    `scripts/check-lang-items.py` reads the table's string literals).
  The check reports through one helper. Three checks stay where they are because they need a name resolved, and call
  the helper: a positional and a named argument that fill one slot (the callee's signature: `core/src/sema.c:4544`,
  `:7442`, `core/src/state.c:2006`, `core/src/defcheck.c:1324`, `:204`), and an annotation written twice
  (`core/src/defcheck.c`'s `annotation()`, which resolves a `property` that stands for an annotation, such as
  `property whileHot = serveWithin(0..5 min)`, `:1342`–`:1351`, before it knows the annotation's mark). A named argument
  written twice is reported by the walk only, and the call sites skip it. `G-CORE-DUPLICATES` (D17) wants, for each row,
  a golden that writes the key twice and expects the code. (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) a check in each reader (the present form, widened): 40-odd sites, each with its own loop,
  which is how the places came to disagree. (b) the check in the parser (`core/src/parse.c`): one pass, but the parser
  reports only `SYN` and has no registry of fields; a `NAM` code from it would cross the stage order of
  `core/src/check.c`. (c) the registry as one new table that repeats the fields of `fields.def`: two lists of the same
  fields (U3).
- **Reason:** one walk over one registry is the "one function" of Q2 and R8.4.1; putting the column in the field tables
  keeps one row per field; listing the unkeyed kinds with a reason makes a new node kind a decision the lint asks for.
- **Tasks it changes:** P1-2, P2-1, P2-2.

### D9. What the later stages read after a key written twice [decided]

- **Decision:** every reader of a keyed place reads the first written, through the accessors `field_first`
  (`core/src/sema_int.h:741`) and a new `ozni_key_first` for records, type arguments and the other keyed children;
  the readers that keep the last, merge or read both change (§4.3 lists them with their lines). The result is already
  an error (`NAM014`, fixed); one reading makes the diagnostics behind it the same at every place: a kitchen's entry
  written twice is one resource, a concentration key written twice is judged once, the first `diners:` is the one the
  safety checks read (so a first diner without allergies and a second with them give no `SAF004` behind the
  `NAM014`, S50). (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) leave the readers as they are: the error decides the result, and the plan touches fewer lines,
  but the secondary diagnostics keep the 53 places' different rules (a later `diners:` still hides the allergic diner
  behind the error, resources are listed twice in the schedule). (b) read none of the occurrences: a reader sees the
  key as not written, which for the safety material is plan B2's "cannot judge" (Q1) and would make B1 depend on B2.
- **Reason:** U1 and U3 ask for one rule; reading the first is what most places do already (the registry's 12 first,
  against 7 last and 5 merged).
- **Tasks it changes:** P3-1.

### D10. A value repeated in a list that means a set [decided]

- **Decision:** a list whose items form a set is a keyed place whose key is the item: the names of a `NAMES`
  field (`axes:`, an ingredient's `leaves:`, `modes:`, `traits:`, `extends:`, `separates:`, `absorbs:`), an
  ingredient's, trait's or kind's parents (the same type written twice with the same arguments:
  `Allergen<egg>, Allergen<egg>`), an import's names (`import m.{cup, cup}`), `smallTools` (read as membership only,
  `small_tool`, `core/src/sema.c:3788`–`:3808`), the lists of an options block whose items are names (`allow`, `warn`,
  `deny`, `prefer`) and a diner's `allergies` and `picks`, the names of one `@allow`, `@warn`, `@deny` or `@expect`
  (`@allow(a, a)`), a `has` type argument with the same value twice, and an action's `leaves:` lines with the same
  dirt and target. Each repeat is `NAM014`. Lists whose items count stay as they are: a plate's items (`LIN001`), an
  action's `uses` requirements, a call's list argument, and the positions inside one `@source` (S41). (Decided by the
  owner, as recommended, 2026-12-17.)
- **Alternatives:** leave the set-like lists alone: a repeat changes nothing a set means (the registry calls
  `Allergen<egg>` twice and `leaves: rawMeat, rawMeat` "harmless"), so U5's "drops nothing" holds without an error.
- **Reason:** U5 as widened asks for the same diagnostic wherever something is written twice; a repeat in a set is most
  often a typing slip for another value (`leaves: rawMeat, rawMeat` for `rawMeat, rawEgg`), which an error shows. One
  input of the repository repeats a set's item, `config/severity-same-list` (`deny: [unended, unended]`), whose output
  changes (§4.8).
- **Tasks it changes:** P1-2, P2-1, P2-2.

### D11. Names bound twice inside one construct: a kitchen's entries and a menu's serve blocks [decided]

- **Decision:** a kitchen's entry name written twice, in one section or across `places`, `tools` and `tableware`
  (`NAM004` at `core/src/defcheck.c:1632` today, with both entries kept as resources), is `NAM014` with the arguments
  `[KITCHEN, ENTRY]` (Q2 names the kitchen). A serve block's name written twice in one recipe or menu (`NAM004` at
  `core/src/sema.c:9141`) is `NAM014` too, with `[RECIPE, SERVE]`. `NAM004` keeps the declarations of a module
  (`core/src/resolve.c:463`). A parameter and an ingredients line of the same name, or a `let` and either, are two
  places binding one name and stay `NAM003` (S25). (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** keep `NAM004` for the serve blocks (a serve block is a named definition, like a declaration), and
  move only the kitchen's entries that Q2 names.
- **Reason:** both are a name chosen by the writer inside one construct, which is what `NAM014` now means; `NAM004`
  then means one thing, a module's declaration written twice.
- **Tasks it changes:** P2-1, P2-2.

### D12. Annotations written twice on one target [decided]

- **Decision:** each annotation of `core/src/annotations.def` has a repeat mark, and `annotation()` of
  `core/src/defcheck.c` reports a second one on one target through D8's helper, after it has resolved a `property`
  that stands for an annotation (`property whileHot = serveWithin(0..5 min)`, and the std's `whileWarm`, `piping`,
  `justBeforeServe`), so a property counts as the annotation it names:
  - `ONCE`: `unattended`, `deprecated`, `needs`, `group`, `useWithin`, `vessel`, `fixed`, `supplied`, `lines`, `cue`.
    A second on one target is `NAM014` with `[TARGET, ANNOTATION]`; this replaces the
    `TYP025 recordMark ["supplied", "duplicate"]` and `["lines", "duplicate"]` of today
    (`core/src/sema.c:8559`–`:8562`, `:8588`–`:8591`), and `TYP025` keeps its other reasons. It holds with the record
    checks off too (`record/marks-off` and `record/marks-off-record` become errors, §4.8).
  - `GROUP_SERVING`: `serveWithin`, `keepWarm`, `chilled`, `frozen` (a place takes one of them,
    `reference/language.md:2005`); `GROUP_VESSEL`: `sameVessel`, `newVessel` (the later wins today,
    `core/src/sema.c:6146`–`:6151`). A second annotation of one group on one place, the same or another, is `NAM014`
    with `[TARGET, ANNOTATION]`, in place of the serving group's `TYP017`.
  - `BY`: `allow`, `warn`, `deny`, `expect` (keyed by their name argument), `source` (keyed by the source's name as
    written, or none, and the set of its positions `step:`, `ingredient:`, `stage:`, `note:`; the positions inside one
    `@source` may repeat, `@source(step: 1, step: 3)` covering two lines as in `record/coverage-uncovered`),
    `notRecorded` (keyed by its kind and position). Two with the same key are `NAM014`; with different keys they are
    not duplicates (`record/position-several`, `record/source-undefined`, `record/not-recorded-twice`).
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) only the same annotation twice is `NAM014`; two different serving annotations stay `TYP017`
  (a conflict of meanings rather than a repeat). (b) leave `TYP025`'s "duplicate" as it is (a record's mark has its
  own code), and report the record's marks only with the record checks on.
- **Reason:** the place holds one timing, so a second is a second value for one key; `TYP025`'s "duplicate" is the
  same rule under another code, which U5 asks to remove.
- **Tasks it changes:** P1-2, P2-1, P2-2.

### D13. Keys written twice in the estimates' places [decided]

- **Decision:** a key written twice in an `estimates { … }` section (`thickness:` twice, `heating` twice) or in
  the record of a project's `riseTime` or `evaporationRate` is `NAM014`, an error, with the estimates
  on and off alike, as a name that does not resolve in a section is `NAM001` on and off (plan 7's D10). The duplicate
  parts of `EST003 unknownEstimatesField` (`core/src/estimate_check.c:426`–`:433`, a key of `riseTime` or
  `evaporationRate` written twice) moves to it, and `EST003` keeps its other uses (re-decided in the campaign, 2026-12-17; plan G retired `EST010` and `EST012` and removed `Hardness` and `nominalCutSize` before this plan started).
  The estimates read the first (D9). `EST006` (two sections for one ingredient, two `extend ingredient`) stays: two
  declarations. `G-API-ESTIMATES-LAYER`'s `--blank-input` run blanks the sections and keeps a diagnostic of the
  language only with the program (`scripts/check-estimates-layer.py`'s `core_lines`, `:461`–`:470`), so its `blocked`
  (`:574`–`:586`), which already leaves out an annotation's and a `SYN` diagnostic in a section, leaves out a `NAM014`
  in a section too, with its reason in `docs/gates.md`; `reference/estimates.md`'s row of `EST003` loses "written
  twice". (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** the estimates' places keep their own codes (`EST003` warnings, neither value used, plan 8's S52), and
  the walk skips them; a duplicate in a section with the estimates off then gives nothing, since the estimates' checks
  do not run (`core/src/run.c:229`), and the layer check is unchanged.
- **Reason:** the error is decided by the text, not by an estimate, so it is a rule of the language and does not break
  "an estimate never decides an error"; one code for one fault is U5. The cost: five goldens of plans 5 and 8 change
  from a warning to an error (§4.8), plan 8's S52 is replaced, and the layer check gains one exclusion.
- **Tasks it changes:** P2-1, P2-2.

### D14. A diner's allergies and the options [decided]

- **Decision:** a field of an options block written twice (`diners:`, `cooks:` and every other field of the std's
  `Options` or a project's options type) and a key of a record or construct written twice (`Diner { allergies: [],
  allergies: [wheat] }`) are `NAM014`; a diner's `allergies` are no longer merged (`ozni_sema_person_allergic`,
  `core/src/sema.c:7797`–`:7810`). The flags' options still override the block's, which is plan C's CLI rule.
  (2026-12-17, the owner's Q2.)

### D15. A dependency's `NAM014` [decided]

- **Decision:** a dependency's `NAM014` is shown to the project that uses it, as `levels.c:374` shows a dependency's
  fixed error today (plan 6's D21, plan 7's D9). Plan B2 replaces the dependency's errors with one line (Q3); until
  then the error is shown at its place in the dependency's file. (2026-12-17, a consequence of D6's "fixed" and of
  `levels.c`'s present rule; Q3 is B2's.)

### D16. The words of `NAM014` [decided]

- **Decision:** the phrase `diag-duplicate-argument` becomes `{ $arg2 } of { $arg1 } is written twice`
  (`phrases/en.ftl:277`) and `{ $arg1 } の { $arg2 } を 2 回書いています` (`phrases/ja.ftl:288`), since the key is no
  longer only an argument; `reference/diagnostics.md` and `reference/ai-guide.md` follow by `tools/refgen/refgen.py`.
  The name `duplicateArgument` stays (the text and SARIF outputs print the name's words, `duplicate argument`; §3).
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** keep `The argument { $arg2 } of { $arg1 } is given twice`, which reads oddly for a field or an
  annotation (`The argument diners of Options is given twice`).
- **Reason:** the message says what the code now means; the name is the output's contract and stays.
- **Tasks it changes:** P2-2.

### D17. The gates: the lint, the goldens, the sweep and plan A [decided]

- **Decision:** the rule outlives the plan as one lint and the goldens:
  - `G-CORE-DUPLICATES` (gate `lint`, R8.4.3's row for U5): `python3 -B scripts/rules_core.py duplicates` reads the
    registry and `tests/golden/duplicates/`, and wants (a) for each owner of the field tables, a golden
    `tests/golden/duplicates/fields-OWNER` (dots of the owner as dashes; `package` a folder) whose expected output has
    `NAM014 duplicateArgument` with the field as its second argument, for each `ONCE` field and once for each `EACH`
    field written with the same key; (b) for each row of `core/src/keys.def`, a golden `tests/golden/duplicates/NAME`
    with the code; (c) for each annotation, a mark, and for each `ONCE`, `GROUP_SERVING` and `GROUP_VESSEL`
    annotation a `NAM014` line naming it in `tests/golden/duplicates/annotations`; (d) every kind of `OZNI_NODE_KINDS`
    named in `core/src/keys.def` at least once (as a child or container of a row, or as unkeyed with a reason) or held
    by the field tables (`Field`, `Section`, `Marker`, `Uses`, `Takes`, `Variant`, `Steps`); (e) no row whose container
    or child kind `core/src/ast.h` lacks (G7: a dead row fails). It reads text only (no build), under one second
    (S62). Its self-tests are cases of `scripts/test-rules-core.sh`, an empty input among them
    (`G-REPO-SELFTEST-COVERAGE`). Until its goldens exist it is a row with the gate `plan:plans/ozen-duplicates.md`
    (P1-2); P2-2 moves it to `lint`.
  - The sweep of duplicate mutants is a plan goal, `G-DU-SWEEP` (§5); plan B2 builds the standing safety sweep
    (`G-CORE-SAFETY-SWEEP`, CI) and takes this plan's mutation kinds into it.
  - The lint is written on the `scripts/rulelib.py` that plan A leaves (the last line counts the objects checked and an
    empty input fails, R8.4.3 "G2"). This plan starts after A (Q14); if it starts before A, P1-2 builds the lint on the
    rulelib of the range start (`N checks, 0 failed`, with `r.ge1` on the rows read), and A's change of the line form
    carries it as it carries every `rules_*.py` subcommand.
  (2026-12-17, R8.4.3 and the brief of plan B1; Q12 allows the lint at commit time.)

### D18. The end [decided]

- **Decision:** the end commit records the result in §9, moves this file to a line of `plans/README.md`, removes the
  overview's item, and leaves `G-CORE-DUPLICATES` at `lint`; no row with the gate `plan:plans/ozen-duplicates.md`
  remains in `ci/goals.tsv`. (2026-12-17, the overview's rule for a plan's end.)

---

## 3. Facts (2026-12-17, at writing; taken again by P0-1 at the range start)

- **At the range start** (P0-1, `7bcf5971`): plans A and G ended (`plans/README.md` names both). The line numbers below
  are `7afe2769`'s; A changed only the gates and G the documents, the std's two unused definitions, `@group` on an
  ingredient line and the estimates' unused data, so each task finds a place by its name. What moved: every subcommand
  of `scripts/rules_*.py` ends `NAME: N items, F failed` and fails on 0 items, and a `want` over a collection takes
  `of=` (`G-REPO-RULES-COUNT`); `scripts/compare-outputs.py` refuses a `--changed` line of context `*` whose reason is
  not `except REGEX:`, `info-only CODES:`, `same-diff:` or `mask REGEX:`; a dead line of any exception list fails
  (`G-REPO-EXCEPTIONS`), and a line of `scripts/red-first-exceptions.txt` is `SHA cannot fail first because REASON`;
  A's standing `G-CORE-SPEED` and `G-REPO-PUBLIC` replace `G-DU-TIME` and `G-DU-PUBLIC` (D3); plan G retired `EST010`
  and `EST012`, removed `nominalCutSize`, `Hardness`, `ChocolateSauce` and `beforeMelts` and the goldens
  `estimates/cut-size-*`, so D13 moves `EST003`'s duplicate part only (re-decided); the estimates are `0.5.0`, which
  this plan leaves (D2); `G-DOCS-ONE-PLACE` and `G-DOCS-LINKS` hold the documents (a rule goes to `reference/`, not to
  `docs/concept.md`). No other fact of this section contradicts a decision of §2.
- **Found by P1-1 and P1-2.** `check-gates.py lists` wants a goal of a plan gate to carry the plan's prefix, so the
  lint's row is `G-DU-DUPLICATES` (gate `plan:plans/ozen-duplicates.md`) until P2-2 replaces it with
  `G-CORE-DUPLICATES` at `lint` (D17, §5.1, P4-3's grep name the standing name). `OZNI_NODE_KINDS` has 102 kinds, not
  95. `G-CORE-LIBC-CALLS` counts a macro no file defines as a call, so `core/src/defcheck.c` holds a `[[maybe_unused]]`
  table `key_rows` of `keys.def`'s rows and `unkeyed_kinds` (the compiler refuses an unknown kind or rule); P2-2 moves
  it to `keys.c`. `keys.def` has 42 rows of `OZNI_KEYS` (23 golden names) and 54 of `OZNI_UNKEYED`; a row's container
  is its child's direct parent; `Record`/`Entry` are two rows told apart by their owner; `action.variant` is the field
  table's `EACH`, not a row (the lint wants `fields-action`). The lint does not tell `ONCE` from `EACH` (a field needs
  one `NAM014` line naming it). `G-CORE-UNIT-LIST` did not see a unit test missing from `tests.def`; `unit-list` now
  wants every `test_` function of `core/tests/unit/*.c` listed (its case first). `debug fields` prints the 70 rows of
  `fields.def` only, and neither debug mode takes a file, so the two goldens are folders (`args`, `expected.out`).
  `reference/diagnostics.md` names the fixed table and marks `- Fixed: yes` (6 lines); `reference/ai-guide.md` does
  not change. The language's two sentences on the fixed diagnostics are in the safety paragraph and after the
  annotations' table.
- **Found by P2-1 and P2-2.** The walk runs in `ozni_project_load` (`core/src/resolve.c`), after `collect_sections` and
  before `ozni_defcheck`, so a named argument written twice now stops `debug definitions`, `debug entry`, `render`
  and `bundle` at the load's error (`check`'s output is the same); the span is the second node whole (several lines
  for a section, a serve, a variant or an ingredients block). `--options FILE` and `--kitchen FILE` reach the core only
  as the composed `<options>` and `<kitchen>`, so their `NAM014` is at `<options>:L:C`; the same file given as a file
  to check is walked and its copy skipped. The composed sources skipped: a binding's copy (`ozni_config_copied`) and
  the flags' block (`cli` in `<options>`, or a second options block, as `find_config` tells them). `keys.def` gained
  `("finer", Enum, Finer)`, which the std writes. `core/src/run.c` and `core/src/sema_int.h` changed to drop `nlines`,
  which served only a second `@lines`; `core/CMakeLists.txt` did not change (it globs the sources). Beyond §4.8:
  `dish/unknown-field` (bare `liquid` and `liquid: true`), `defs/annotation-targets` (`@serveWithin @frozen` on a let),
  `actiondef/signature-until` (its output writes `firmness` twice, so `debug definitions` stops: P3-1 mends its input
  so the golden shows the signature again). Green at the parent besides the four of §5.2: `annotation-arguments`,
  `syntax-first`, `bundle-refused`. `check` merges a diagnostic reported twice (`ozni_sema_report_once`), so S20's
  break (the walk and a call site both report) shows in `bundle`, not in `check`. `duplicates/ingredients` writes the
  same amount twice, since `G-CORE-PROPS`' `display_only` reverses the ingredients' lines. The goldens run no `build`
  (it writes `out/` into the golden's folder); `G-API-EMIT-SAME` covers S9's build.
- **Found by P3-1 and P3-2.** `ozni_key_first` (`keys.c`) replaced `ozni_key_named_before` at its seven callers; a
  state argument's key is its axis for `:` and its written text for `has` (`>=`, `<=`, `!=`, `lacks` are no key);
  `ozni_annotation_first` (`defcheck.c`) shares D12's judgement with the readers. Readers beyond §4.3 found by the
  accessors: `contains_prop`, `food_axes`' `axes:`, five readers of `uses` lines, `next_member` (not for `leaves`,
  which is `EACH`), the parameters' binding (`call_composite`, `eval_make`), the manifest's `record`, the bundle's
  header (`load_bundle`'s `from`, `std`, `estimates`). `lookup_local` is unchanged: an ingredients line written twice
  in one block is tracked and not bound (`LIN006` at the second), a parameter written twice binds its first name, and
  a parameter beside a line of the same name binds the line, as before (S25, S80). Not reading a second ingredients
  block leaves a name written only there unbound with no diagnostic of its own (no `NAM001`, and a judgement of a
  food mixed with it, `SAF007` in `duplicates/ingredients`, is lost); `NAM014` stays, so the sweep counts no silent
  loss (§8). Outputs that changed beyond §4.8: `defs/annotation-forms` (the first `@useWithin`, no time, sets no use
  limit), `duplicates/fields-kitchen` with `--kitchen` (a second section adds no resource), `duplicates/options` (the
  first `estimates: on`). The sweep found nothing at P3-2: `sweep: 328 cases, 401 mutants, 0 silent, 0 without
  NAM014, 1 syntax` (it was 0 and 0 at the end of Phase 2 too; §3's 37 and 384 are `7afe2769`'s). S68's break of the
  table (a row out) leaves an empty array that does not build; the check replaced the row's code instead.
- **Found by P4-1.** `keys.def` has 44 rows of `OZNI_KEYS` and 52 of `OZNI_UNKEYED`; the walk keeps a stack of its own
  sized to the largest file's nodes.
- Taken at `7afe2769` (`ozen 0.8.0`, the estimates `0.4.0`) with `scripts/build-core.sh --only core-gcc-release` in a
  worktree; the probes are the findings' inputs run again on that build (same outputs as the findings), and the
  audit's probes of the draft.
- **The places today** (a read of `core/src` for this plan; the registry's rows with their lines):
  - First wins, silently: a dish's field (`dish_field`, `core/src/ledger.c:476`–`:484`), `initial:` (`field_first` at
    `core/src/state.c:35`, `core/src/sema.c:822`, `core/src/state.c:1441`), an ingredient's `leaves:`
    (`core/src/state.c:11`, `core/src/sema.c:3666`), `axes:` (`core/src/state.c:25`), a second `props {}`
    (`ozni_sema_section_field`, `core/src/sema.c:743`–`:752`), `density` twice, a second `parts {}`, an action's
    `takes` (`takes_in`, `core/src/sema.c:1442`), the booleans (`field_on`, `core/src/sema_int.h:751`), a record's or
    construct's key (`ozni_sema_entry_field`, `core/src/sema.c:2680`–`:2694`; `Pot { count: 1, count: 3 }`), a type's
    field (`type_field`, `:2243`), `calibration` (`calibration_for`, `core/src/plan.c:444`–`:460`), a `requires` block
    (`core/src/resolve.c:821`), `license` (`core/src/bundle.c:313`), `@group` (`core/src/sema.c:6022`), a bundle
    file's header field (`entry:` twice: the first is read; probe `b1now/b4`, `entry: nosuch` first gives `result ok`
    and no diagnostic).
  - Later wins, silently: an options block's field (`ozni_sema_block_value`, `core/src/sema.c:2811`–`:2819`; probe
    `b1now/p25`: `options b { diners: [Diner { allergies: [wheat] }]  diners: [Diner {}] }` gives `result ok`, rc 0),
    the second `concentration {}` (`core/src/ledger.c:728`–`:731`), a key twice in one `initial: {}`
    (`core/src/state.c:68`–`:75`; probe `b1now/p27`: `Ham4` with `doneness: done, doneness: raw` gives `SAF001`, the
    reverse none), a level or tagged axis twice in type arguments (`leaf_effects`, `core/src/state.c:839`–`:853`), an
    ordered axis twice keeps the larger (`:822`–`:838`; `Chicken<doneness: raw, doneness: done>` is `done`, no
    `SAF001`), the package's `version` (`core/src/resolve.c:247`–`:257`), a parameter or ingredients line read through
    `lookup_local` (`core/src/sema.c:1602`–`:1611`; an ingredients line written twice has its `LIN006` at the first
    today), `ozni_sema_annotation_timing` (`core/src/sema.c:6295`), `@sameVessel`/`@newVessel` (`:6146`–`:6151`).
  - Merged or both: `uses` lines, two `ingredients {}` blocks (`core/src/sema.c:6131`–`:6134`), two `tools {}`
    (`:2774`–`:2787`), a diner's `allergies` and `picks` (`:7797`–`:7810`), the parents (`decl_allergens`,
    `:1787`–`:1806`, deduplicated), an import's names (`core/src/resolve.c:614`–`:628`), `smallTools` (`small_tool`,
    `core/src/sema.c:3788`–`:3808`, which answers whether a tool is listed), `@useWithin` twice (both limits enforced,
    `core/src/sema.c:6032`–`:6057`), a concentration key judged twice (`TYP041` twice, probe `b1now/p26`), a
    kitchen's entry (both kept as resources: `pot#1` twice in the schedule's resources, probe `b1now/p38`).
  - With a diagnostic: `NAM014` at `core/src/sema.c:4544` (an action's call), `:7442` (a recipe's call),
    `core/src/state.c:2006` (a value's argument), `core/src/defcheck.c:1324` (an annotation's argument, but an argument
    the table lets repeat), `:1534` (`minDoneness` twice in the first `props` or a part's, with the ingredient's name
    as the owner), `core/src/sema.c:3151` (a name in two of `allow`/`warn`/`deny`, with `Options` as the owner);
    `NAM003` (`core/src/resolve.c:1244`, a parameter, an ingredients line, and a parameter and an ingredients line of
    one name, probe `b1now/param-line`); `NAM004` (`core/src/defcheck.c:1632`, a kitchen's entry;
    `core/src/sema.c:9141`, a serve block); `NAM013` (`core/src/defcheck.c:204`, `Allergen<kind: wheat, kind: egg>`,
    already fixed through `report_kept`); `TYP017` (`core/src/defcheck.c:1368`, a second serving annotation, a
    `property` that stands for one resolved at `:1342`–`:1351`); `TYP008` (`core/src/state.c:1522`, an axis value
    twice, by chance); `TYP025` "duplicate" (`core/src/sema.c:8559`, `:8588`); `EST003`
    (`core/src/estimate_check.c`) in the estimates' properties (plan G retired `EST012`); `EST006` (`:256`).
  - No reader at all: a `source`'s field twice (printed by `debug definitions`, `core/src/defs.c:185`–`:202`).
- **`NAM014` is relaxable today**: probe `b1now/r01` with `--allow NAM` gives `result ok` for five `NAM014`; with
  `--allow duplicateArgument`, `Bean2`'s `minDoneness` twice leaves only the `SAF001`s (probe `b1now/r02`).
- **The fixed mark today**: `ozni_diag.fixed` (`core/src/ctx.h:31`), set by `report_kept`
  (`core/src/defcheck.c:96`–`:104`, the std's `Allergen` argument) and `fixed_since`/`fixed_at`
  (`core/src/sema.c:2461`–`:2471`, a diner's allergy); read once, `core/src/levels.c:355` (`saf` is a code starting
  `SAF` or a fixed diagnostic, not an info: `SAF002` is an info, `core/src/diag_codes.def:81`, and `SAF005` is
  retired); a dependency's diagnostic is hidden unless `saf` and an error (`:374`). `core/tests/unit/test_levels.c`
  tests the levels on a parsed project.
- **The stages**: a file with a syntax error stops before the resolver's later steps (`core/src/resolve.c:1796`–`:1798`)
  and the checks (`core/src/check.c:67`, `:134`); `ozni_defcheck` (`core/src/defcheck.c:1814`) runs after
  `ozni_project_load`'s resolve steps and before `ozni_sema_run` (`core/src/run.c:200`), whose `check_axes`,
  `check_definitions`, `check_kitchens`, `setup_configs` and the estimates' checks (`:224`–`:230`) come before each
  entry's evaluation. `ozni_defcheck` skips the `<kitchen>` and `<options>` copies of a block a binding names
  (`copied()`, `core/src/defcheck.c:1829`; made at `:1414`–`:1430`); the CLI composes an `<options>` source from the
  flags `--cooks`, `--servings` and their kin beside a block (`cli/src/main.c:626`–`:690`).
- **Bundles**: `ozen bundle` of a project with an error exits 1 and writes no file (probe `b1now/bun`); a bundle file
  written by hand is checked as a project is (`tests/golden/bundle/`).
- **The layer check of the estimates**: `G-API-ESTIMATES-LAYER`'s `--blank-input` run (`scripts/rules_build.py:271`)
  blanks every `estimates { … }` section and compares the language's diagnostics (`core_lines`,
  `scripts/check-estimates-layer.py:461`–`:470`); its `blocked` (`:574`–`:586`) leaves out an annotation's and a `SYN`
  diagnostic in a section. Every diagnostic inside a section is an `EST` code today (probe `b1now/est`).
- **The registry in the code**: `core/src/fields.def` has 70 rows of 14 owners (`OZNI_FIELD(owner, name, sort, type,
  inside)`), read by `core/src/defcheck.c:797`–`:799` (`field_rows`; `members`, `:1108`–`:1141`, checks each child
  alone and never compares two, and looks a `Variant` up as the row `variant`), by `ozen debug fields` (owner, name,
  type), by `scripts/rules_core.py:475` (`unread-fields`) and by `scripts/check-lang-items.py` (the string literals of
  the type column); tests write rows of five columns (`scripts/test-check-lang-items.sh:354`, `:364`,
  `scripts/test-check-estimates-separate.sh:83`, `scripts/test-rules-docs.sh:128`). `core/src/estimate_fields.def`
  has 5 rows of 2 owners, read by `core/src/estimate_check.c:24`. `core/src/annotations.def` has 22 annotations
  (`OZNI_ANNOTATION(name, use, args, targets…)`, `use` one of `PLAIN`, `SERVING`, `POSITION`, `RECORD`), read by
  `core/src/defcheck.c:1146`, `:1185`, `:1198` and `scripts/rules_docs.py:214`. `OZNI_NODE_KINDS`
  (`core/src/ast.h:7`–`:18`) has 95 kinds; `ozen debug ast` prints each node's kind, text and, for a `StateArg`, its
  operator. No golden runs `ozen debug fields` or `ozen debug annotations`.
- **The inputs that write a key twice today** (a scan of `ozen debug ast` over the 1913 tracked `.ozen` files and the 52
  `ozen` blocks of the documents, by a script in the scratch folder, and the audit's scans): none in `stdlib/` (its two
  parents written twice by name, `OvenRange : HeatSource<…>, HeatSource<…>` and `Naan`'s `Allergen<…>`, differ in
  their arguments; `cookRice` has three variants of different names), `estimates/`, `samples/`, `renderers/test/inputs`
  or the documents. In `tests/golden`, besides the goldens of the present codes: `actiondef/signature-until` (an
  action's output `x<firmness: firm, doneness: done, firmness: firm>`), `control/untaken-annotation` (`@useWithin`
  twice), `defs/annotation-forms` (`@vessel` twice, `@useWithin` twice), `defs/fields-forms` (`axes:` and
  `axes { … }`, `props:` and `props { … }`), `record/marks-off` and `record/marks-off-record` (`@lines` and
  `@supplied` twice, `result ok` with the record checks off), `config/severity-same-list` (`deny: [unended,
  unended]`), `defs/kind-leaves-lines` (three `leaves:` lines of an action, each a different dirt or target: not a
  duplicate under D10), `record/coverage-uncovered` (`@source(step: 1, step: 3)`: positions in one annotation, not a
  duplicate under D12), `record/source-undefined` (two `@source` of different sources: not a duplicate), and the
  estimates' goldens of D13 (`estimates/evaporation-rate-twice`, `-twice-reversed`, `estimates/properties-twice`,
  `estimates/cut-size-keys`, `estimates/evaporation-rate-faults`).
- **The goldens of the moving codes**: `NAM004` for a kitchen's entry in `silent/kitchen-entry` (three), for a serve
  block in `argcheck/serve-duplicate`; `TYP017` for two serving annotations in `silent/annotation-two-timings` (two,
  the first through `property whileHot`); `TYP025` "duplicate" in `record/supplied-twice`, `record/lines-bad` and
  `record/mark-problems`; no golden has `NAM003` for a parameter or an ingredients line, `TYP008` for a value twice, or
  `NAM013` for `Allergen<kind:, kind:>`. Twelve goldens print `NAM014` today: as a diagnostic in
  `names/arity-duplicate`, `typeargs/value-arg-count`, `safety/min-doneness-field`, `control/untaken-checks`,
  `config/severity-conflict`, `levels/options-names` and `defs/annotation-forms` (`@keepWarm(on:, on:)`), and in the
  list of the definitions in five; none relaxes it.
- **The words**: the text and SARIF outputs print the name's words (`: duplicate argument`, `"text":"duplicate
  argument"`), not the phrase; the phrase `diag-duplicate-argument` reaches `reference/diagnostics.md:338`–`:342` and
  `reference/ai-guide.md` through `tools/refgen/refgen.py`, and the renderers. `reference/language.md` names `NAM014`
  at `:702` (a call's slot) and `:893` (`minDoneness`), the fixed diagnostics at `:966`–`:975` and `:2003`, and
  `TYP025`'s reasons, `duplicate` among them, at `:1861`; `reference/estimates.md` says `EST003` takes a key written
  twice (plan G retired `EST012`).
- **The sweep of the review** (findings, `u6/`): of 2,678 mutants of the golden and sample inputs that show a safety
  judgement, the duplicate kinds (type arguments, `initial:`, a record's key, `leaves:`, `diners:`, `allergies:`) lost a
  judgement silently in 16/6 (`initial:` and record keys), 13/8 (`diners:`), 12/2 (type arguments) and 19/0 (`leaves:`)
  mutants (as is / with every non-`SAF` diagnostic allowed); `allergies:` twice and `Allergen<wheat, wheat>` stayed
  closed. Allowing `washInserted` (the name of `SCH006`) removes the `SCH006` lines while the wash tasks stay (probe
  `b1now/t1-wash`), so the relaxed run of a sweep must keep it. `G-DU-SWEEP` (§5) on the build of `7afe2769` prints
  `sweep: 320 cases, 387 mutants, 37 silent, 384 without NAM014, 1 syntax` in 2.4 seconds of wall time (silent:
  `diners:` after 22, before 4; `initial:` before 10; type arguments 5 and 5; `allergies:` 1 and 1).
- **The gates**: `ci/goals.tsv` rows are `GOAL GATES TIER TOOLS COMMAND PASS PICK`; `scripts/rules_core.py` has 20
  subcommands on `scripts/rulelib.py` (last line `NAME: N checks, F failed`, `:122`), `unread-fields` reading the field
  tables (`:473`–`:496`), `bundle-stable` bundling `samples/menuD` twice (`:459`–`:470`); a golden is a file with
  `// args:` lines or a folder with `args` and `expected.out` (`scripts/golden-entries.sh`; `scripts/run-golden.sh`
  adds the golden's own file to each line, `:76`–`:77`); `G-REPO-TEST-NAMES` refuses one-letter recipe, menu and
  `let` names in tests; `scripts/layers.txt` gives every file of `core/src` a layer (`G-CORE-LAYERS`), and
  `core/README.md` lists the tables of each layer (`:15`–`:31`); `scripts/check-tables.py` reads 10 tables
  (`G-CORE-TABLES`), with its self-test `scripts/test-check-tables.sh`; `tools/refgen/refgen.py`'s self-test is
  `scripts/test-refgen.sh`.

### 3.1 To confirm at the start of a phase

- P0-1: that plans A and G ended (`grep -c 'ozen-gate-exceptions.md\|ozen-docs-one-place.md' plans/README.md` is 2);
  the last line form of `scripts/rulelib.py` and the line form `scripts/compare-outputs.py` accepts after A; whether A's
  §5.1 has standing goals for the time and the personal paths (D3); the facts of §3 at the range start (line numbers
  that moved are corrected), and that none of them contradicts a decision of §2.
- P1-2: every reader of the three tables (`git grep -n 'fields.def\|estimate_fields.def\|annotations.def\|OZNI_FIELD\|OZNI_ANNOTATION'`),
  each changed with the new column; `ozen debug fields` and `ozen debug annotations` print what the green goldens of
  P1-2 pinned before the change.
- P2-2: that the walk reaches every file a user or a package wrote (a `--options FILE` with and without `--cooks`, a
  `--kitchen FILE`, a dependency's modules, a package manifest, which `load_manifest` reads before `ozni_defcheck`, a
  bundle file) and skips the composed sources; a file of `core/` outside §4.10 that the walk needs is added to §4.10
  and to `G-DU-SURFACE` with its reason; which goldens relax a code that moves (`--allow NAM` in
  `safety/diner-allergy-fields`, `safety/allergen-kind-kept-flags`).
- P3-1: each reader of §4.3 and any other the change of the accessors finds; the inputs whose outputs change by it.

---

## 4. Behaviour

### 4.1 The rule (D6, D8, D14, D15)

- **S1** A key written twice in one keyed place of the registry is `NAM014 duplicateArgument` at the second
  occurrence's span.
- **S2** A key written three times or more is `NAM014` at each occurrence after the first.
- **S3** `NAM014`'s first argument is the owner the place's row names (the table below) and its second the key as
  written; the sites of the range start keep their owners (`["Oyster", "minDoneness"]` for a part's `props`,
  `["Options", "unended"]` for the options' lists, `["cut", "style"]` for a call).
- **S4** `NAM014`'s severity is error.
- **S5** No relaxation lowers or hides `NAM014`: `--allow duplicateArgument`, `--warn duplicateArgument`, `--allow
  NAM`, `@allow`, `@warn`, `@expect`, an options' `allow:` or `warn:`, a property group made with `diagnostics(…)`; the
  one that tries gives `SAF002 fixedSeverity` at the annotation or at the start of the file.
- **S6** A dependency's `NAM014` is shown to the project that uses it, as an error at the dependency's span (D15).
- **S7** The same key in two different keyed places is not a duplicate: `initial:` in two ingredients,
  `<doneness: raw | doneness: done>` (two alternatives), `doneness:` in two type arguments of one call.
- **S8** In type arguments the key is the axis written with `:` (or `has` with its value, D10); `>=`, `<=`, `!=` and
  `lacks` do not make keys (`Food<doneness >= raw, doneness <= done>` is no duplicate).
- **S9** `NAM014` is the same in the outputs of `check` (text, `--format json`, `--format sarif`), `build`, `render`,
  `debug ir`, `--record`, `--estimates off` and every `--emit`.
- **S74** The walk skips the sources the CLI and the bindings compose and reports a key once, at the file it was
  written in: a `--options FILE` whose block writes `diners:` twice gives one `NAM014` at the file's span with
  `--cooks 2` and without, and a kitchen or options block a binding names gives one.
- **S77** `ozen bundle` of a project with a `NAM014` exits 1 and writes no file, as for any error.
- **S78** A file with a syntax error gives its `SYN` diagnostics and no `NAM014` (the walk runs after the stage that a
  syntax error stops).

| Place | Owner (first argument) |
| --- | --- |
| a declaration's field, a field of its sections (`props`, `estimates`, `heating`, `calibration`, `concentration`), a record written as a field's value (`initial`), its parameters, its parents, its `check` names, its variants | the declaration's name (an ingredient's for a part's field, as at the range start) |
| a construct's key | the construct's type (`Pot`, `Diner`) |
| a rule's cases | the rule's name, or `rule` for a rule without one |
| a record written as a property's value | the property's name |
| a type argument | the type as written (`Chicken`, `Allergen`, `x` for an output `x<…>`) |
| a call's or an annotation's argument | the callee or the annotation (as at the range start) |
| the names of `let (…)`, ingredients lines and blocks, serve blocks | the recipe or menu |
| an options block's field and the items of its lists | the options type (`Options` or a project's), as at the range start |
| a kitchen's entry, section, `smallTools` or calibration key | the kitchen |
| a type's field, an enum's or axis's value, a `finer` group | the type, enum or axis |
| an import's name | the module |
| an item of a set-like list of a field or a diner (D10) | the field (`leaves`, `axes`, `allergies`) |
| an annotation written twice | the target's name, or its kind for a target without a name (`plate`) |
| a package manifest's field or `requires` key | the package |
| a bundle file's header field | `bundle` |

### 4.2 The places (D6, D10 to D14)

- **S10** A dish's `food`, `liquid`, `serve` or `concentration` written twice is `NAM014` (L5).
- **S11** A key of a dish's `concentration` written twice is `NAM014`.
- **S12** Each field of an ingredient (`axes`, `initial`, `leaves`, `contains`, `structural`, `props`, `estimates`,
  `parts`, `meta`) written twice is `NAM014` (N8-5, N8-17).
- **S75** A field written once as `name: value` and once as `name { … }` is written twice (`defs/fields-forms`:
  `axes: 3, …` and `axes { doneness }`, `props: 3` and `props { … }`). In an options block a bare `name`, `name: value`
  and `name { … }` are one key too (`strict` beside `strict: off`; P4-1).
- **S13** Each field of `ingredient.props`, `part`, `part.props`, `trait`, `kind`, `kind.props` and `vessel` written
  twice is `NAM014`; `minDoneness` twice in one `props` keeps the output it has today.
- **S14** An axis written twice in one `initial: { … }` record is `NAM014` (N8-5).
- **S15** A part's name written twice in `parts { … }` is `NAM014`.
- **S16** An axis written twice with `:` in one type argument list is `NAM014` in an ingredients line, a `buy`, a type
  written as a value, an action's output and a parameter's requirement (N8-6).
- **S17** `Allergen<kind: wheat, kind: egg>` is `NAM014`, where the range start gives `NAM013`.
- **S18** `Allergen<wheat, kind: egg>` (a positional and a named argument for one slot) is `NAM014`, where the range
  start gives `NAM013`.
- **S19** Each field of an action and of a variant (`uses`, `takes`, `steps`, `combine`, `structural`, `waits`, `joins`,
  `separates`, `absorbs`, `meta`) written twice is `NAM014`.
- **S79** An action's variants of different names are no duplicate (`cookRice`'s three); a variant's name written twice
  is `NAM014`.
- **S20** A call's named argument written twice, and a positional and a named argument for one slot, give `NAM014` as
  at the range start, once each (`names/arity-duplicate`, `typeargs/value-arg-count`, `control/untaken-checks`
  unchanged).
- **S21** A parameter's name written twice in a recipe, menu, action, trait or value is `NAM014`, where the range start
  gives `NAM003`.
- **S22** A name written twice in one `let (a, b)` is `NAM014`, where the range start gives `NAM003`.
- **S23** An ingredients line's name written twice, in one block or in two, is `NAM014`, where the range start gives
  `NAM003`.
- **S24** Two `ingredients { … }` blocks in one recipe are `NAM014`.
- **S25** A `let` that binds a name bound before stays `NAM003`.
- **S80** A parameter and an ingredients line of the same name stay `NAM003` (two places binding one name, D11).
- **S26** Each field of an options block written twice (`diners`, `cooks`, `servings`, `serveAt`, `cleanup`, `prefer`,
  `strict`, `estimates`, `longWait`, `allow`, `warn`, `deny`, and a project's options type's fields) is `NAM014`
  (N8-4).
- **S27** A name in two of an options' `allow:`, `warn:` and `deny:` keeps its `NAM014` at the later one.
- **S28** A diner's `allergies` or `picks` written twice is `NAM014`, not merged (D14).
- **S29** A key of a record or a construct written twice (`Pot { count: 1, count: 3 }`, a kitchen's spec) is `NAM014`
  (N8-13).
- **S30** A kitchen's entry name written twice, in one section or in two, is `NAM014` with `[KITCHEN, ENTRY]`, where
  the range start gives `NAM004` (D11).
- **S31** A kitchen's section (`places`, `tools`, `tableware`, `calibration`) written twice, `smallTools` written twice,
  and a key of `calibration` written twice are `NAM014`.
- **S32** A type's field, an enum's value, an axis's value, a source's field, a `check` name of a type or a dish, and a
  `finer` group's name written twice are `NAM014`; an axis's value written twice gives no `TYP008` for it.
- **S33** `TYP008` stays for a value no action reaches and for a contradiction.
- **S34** A package manifest's `version`, `requires`, `license` or `record` written twice, and a key of `requires`
  written twice, are `NAM014`.
- **S76** A bundle file's header field written twice (`entry:` twice) is `NAM014`.
- **S35** A module's declaration written twice stays `NAM004`.
- **S36** A serve block's name written twice in one recipe or menu is `NAM014` with `[RECIPE, SERVE]` (D11).
- **S37** A `ONCE` annotation written twice on one target is `NAM014` with `[TARGET, ANNOTATION]` (D12).
- **S38** Two annotations of one group (`GROUP_SERVING`, `GROUP_VESSEL`) on one place are `NAM014`, where the range
  start gives `TYP017` for the serving group and nothing for the vessel group (D12).
- **S81** A `property` that stands for an annotation counts as that annotation (`@whileHot @frozen`, `whileHot` being
  `serveWithin(0..5 min)`, is `NAM014`).
- **S39** `TYP017` stays for an annotation on a target it does not take, `@useWithin` on a label's food and an unmet
  `@sameVessel`.
- **S40** `@supplied` or `@lines` written twice is `NAM014`, where the range start gives `TYP025 ["…", "duplicate"]`;
  `TYP025` keeps its other reasons (D12).
- **S82** `@supplied` or `@lines` written twice is `NAM014` with the record checks off too (`record/marks-off`).
- **S41** A `BY` annotation written twice with different keys is no duplicate (`@source(step: 1) @source(step: 3, note:
  1)`, `@source(a, ingredient: 1) @source(ingredient: 1)`, two `@notRecorded` of different kinds, `@allow(a)
  @allow(b)`); with the same key it is `NAM014`.
- **S83** The positions inside one `@source` may repeat (`@source(step: 1, step: 3)` is no duplicate).
- **S42** A repeated item of a set-like list of a declaration (D10: `axes`, an ingredient's `leaves`, `modes`,
  `traits`, `extends`, `separates`, `absorbs`, the parents, an import's names, a `has` value) is `NAM014`.
- **S84** A repeated item of an options block's `allow`, `warn`, `deny` or `prefer`, of a diner's `allergies` or
  `picks` (a `Diner` construct or a record in an options block's `diners`, P4-1), of `smallTools`, or of one `@allow`, `@warn`, `@deny` or `@expect` is `NAM014` (`config/severity-same-list`).
- **S89** A case of a `rule` written twice, the same target (`before RawEdible` twice) or a second level without a
  target, is `NAM014` with `[RULE, TARGET]`, `rule` standing for a rule without a name and the type the rule comes
  after standing for a level without a target; the scheduler reads the first case (`none before RawEdible, wash before
  RawEdible` inserts no wash; P4-1).
- **S90** The walk stops at no depth of its own: a key written twice in a record nested below the parser's depth (127
  braces, 256 levels of the tree) is `NAM014` (P4-1).
- **S85** A plate's items (`LIN001`), an action's `uses` requirements and a call's list argument are not keyed.
- **S43** An action's or variant's `leaves:` lines are keyed by their dirt and target: two lines with different dirt or
  target are no duplicate (`defs/kind-leaves-lines` unchanged), the same pair twice is `NAM014`.
- **S44** A key written twice in an `estimates { … }` section or in the record of a project's `riseTime`,
  or `evaporationRate` is `NAM014`, with the estimates on and off (D13).
- **S86** `G-API-ESTIMATES-LAYER` leaves out a `NAM014` in an `estimates { … }` section from its `--blank-input`
  comparison, and `docs/gates.md` gives the reason (D13).
- **S45** `EST003` keeps its uses other than a key written twice; `EST006` stays for two sections or two
  `extend ingredient`.
- **S46** `PKG014` is unchanged.

### 4.3 What is read after a key written twice (D9)

- **S47** Every reader of a keyed place reads the first written; the names of one `@allow`, `@warn`, `@deny` or
  `@expect`, and an annotation of the four that repeats a name of an earlier one on the same target, are read once
  (`core/src/levels.c`: one `expectUnfulfilled` per name; P4-1). The readers that change: `ozni_sema_block_value`
  (`core/src/sema.c:2811`, options), `small_tool` (`:3788`), the concentration section (`core/src/ledger.c:728`), the
  keys of `initial` (`core/src/state.c:68`–`:75`, `core/src/sema.c:848`–`:854`, `value_reachable`
  `core/src/state.c:1443`), `leaf_effects` (`:822`–`:853`) and `check_contradictions` (`:1478`–`:1490`), `heat_of`
  (`core/src/sema.c:1420`), the package's `version` (`core/src/resolve.c:247`), `ozni_sema_annotation_timing`
  (`core/src/sema.c:6295`), `@sameVessel`/`@newVessel` (`core/src/sema.c:6146`), `lookup_local` for a parameter or an
  ingredients line (`core/src/sema.c:1602`; an ingredients line written twice then has its `LIN006 unended` at the
  second, where the range start has it at the first), the merges (`uses`, `ingredients` blocks, `tools` sections, a
  diner's `allergies` and `picks`, `@useWithin`, `@source`'s positions of two annotations), and the readers of both
  (a kitchen's entries, `collect_parts`, `check_requires`, `separates` and `absorbs` at `core/src/state.c:1757` and
  `:1848`).
- **S48** A kitchen's entry written twice is one resource in the schedule (`pot#1` once).
- **S49** A concentration key written twice is judged once (one `TYP041` where the range start gives two).
- **S50** With `diners:` written twice the first is read: an allergic first diner keeps its `SAF004` beside the
  `NAM014`.
- **S87** With `diners:` written twice and the allergic diner second, no `SAF004` is given beside the `NAM014`.
- **S51** With `doneness:` written twice in `initial` or in type arguments, the first is the food's state (a first `raw`
  keeps its `SAF001` beside the `NAM014`).

### 4.4 The fixed mark (D7)

- **S52** `core/src/diag_fixed.def` lists `NAM014`, one row per code with a reason.
- **S53** `core/src/levels.c` treats a diagnostic whose code the table lists as it treats a `SAF` code.
- **S54** A unit test of `core/tests/unit/test_levels.c` checks that a listed code relaxed by name, by category and by an
  annotation keeps its severity and gives `SAF002`, and that a code not listed and not fixed by its context (an
  unknown argument of a call, `NAM013`) is lowered.
- **S55** `reference/diagnostics.md` prints `- Fixed: yes` for each code of the table and each live `SAF` code whose
  default severity is error or warning, and for no other.
- **S56** `scripts/check-tables.py` refuses a row of the table whose code is not live (unknown or retired).

### 4.5 The registry and the lint (D8, D17)

- **S57** Each row of `core/src/fields.def` and `core/src/estimate_fields.def` has the column `ONCE` or `EACH`; only
  `action.variant`, `action.leaves` and `variant.leaves` are `EACH`.
- **S58** Every kind of `OZNI_NODE_KINDS` is named in `core/src/keys.def` at least once, as a child or container of a
  row or as unkeyed with a reason, or is a child the field tables hold.
- **S59** Each annotation of `core/src/annotations.def` has the mark `ONCE`, `GROUP_SERVING`, `GROUP_VESSEL` or `BY`.
- **S60** `G-CORE-DUPLICATES` passes when each owner of the field tables, each row of `core/src/keys.def` and each
  `ONCE` or group annotation has its golden with the code (D17).
- **S61** `G-CORE-DUPLICATES` fails on a row without a golden, a golden without the code, a kind of `ast.h` not named in
  `keys.def` nor held by the field tables, a row naming a kind `ast.h` lacks, an annotation without a mark, and an
  empty registry.
- **S62** `G-CORE-DUPLICATES` reads text only and runs at `lint` in under one second.
- **S63** The walk reaches every file a user or a package wrote: the project's modules, a dependency's, the std, the
  estimates package, a `--options FILE`, a `--kitchen FILE`, a package manifest and a bundle file.
- **S64** The std, the estimates package, the samples, the renderer's inputs and the documents' examples give no
  `NAM014` (no output of theirs changes).

### 4.6 The words and the documents (D13, D16)

- **S65** `phrases/en.ftl`'s `diag-duplicate-argument` is the sentence of D16, and `reference/diagnostics.md` and
  `reference/ai-guide.md` print it.
- **S66** `phrases/ja.ftl`'s `diag-duplicate-argument` is the sentence of D16.
- **S67** `reference/language.md` states the rule once (a section `### Writing twice` in [Checking](#checking), with an
  example run by `G-DOCS-EXAMPLES`), its two sentences on the fixed diagnostics (`:966`–`:975`, `:2003`) name
  `duplicateArgument`, and `TYP025`'s list of problems (`:1861`) no longer names `duplicate`.
- **S88** `reference/estimates.md`'s row of `EST003` no longer says a key written twice (D13).

### 4.7 The sweep (D17)

- **S68** Over every golden and sample run that shows a safety judgement (a `SAF` diagnostic but `SAF002`, an
  `SCH006`, a wash task), each mutant of the eleven duplicate kinds of §5's `G-DU-SWEEP`, run as is and with every
  non-`SAF` diagnostic it shows allowed but `washInserted`, has an error `NAM014`, and none ends `result ok` with
  fewer safety judgements than its input.

### 4.8 The changed outputs (predicted; §9 holds the lines)

- New goldens: `tests/golden/duplicates/*` (D17), `levels/duplicate-fixed`, `packages/dependency-duplicate`,
  `duplicates/read-first-*` (D9), `defs/debug-fields` and `defs/debug-annotations` (green, P1-2).
- `silent/kitchen-entry`: three `NAM004 ["pot"]`-style lines become `NAM014 ["home", "pot"]`-style (S30); the
  schedule's resources lose the second `pot#1` where a run prints them (S48).
- `argcheck/serve-duplicate`: `NAM004 ["main"]` becomes `NAM014 [RECIPE, "main"]` (S36).
- `silent/annotation-two-timings`: two `TYP017` become `NAM014`, one of them through `property whileHot` (S38, S81).
- `record/supplied-twice`, `record/lines-bad`, `record/mark-problems`: `TYP025 […, "duplicate"]` becomes `NAM014`
  (S40); `record/marks-off`, `record/marks-off-record`: a new `NAM014` for `@lines` and `@supplied` twice, and the
  result an error (S82).
- `actiondef/signature-until`: a new `NAM014 ["x", "firmness"]` (S16).
- `defs/annotation-forms`, `control/untaken-annotation`: new `NAM014` for `@vessel` and `@useWithin` twice (S37).
- `defs/fields-forms`: new `NAM014` for `axes` and `props` written as a field and as a section (S75).
- `config/severity-same-list`: a new `NAM014` for `deny: [unended, unended]` (S84).
- `estimates/evaporation-rate-twice`, `-twice-reversed`, `estimates/properties-twice`,
  `estimates/evaporation-rate-faults`: the duplicate's `EST003` becomes `NAM014` and the result an error
  (S44, D13).
- Any golden whose input relaxes a moving code (§3.1, P2-2).
- `reference/diagnostics.md`, `reference/ai-guide.md` (generated), `reference/language.md` and
  `reference/estimates.md` (S55, S65, S67, S88): documents, outside the comparison.

### 4.9 Boundaries

- **S69** The outputs that differ between the range start and `HEAD` are those of §9's lines (`G-DU-SAME`).
- **S70** No file changes in `cli/src`, `schemas`, `bindings`, `renderers`, `stdlib`, `estimates`, `samples` and
  `spec`, and in `core/` none outside §4.10's files (`G-DU-SURFACE`).
- **S71** No personal path in a commit message or an added line outside `plans/` (`G-DU-PUBLIC`).
- **S72** `build` on `samples/T1` and `check` on `menus/output-contains` take at most 1.5 times the range start's
  (`G-DU-TIME`).
- **S73** `VERSION`, `stdlib/package.ozen` and `estimates/package.ozen` are those of the range start (D2).

### 4.10 Where the code goes

| File | What |
| --- | --- |
| `core/src/diag_fixed.def` (new) | D7's table |
| `core/src/levels.c` | read the table beside the `SAF` prefix; the first of a level annotation written twice (P4-1) |
| `core/src/keys.def`, `core/src/keys.c` (new), `core/src/keys.h` (new, if the helper is shared) | D8's registry and walk, the helper that reports `NAM014` |
| `core/src/fields.def`, `core/src/estimate_fields.def`, `core/src/annotations.def` | the new columns |
| `core/src/defcheck.c`, `core/src/estimate_check.c` | the tables' macros; the annotations' check (D12); the moved `NAM013`, `TYP017`, `NAM004` and `minDoneness` sites; `EST003`'s duplicate part (D13) |
| `core/src/resolve.c` | `NAM003`'s duplicate parts; the walk's call; the manifest's `version` |
| `core/src/sema.c`, `core/src/sema_int.h`, `core/src/state.c`, `core/src/ledger.c`, `core/src/plan.c` | `TYP025`'s and `NAM004`'s duplicate parts, `TYP008`'s; the call sites' skip; the readers of §4.3; `ozni_key_first` |
| `core/src/bundle.c` | a bundle file's header read first (S76, D9) |
| `core/src/run.c` or `core/src/check.c` | the walk's call, if not in `resolve.c` (P2-2 decides by §3.1) |
| `core/CMakeLists.txt`, `core/README.md` | `keys.c`; the tables of each layer |
| `core/tests/unit/test_levels.c`, `core/tests/unit/tests.def` | S54 |
| `scripts/layers.txt`, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `scripts/rules_docs.py`, `scripts/test-check-lang-items.sh`, `scripts/test-check-estimates-separate.sh`, `scripts/test-rules-docs.sh` | the new files' layers, the table's check, the lint and its cases, the column in the readers and in the tests that write rows |
| `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh`, `docs/gates.md` | S86 |
| `tools/refgen/refgen.py`, `scripts/test-refgen.sh` | `- Fixed: yes` |
| `phrases/en.ftl`, `phrases/ja.ftl` | D16 |
| `reference/language.md`, `reference/estimates.md`, `reference/diagnostics.md`, `reference/ai-guide.md` | S55, S65, S67, S88 |
| `tests/golden/duplicates/`, the goldens of §4.8 | S1–S51, S74–S87 |
| `ci/goals.tsv` | `G-CORE-DUPLICATES`; `G-CORE-TABLES`' count |

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates of
§6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-DU-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-DU-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those of §9 |
| `G-DU-CI` | the fourth block below | `ci: ok`; for a push of `plans/` only, the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-DU-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale`, with no `removed:` or `stale:` line (S69); `K` is 0 before Phase 1's goldens |
| `G-DU-TIME` | `scripts/goals.sh --local G-CORE-SPEED` (plan A's standing goal, D3) | `goal G-CORE-SPEED: pass` (S72) |
| `G-DU-SURFACE` | the second block below | `surface: 0 0 0` (S70, S73) |
| `G-DU-SWEEP` | the third block below | `sweep: C cases, M mutants, 0 silent, 0 without NAM014, Y syntax` with `C` and `M` at least 1 (S68); from the phase gate P3 on |
| `G-DU-PUBLIC` | `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh G-REPO-PUBLIC` (plan A's standing goal, D3) | `goal G-REPO-PUBLIC: pass` (S71) |

```bash
DU=plans/ozen-duplicates.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DU")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-DU-SAME (S69): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$DU" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '

# G-DU-TIME is plan A's G-CORE-SPEED (the table above, D3)
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
# G-DU-SURFACE (S70, S73): the folders the plan does not touch, core/ outside §4.10's files, and the versions
DU=plans/ozen-duplicates.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DU")
a=$(git diff --name-only "$START" HEAD -- cli/src schemas bindings renderers stdlib estimates samples spec | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/src/diag_fixed.def' ':!core/src/levels.c' \
  ':!core/src/keys.def' ':!core/src/keys.c' ':!core/src/keys.h' ':!core/src/fields.def' \
  ':!core/src/estimate_fields.def' ':!core/src/annotations.def' ':!core/src/defcheck.c' ':!core/src/estimate_check.c' \
  ':!core/src/resolve.c' ':!core/src/sema.c' ':!core/src/sema_int.h' ':!core/src/state.c' ':!core/src/ledger.c' \
  ':!core/src/plan.c' ':!core/src/bundle.c' ':!core/src/run.c' ':!core/src/check.c' ':!core/CMakeLists.txt' \
  ':!core/README.md' ':!core/tests/unit/test_levels.c' ':!core/tests/unit/tests.def' | wc -l)
c=$(git diff --name-only "$START" HEAD -- VERSION stdlib/package.ozen estimates/package.ozen | wc -l)
echo "surface: $a $b $c"
```

```bash
# G-DU-SWEEP (S68): every duplicate mutant of a run with a safety judgement keeps an error NAM014 and is never silent
python3 -B - "$PWD/build/core-gcc-release/ozen" <<'PY'
import glob, json, os, re, shlex, shutil, subprocess, sys, tempfile, yaml
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
OZEN = sys.argv[1]
SKIP = {"--format": 1, "--emit": 1, "-o": 1, "--output": 1, "--lang": 1, "--kind": 1, "--fixes": 0,
        "--no-spans": 0, "--rules": 0}
LEAVES = r"(?m)^(\s*)leaves: ((?:(?! on )[^\n;}])*)$"  # an ingredient's leaves:, not an action's `leaves: X on Y`
KINDS = [  # the eleven duplicate kinds: (name, pattern, replacement); each applies to its first two matches
    ("typearg-first", r"<doneness: (\w+)", r"<doneness: done, doneness: \1"),
    ("typearg-last", r"<doneness: (\w+)", r"<doneness: \1, doneness: done"),
    ("allergen-kind", r"\bAllergen<(\w+)>", r"Allergen<kind: \1, kind: \1>"),
    ("initial-before", r"initial: \{", "initial: { doneness: done, temp: room }\n  initial: {"),
    ("record-key", r"initial: \{([^}]*\bdoneness: \w+[^}]*)\}", r"initial: {\1, doneness: done }"),
    ("leaves-before", LEAVES, r"\1leaves: light\n\1leaves: \2"),
    ("leaves-after", LEAVES, r"\1leaves: \2\n\1leaves: light"),
    ("diners-after", r"(?m)^(\s*)(diners: [^\n]*)$", r"\1\2\n\1diners: [Diner {}]"),
    ("diners-before", r"(?m)^(\s*)(diners: [^\n]*)$", r"\1diners: [Diner {}]\n\1\2"),
    ("allergies-after", r"allergies: \[([^\]]*)\]", r"allergies: [\1], allergies: []"),
    ("allergies-before", r"allergies: \[([^\]]*)\]", r"allergies: [], allergies: [\1]")]

def balanced(s):
    return s.count("[") == s.count("]") and s.count("{") == s.count("}") and s.count("(") == s.count(")")

def flags_of(line):
    w = shlex.split(line)
    if not w or w[0] != "check":
        return None
    out, i = [], 1
    while i < len(w):
        if w[i] in SKIP:
            i += 1 + SKIP[w[i]]
        else:
            out.append(w[i])
            i += 1
    return out

def cases():
    found = []
    ents = subprocess.run(["scripts/golden-entries.sh", "tests/golden"], capture_output=True, text=True).stdout.split()
    for e in ents:
        if os.path.isdir(e):
            p = os.path.join(e, "args")
            lines = [l.strip() for l in open(p, encoding="utf-8") if l.strip()] if os.path.isfile(p) else []
            src, files = e, None
        else:
            lines = []
            for l in open(e, encoding="utf-8", errors="replace"):
                if not l.startswith("// args: "):
                    break
                lines.append(l[len("// args: "):].strip())
            src, files = os.path.dirname(e), [os.path.basename(e)]
        for l in dict.fromkeys(lines or ["check"]):
            f = flags_of(l)
            if f is not None:  # scripts/run-golden.sh adds the golden's own file to every line
                named = [x for x in f if x.endswith(".ozen")]
                found.append((src, files and sorted(set(files + named)), f + (files or [])))
    for y in sorted(glob.glob("samples/*/expect.yaml")):
        ex = yaml.safe_load(open(y, encoding="utf-8")) or {}
        for run in ex.get("runs", []):
            f = []
            for k, flag in (("kitchen", "--kitchen"), ("options", "--options"), ("cooks", "--cooks")):
                if run.get(k) is not None:
                    f += [flag, str(run[k])]
            entry = run.get("entry", ex.get("entry"))
            f += ["--entry", entry] if entry else []
            f += flags_of("check " + " ".join(str(a) for a in run.get("args", []))) or []
            found.append((os.path.dirname(y), None, f))
    return found

def measure(cwd, flags):
    try:
        p = subprocess.run([OZEN, "check", "--format", "json", "--emit", "schedule"] + flags, cwd=cwd,
                           capture_output=True, timeout=60)
        d = json.loads(p.stdout.decode("utf-8", "replace"))
    except (subprocess.TimeoutExpired, ValueError):
        return None
    ds = d.get("diagnostics") or []
    safety = Counter(json.dumps([x["code"], x.get("args"), x.get("severity")]) for x in ds
                     if (x["code"].startswith("SAF") and x["code"] != "SAF002") or x["code"] == "SCH006")
    safety["wash"] = sum(1 for s in d.get("schedules") or [] for t in (s.get("schedule") or {}).get("tasks") or []
                         if t.get("kind") == "wash")
    return {"status": (d.get("outcome") or {}).get("status"), "safety": safety,
            "dup": any(x["code"] == "NAM014" and x.get("severity") == "error" for x in ds),
            "syn": any(x["code"].startswith("SYN") for x in ds),
            "names": sorted({x["name"] for x in ds if not x["code"].startswith("SAF") and x["code"] != "SCH006"})}

def relaxed(cwd, flags):
    allow, m = [], measure(cwd, flags)
    for _ in range(4):
        new = [n for n in (m or {}).get("names", []) if n not in allow]
        if not new:
            break
        allow += new
        m = measure(cwd, flags + sum((["--allow", n] for n in allow), []))
    return m

def lost(base, m):
    return any(m["safety"][k] < v for k, v in base["safety"].items() if v > 0)

def one(case):
    src, files, flags = case
    base = measure(src, flags)
    if base is None or sum(base["safety"].values()) == 0:
        return None
    rows = []
    with tempfile.TemporaryDirectory() as tmp:
        root = os.path.join(tmp, "base")
        if files is None:
            shutil.copytree(src, root, ignore=shutil.ignore_patterns("expected.out", "args", "out"))
        else:
            os.makedirs(root)
            for f in files:
                if os.path.isfile(os.path.join(src, f)):
                    os.makedirs(os.path.dirname(os.path.join(root, f)) or root, exist_ok=True)
                    shutil.copy(os.path.join(src, f), os.path.join(root, f))
        rels = sorted(os.path.relpath(os.path.join(d, f), root) for d, _, fs in os.walk(root) for f in fs
                      if f.endswith(".ozen") and f != "package.ozen")
        k = 0
        for rel in rels:
            text = open(os.path.join(root, rel), encoding="utf-8", errors="replace").read()
            for name, pat, rep in KINDS:
                hits = [mt for mt in re.finditer(pat, text)
                        if not name.startswith("diners") or balanced(mt.group(0))][:2]
                for mt in hits:
                    k += 1
                    mdir = os.path.join(tmp, "m%d" % k)
                    shutil.copytree(root, mdir)
                    with open(os.path.join(mdir, rel), "w", encoding="utf-8") as fh:
                        fh.write(text[:mt.start()] + mt.expand(rep) + text[mt.end():])
                    a, b = measure(mdir, flags), relaxed(mdir, flags)
                    silent = any(m is not None and m["status"] == "ok" and lost(base, m) for m in (a, b))
                    syn = a is not None and a["syn"]  # a kind that broke the syntax: counted apart
                    rows.append((src, rel, name, silent, not syn and (a is None or not a["dup"]), syn))
                    shutil.rmtree(mdir)
    return rows

with ThreadPoolExecutor(os.cpu_count() or 4) as ex:
    done = [r for r in ex.map(one, cases()) if r is not None]
rows = [x for r in done for x in r]
for x in rows:
    if x[3] or x[4]:
        print("%s: %s %s%s%s" % (x[0], x[1], x[2], " silent" if x[3] else "", " without NAM014" if x[4] else ""))
print("sweep: %d cases, %d mutants, %d silent, %d without NAM014, %d syntax" % (len(done), len(rows),
      sum(1 for x in rows if x[3]), sum(1 for x in rows if x[4]), sum(1 for x in rows if x[5])))
PY
```

```bash
# G-DU-CI, G-DU-PUBLIC
DU=plans/ozen-duplicates.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DU")
# G-DU-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-DU-PUBLIC is plan A's G-REPO-PUBLIC over the range (the table above, D3)
```

`G-DU-SWEEP` runs the build of `HEAD`; it reads each golden's `check` lines (other commands are left out, as they print
no safety judgement of their own) and each sample's runs. A mutant counts as silent when a run of it ends `result ok`
with fewer safety judgements than its input (the findings' "result ok" class); it counts as without `NAM014` when its
run as is has no error `NAM014`. The relaxed run allows every name the mutant shows but those of `SAF` and `SCH006`
(`washInserted`, whose allowing hides the `SCH006` lines the sweep counts, §3), up to four rounds, as the review's
sweep did; `NAM014` is fixed after Phase 1, so allowing it gives `SAF002` and keeps it. The kinds write a key twice
in the places of the findings: the `leaves:` kinds touch an ingredient's `leaves:` only (an action's `leaves: X on Y`
lines are keyed by their pair, S43), the record kind only an `initial` that writes `doneness`, and a match whose
brackets do not balance on its line (a `diners:` list over several lines) is skipped. A mutant whose run shows a
`SYN` diagnostic is counted apart (`Y syntax`), since the walk runs after the stage a syntax error stops (S78): at
writing it is one mutant of `removed/axis-prep`, whose input gives `SYN` diagnostics of removed syntax by itself.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-DUPLICATES` (new) | `lint` (from P2-2; `plan:plans/ozen-duplicates.md` from P1-2) | S57–S62: the registry, the duplicate goldens, the kinds of `ast.h`, the annotations' marks |
| `G-CORE-GOLDEN` | `linux` | S1–S51, S63, S74–S87: the goldens of §5.2 and the changed outputs of §9 |
| `G-CORE-UNIT`, `G-CORE-UNIT-LIST` | `linux`, `lint` | S54: `test_levels_fixed_codes` |
| `G-CORE-TABLES` | `lint` | S56: `core/src/diag_fixed.def`; the count of tables raised to 11 |
| `G-CORE-LAYERS` | `lint` | `core/src/keys.c`, `core/src/keys.def`, `core/src/diag_fixed.def` at their layers |
| `G-CORE-UNREAD-FIELDS`, `G-CORE-LANG-ITEMS`, `G-CORE-ESTIMATES-SEPARATE`, `G-DOCS-STRUCTURE` | `lint` | the field tables and the annotations' table read with their new column, in the scripts and in the tests that write rows |
| `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND` | `lint` | no code added or retired (D6) |
| `G-API-EMIT-SAME`, `G-API-SCHEMA` | `checks` | S9: `NAM014` the same whatever `--emit` asks; the JSON outputs of the new goldens |
| `G-API-ESTIMATES-LAYER` | `checks` | S44, S86: `NAM014` in an estimates section the same with the estimates on and off and with the package's variants; left out of `--blank-input` |
| `G-SAMPLE-CHECK`, `G-STD-CHECK`, `G-REND-OUTPUTS` | `checks` | S64: the samples, the std and the rendered outputs unchanged |
| `G-STD-PHRASES` | `checks` | S65, S66: the phrase in both languages |
| `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES` | `checks` | S55, S65, S67: the generated references; the example of "Writing twice" |
| `G-CORE-PROPS` | `checks` | the property tests on the goldens with the new code (`std_copy`, `split_merge`, `reindent`, `bundle_roundtrip`) |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | S61: the cases of `scripts/test-rules-core.sh` `duplicates-*`; S56: the case of `scripts/test-check-tables.sh`; S86: the case of `scripts/test-check-estimates-layer.sh`; S55: `scripts/test-refgen.sh` |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION`, `G-REPO-TEST-NAMES` | `checks`, `lint` | the goldens red at their parent; the green ones listed; no one-letter name in the new goldens |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a golden
green when added is a commit of its own (D1). Each golden's expected output is written by hand from §4 (the place, the
span of the second occurrence, the arguments of §4.1's table), not copied from the build that passes. Names of recipes,
menus and `let`s have two letters or more (`G-REPO-TEST-NAMES`).

| Test | What it decides | Task |
| --- | --- | --- |
| `core/tests/unit/test_levels.c` `test_levels_fixed_codes` (a parsed project with a `NAM014` relaxed by `--allow duplicateArgument`, `--allow NAM`, `--warn duplicateArgument`, and an `@allow`; each keeps error and adds one `SAF002`; an unknown argument of a call, `NAM013`, relaxed by name is lowered) | S52–S54 | P1-1 |
| red golden `levels/duplicate-fixed` (a call's named argument twice and `minDoneness` twice, the sites of the range start, with runs `--allow duplicateArgument`, `--allow NAM`, `--warn duplicateArgument`, `@allow(duplicateArgument)`, `@expect(duplicateArgument)`, an options' `allow: [duplicateArgument]`, a property group; `--format json`); red package golden `packages/dependency-duplicate` (a dependency's ingredient with `minDoneness` twice in one `props`: hidden at the range start, shown with the table) | S5, S6 | P1-1 |
| `scripts/test-check-tables.sh`: a row of `diag_fixed.def` naming an unknown code and one naming a retired code fail; `scripts/test-refgen.sh` and `refgen.py --check` after the line `- Fixed: yes` | S55, S56 | P1-1 |
| green goldens `defs/debug-fields` (`ozen debug fields`) and `defs/debug-annotations` (`ozen debug annotations`), committed before the tables change | S57, S59 | P1-2 |
| `scripts/test-rules-core.sh` `duplicates-pass`, `duplicates-row-without-golden`, `duplicates-golden-without-code`, `duplicates-kind-unlisted`, `duplicates-dead-row`, `duplicates-annotation-unmarked`, `duplicates-empty` (a registry and goldens in a scratch tree) | S57–S62 | P1-2 |
| red goldens `tests/golden/duplicates/fields-OWNER` for the 16 owners (`ingredient`, `ingredient-props`, `ingredient-estimates`, `ingredient-heating`, `part`, `part-props`, `trait`, `kind`, `kind-props`, `vessel`, `action`, `variant`, `kitchen`, `source`, `dish`, and the folder `fields-package`), each `ONCE` field written twice (one of them three times), a field as `name:` and as `name { }`, `EACH` fields with the same key; `tests/golden/duplicates/NAME` for each row of `core/src/keys.def` (records, constructs with `Pot` and `Diner`, type arguments in the five places of S16 and the forms of S17, S18, calls, annotation arguments, parameters of the five declarations, `let (…)`, ingredients lines in one block and two, two `ingredients` blocks, serve blocks, options fields with each field of S26 in a block and in a `--options FILE` run with and without `--cooks 2`, kitchen entries in one section and across, calibration keys, type fields, enum and axis values, `finer`, `check` names, variants, imports, concentration keys, part names, the set-like lists of S42 and S84, a bundle file's header, `estimates-properties`); `tests/golden/duplicates/annotations` (each `ONCE` and group annotation twice, two different serving annotations, a serving `property` beside a serving annotation, the `BY` pairs of S41 with the same key, `@supplied` twice with `--record` and without); `tests/golden/duplicates/syntax-first` (a syntax error beside a key twice: `SYN` only); each with `--format json`, one with `--format sarif`, `--estimates off`, `--record`, and a `build`, `render` and `debug ir` line; and the expected outputs of §4.8's existing goldens | S1–S4, S7–S46, S63, S74–S86 | P2-1 |
| green goldens (they give the same at the parent): `duplicates/not-duplicates` (S7, S8, S41, S43, S79, S83, S85: what is no duplicate), `duplicates/rebind-stays` (S25, S80), `duplicates/codes-stay` (S33, S35, S39, S45, S46: the other uses of `TYP008`, `NAM004`, `TYP017`, `EST003`, `EST006`, `PKG014`), `duplicates/allow-lists` (S27), `duplicates/bundle-refused` (`bundle` of a project with a key twice: exit 1, no file; S77) | S7, S8, S25, S27, S33, S35, S39, S41, S43, S45, S46, S77, S79, S80, S83, S85 | P2-1 |
| `scripts/test-check-estimates-layer.sh` `blank-input-duplicate` (a `NAM014` in a section is left out; any other non-`EST` diagnostic in a section still differs); `G-API-ESTIMATES-LAYER` on `duplicates/fields-ingredient-estimates` and `duplicates/estimates-properties` (on, off and the package's variants) | S44, S86 | P2-2 |
| `G-STD-PHRASES`; `G-DOCS-REFERENCE`; `G-DOCS-EXAMPLES` with "Writing twice"'s example; `grep -c 'is written twice' reference/diagnostics.md` is 1; `grep -c '^### Writing twice$' reference/language.md` is 1; `grep -c 'duplicateArgument' reference/language.md` is at least 3 more than at `START`; `grep -c 'duplicate' reference/estimates.md` and `grep -c 'written twice\|written once' reference/estimates.md` give no line of `EST003` | S65–S67, S88 | P2-2 |
| red goldens `duplicates/read-first-kitchen` (`--format json --emit schedule`: one `pot#1`), `duplicates/read-first-concentration` (one `TYP041`), `duplicates/read-first-diners` (the allergic diner first: `SAF004`; second: none), `duplicates/read-first-doneness` (`SAF001` of a first `raw`, in `initial` and in type arguments), `duplicates/read-first-options` (the first `cooks:` in the schedule's `cooks`), `duplicates/read-first-lines` (an ingredients line twice: `LIN006` at the second) | S47–S51, S87 | P3-1 |
| `G-DU-SWEEP` | S68 | P3-2, P4-2 |
| `G-DU-SAME`, `G-DU-SURFACE`, `G-DU-PUBLIC`, `G-DU-TIME` at each gate | S64, S69–S73 | every gate |

The machine checks cover the rule at every place of the registry, the fixed mark, the registry's completeness, the
reading after an error, the sweep and the boundaries; §8 holds what a person reads: the words, and whether the
choices of D9, D10 and D12 read as a writer expects.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | goldens `duplicates/*` | report nothing for a `Field` key | P2-1 |
| S1 | path | goldens `duplicates/*` with `--format json`, `--format sarif` | report the code in text only | P2-1 |
| S2 | bounds | goldens `duplicates/records`, `duplicates/fields-ingredient` (a key three times: two `NAM014`) | report only the second occurrence | P2-1 |
| S3 | data | goldens `duplicates/*` (the arguments of §4.1's table); `safety/min-doneness-field`, `config/severity-conflict` unchanged | give every place the declaration as its owner | P2-1 |
| S4 | normal | goldens `duplicates/*` (`error`) | report `NAM014` as a warning at a new site | P2-1 |
| S5 | normal | unit `test_levels_fixed_codes`; golden `levels/duplicate-fixed` | drop `NAM014` from `diag_fixed.def` | P1-1 |
| S5 | path | golden `levels/duplicate-fixed` (options' `allow:`, `@expect`, a group) | test the table only for flags | P1-1 |
| S6 | path | package golden `packages/dependency-duplicate` | hide a dependency's fixed error | P1-1 |
| S7 | not applied | green golden `duplicates/not-duplicates` | key the walk by the key alone across places | P2-1 |
| S8 | not applied | green golden `duplicates/not-duplicates` (`>=` and `<=`) | key a `StateArg` by its axis whatever its operator | P2-1 |
| S9 | path | goldens `duplicates/*` (`build`, `render`, `debug ir`, `--record`, `--estimates off` lines); `G-API-EMIT-SAME` | run the walk only for `check` | P2-1, P2-2 |
| S74 | path | golden `duplicates/options` (`--options FILE` with and without `--cooks 2`: one `NAM014` each); golden `duplicates/constructs` (a kitchen named by a binding) | walk the composed `<options>` source too | P2-1, P2-2 |
| S77 | path | green golden `duplicates/bundle-refused` | write the bundle before the check | P2-1 |
| S78 | order | golden `duplicates/syntax-first` | run the walk before the parser's errors stop the load | P2-1 |
| S10 | normal | golden `duplicates/fields-dish` | leave `dish` out of the walk | P2-1 |
| S11 | normal | golden `duplicates/concentration` | key the section, not its fields | P2-1 |
| S12 | normal | golden `duplicates/fields-ingredient` | mark `ingredient.leaves` `EACH` | P2-1 |
| S12 | data | `G-CORE-DUPLICATES` (each field of the owner in the golden) | drop one field from the golden | P1-2, P2-1 |
| S75 | bounds | golden `duplicates/fields-ingredient` (`axes:` and `axes { }`); `defs/fields-forms` (changed) | count a `Field` and a `Section` of one name apart | P2-1 |
| S13 | normal | goldens `duplicates/fields-ingredient-props`, `-part`, `-part-props`, `-trait`, `-kind`, `-kind-props`, `-vessel`; `safety/min-doneness-field` unchanged | report `minDoneness` twice from both the walk and `defcheck.c:1534` | P2-1 |
| S14 | normal | golden `duplicates/records` (`initial: { doneness: raw, doneness: done }`) | skip records inside a field | P2-1 |
| S15 | normal | golden `duplicates/part-names` | skip `Marker` children | P2-1 |
| S16 | path | golden `duplicates/type-arguments` (an ingredients line, a `buy`, a type value, an output, a requirement); `actiondef/signature-until` | walk the type arguments of an ingredients line only | P2-1 |
| S17 | normal | golden `duplicates/type-arguments` (`Allergen<kind:, kind:>`) | keep `NAM013` at `enum_args` | P2-2 |
| S18 | normal | golden `duplicates/type-arguments` (`Allergen<wheat, kind: egg>`) | keep `NAM013` for a taken slot | P2-2 |
| S19 | normal | goldens `duplicates/fields-action`, `-variant` | leave the `LINE` fields out of the walk | P2-1 |
| S79 | not applied | green golden `duplicates/not-duplicates` (three variants); `G-STD-CHECK`; `G-SAMPLE-CHECK` | mark `action.variant` `ONCE` | P2-1 |
| S79 | normal | golden `duplicates/variants` (one name twice) | key variants by the field `variant` | P2-1 |
| S20 | normal | `names/arity-duplicate`, `typeargs/value-arg-count`, `control/untaken-checks` unchanged (`G-DU-SAME`) | report a named argument twice from the walk and the call site | P2-2 |
| S20 | bounds | golden `duplicates/calls` (positional then named) | drop the call site's slot check | P2-2 |
| S21 | normal | golden `duplicates/parameters` (recipe, menu, action, trait, value) | keep `NAM003` in `bind_params` | P2-2 |
| S22 | normal | golden `duplicates/let-names` | keep `NAM003` for `let (a, a)` | P2-2 |
| S23 | normal | golden `duplicates/ingredients` (one block, two blocks) | key the lines per block | P2-1 |
| S24 | normal | golden `duplicates/ingredients` (two blocks) | treat `Ingredients` as unkeyed | P2-1 |
| S25 | not applied | green golden `duplicates/rebind-stays`; `names/let-rebind` unchanged | report a `let` rebind as `NAM014` | P2-1 |
| S80 | not applied | green golden `duplicates/rebind-stays` (a parameter and a line of one name) | key the parameters and the lines as one place | P2-1 |
| S26 | normal | golden `duplicates/options` (each field of S26) | key the options block by the std's fields only | P2-1 |
| S26 | path | golden `duplicates/options` (a project's options type; a `--options FILE`) | walk the project's modules only | P2-1 |
| S27 | not applied | green golden `duplicates/allow-lists`; `config/severity-conflict`, `levels/options-names` unchanged | report a name in two lists from the walk too | P2-1 |
| S28 | normal | golden `duplicates/constructs` (`allergies` and `picks` twice) | keep merging `allergies` without the error | P2-1 |
| S29 | normal | golden `duplicates/constructs` (`Pot { count: 1, count: 3 }`) | skip a construct's entries | P2-1 |
| S30 | normal | `silent/kitchen-entry` (changed); golden `duplicates/kitchen-entries` | keep `NAM004` at `defcheck.c:1632` | P2-2 |
| S30 | bounds | golden `duplicates/kitchen-entries` (across `tools` and `tableware`) | key the entries per section | P2-1 |
| S31 | normal | goldens `duplicates/fields-kitchen`, `duplicates/calibration` | leave `smallTools` out | P2-1 |
| S32 | normal | goldens `duplicates/type-fields`, `-enum-values`, `-axis-values`, `-finer`, `-checks`, `duplicates/fields-source` | keep `TYP008` for an axis value twice | P2-1, P2-2 |
| S33 | not applied | green golden `duplicates/codes-stay` (`TYP008` unreachable, contradiction) | drop `TYP008` with the duplicate part | P2-1 |
| S34 | normal | golden `duplicates/fields-package` (folder) | walk modules but not the manifest | P2-1 |
| S34 | data | golden `duplicates/fields-package` (`requires` key twice) | key `requires` but not its record | P2-1 |
| S76 | normal | golden `duplicates/bundle-header` (`entry:` twice) | leave the bundle file's header out of the walk | P2-1 |
| S35 | not applied | green golden `duplicates/codes-stay`; `names/duplicate-definition`, `dish/duplicate-name` unchanged | move `resolve.c:463` to `NAM014` | P2-1 |
| S36 | normal | `argcheck/serve-duplicate` (changed); golden `duplicates/serve-blocks` | keep `NAM004` at `sema.c:9141` | P2-2 |
| S37 | normal | golden `duplicates/annotations`; `defs/annotation-forms`, `control/untaken-annotation` (changed) | mark `useWithin` `BY` | P2-1 |
| S37 | data | `G-CORE-DUPLICATES` (each `ONCE` annotation in the golden) | leave one `ONCE` annotation out of the golden | P1-2, P2-1 |
| S38 | normal | `silent/annotation-two-timings` (changed); golden `duplicates/annotations` (serving and vessel groups) | keep `TYP017` for `*serving > 0` | P2-2 |
| S81 | path | golden `duplicates/annotations` (`property whileHot` beside `@frozen`); `silent/annotation-two-timings` | check the annotations before their properties resolve | P2-2 |
| S39 | not applied | green golden `duplicates/codes-stay` (a wrong target, `@useWithin` on a label, `@sameVessel` unmet) | drop `TYP017` at `defcheck.c:1369` | P2-1 |
| S40 | normal | `record/supplied-twice`, `record/lines-bad`, `record/mark-problems` (changed) | keep `TYP025 "duplicate"` | P2-2 |
| S82 | not applied | `record/marks-off`, `record/marks-off-record` (changed); golden `duplicates/annotations` (without `--record`) | report the record's marks only with the record checks on | P2-2 |
| S41 | not applied | green golden `duplicates/not-duplicates`; `record/position-several`, `record/source-undefined`, `record/not-recorded-twice` unchanged | mark `source` `ONCE` | P2-1 |
| S41 | bounds | golden `duplicates/annotations` (`@allow(a) @allow(a)`, `@source(step: 1) @source(step: 1)`) | key a `BY` annotation by its name only | P2-1 |
| S83 | not applied | green golden `duplicates/not-duplicates` (`@source(step: 1, step: 3)`); `record/coverage-uncovered` unchanged | key `@source`'s positions inside one annotation | P2-1 |
| S42 | normal | golden `duplicates/set-lists` (each list of S42) | key `NAMES` fields by the field only | P2-1 |
| S84 | normal | golden `duplicates/set-lists` (each list of S84); `config/severity-same-list` (changed) | leave the options' lists out of the walk | P2-1 |
| S85 | not applied | green golden `duplicates/not-duplicates` (`{ x, x }`, `uses Pot, Pot`, a call's list); `LIN001` unchanged | key a plate's items | P2-1 |
| S43 | bounds | `defs/kind-leaves-lines` unchanged; golden `duplicates/fields-action` (the same pair twice) | key `leaves:` lines by the field name | P2-1 |
| S44 | normal | goldens `duplicates/fields-ingredient-estimates`, `-ingredient-heating`, `duplicates/estimates-properties`; the five goldens of §4.8 (changed) | skip the estimates' sections in the walk | P2-1, P2-2 |
| S44 | path | the same goldens with `--estimates off`; `G-API-ESTIMATES-LAYER` | run the walk only with the estimates on | P2-2 |
| S86 | normal | `test-check-estimates-layer.sh` `blank-input-duplicate`; `G-API-ESTIMATES-LAYER` | leave `blocked` as it is | P2-2 |
| S45 | not applied | green golden `duplicates/codes-stay` (`EST003` unknown key, `EST006`) | drop `EST003` with its duplicate part | P2-1 |
| S46 | not applied | green golden `duplicates/codes-stay` (`PKG014`) | report `PKG014`'s case as `NAM014` | P2-1 |
| S47 | normal | goldens `duplicates/read-first-*` | keep `ozni_sema_block_value` last | P3-1 |
| S47 | path | golden `duplicates/read-first-lines` (`LIN006` at the second line) | keep `lookup_local` from the back | P3-1 |
| S48 | normal | golden `duplicates/read-first-kitchen` | keep both entries in `load_kitchen` | P3-1 |
| S49 | normal | golden `duplicates/read-first-concentration` | judge each key | P3-1 |
| S50 | normal | golden `duplicates/read-first-diners` (allergic first) | read the last `diners:` | P3-1 |
| S87 | normal | golden `duplicates/read-first-diners` (allergic second) | merge the two `diners:` | P3-1 |
| S51 | normal | golden `duplicates/read-first-doneness` | keep `leaf_effects`' order | P3-1 |
| S52 | data | `G-CORE-TABLES` (the table); unit `test_levels_fixed_codes` | remove the row | P1-1 |
| S53 | normal | unit `test_levels_fixed_codes`; golden `levels/duplicate-fixed` | read the table only in `--allow` | P1-1 |
| S54 | normal | `G-CORE-UNIT` | drop the test from `tests.def` (`G-CORE-UNIT-LIST`) | P1-1 |
| S54 | not applied | unit `test_levels_fixed_codes` (a call's `NAM013` lowered) | treat every `NAM` code as fixed | P1-1 |
| S55 | documents | `G-DOCS-REFERENCE` (`refgen.py --check`); `scripts/test-refgen.sh`; `grep -c '^- Fixed: yes' reference/diagnostics.md` equals the table's rows plus the live `SAF` codes of error or warning | print the line for `SAF002` | P1-1 |
| S56 | data | `scripts/test-check-tables.sh` (unknown, retired) | accept any code | P1-1 |
| S57 | data | `G-CORE-DUPLICATES`; `test-rules-core.sh` `duplicates-pass`; green goldens `defs/debug-fields`, `defs/debug-annotations` unchanged | write `ONCE` for `action.leaves`; print the column in `debug fields` | P1-2 |
| S58 | data | `test-rules-core.sh` `duplicates-kind-unlisted`, `duplicates-dead-row` | stop reading `ast.h` | P1-2 |
| S59 | data | `test-rules-core.sh` `duplicates-annotation-unmarked` | skip annotations without a mark | P1-2 |
| S60 | normal | `G-CORE-DUPLICATES` (`lint`) | — (the goal itself; broken by S61's cases) | P2-2 |
| S61 | bounds | `test-rules-core.sh` `duplicates-row-without-golden`, `-golden-without-code`, `-kind-unlisted`, `-dead-row`, `-annotation-unmarked`, `-empty` | pass when the golden is missing | P1-2 |
| S62 | cost | `G-DU-LINT`'s time of `G-CORE-DUPLICATES` (`time python3 -B scripts/rules_core.py duplicates` under 1 s) | build the compiler in the lint | P2-2 |
| S63 | path | goldens `duplicates/options` (`--options FILE`), `duplicates/fields-kitchen` (`--kitchen FILE`), `duplicates/fields-package`, `duplicates/bundle-header`, `packages/dependency-duplicate` | walk the root module only | P2-1, P2-2 |
| S64 | data | `G-DU-SAME` (no line for `samples`, `renderers/test/inputs`); `G-STD-CHECK`; `G-DOCS-EXAMPLES` | key the std's parents by name only (`OvenRange`) | every gate |
| S65 | documents | `G-STD-PHRASES`; `G-DOCS-REFERENCE`; §5.2's grep | leave the phrase as it is | P2-2 |
| S66 | documents | `G-STD-PHRASES` (both languages) | leave `ja.ftl` as it is | P2-2 |
| S67 | documents | `G-DOCS-EXAMPLES` (the example of "Writing twice"); §5.2's greps | drop the section | P2-2 |
| S88 | documents | §5.2's grep of `reference/estimates.md` | leave the row of `EST003` | P2-2 |
| S68 | path | `G-DU-SWEEP` | read the last `diners:` and remove `NAM014` from the table | P3-2, P4-2 |
| S69 | data | `G-DU-SAME` | change an output without a line of §9 | every gate |
| S70 | boundary | `G-DU-SURFACE` (first two numbers) | touch `cli/src` | every gate |
| S71 | boundary | `G-DU-PUBLIC` | add a home path to a commit message | every gate |
| S72 | cost | `G-DU-TIME` | walk each file once per declaration | every gate |
| S73 | boundary | `G-DU-SURFACE` (third number) | run `scripts/bump-version.sh` | every gate |
| S89 | normal | golden `duplicates/rule-cases` (a target twice, a level without a target twice, a rule without a name) | list `Rule` and `RuleCase` as unkeyed | P4-1 |
| S90 | bounds | golden `duplicates/deep-records` (127 braces) | stop the walk at 256 levels | P4-1 |
| S84 | path | golden `duplicates/diner-records` (a diner written as a record) | key the lists of a `Diner` construct only | P4-1 |
| S75 | path | golden `duplicates/options-forms` (`strict` and `strict: off`, `estimates { }` and `estimates: on`) | key an options block's fields only | P4-1 |
| S47 | path | goldens `duplicates/read-first-levels`, `duplicates/set-lists` (one `expectUnfulfilled`) | read every name of a level annotation | P4-1 |

The audit of P4-1 (2026-12-18, a subagent that read §1, §3, §4, §5.2, §5.3, §8, the registries, `core/src/keys.c` and
the range's goldens and cases, and probed the build of `c12db6ec`) found five faults, each fixed with its golden first:
a rule's case written twice was unkeyed and the scheduler read the first, so `none before RawEdible, wash before
RawEdible` dropped the wash with `result ok` (S89); the walk stopped at 256 levels of the tree, so a key written twice in
a record 127 braces deep passed (S90); the lists of a diner written as a record were not keyed (S84); an options
block's bare names and sections were not keyed beside its fields (S75); the levels read every name and every
annotation of a level annotation written twice, giving `expectUnfulfilled` twice (S47). A mutation of each of the 40
calls of `ozni_key_first` and `ozni_annotation_first` to `true` showed that the goldens pin the reading of 13 of them;
the call sites' skips (`defcheck.c`, `sema.c`, `state.c`, four sites) are held by `G-DU-SAME` only, and 23 readers of
§4.3 give the same goldens either way, some because the mutant is equivalent; each stays beside a `NAM014` error, so
no safety judgement is lost. S63's std and estimates package are reached by no test, since neither writes a key twice.
Outside this plan: an options block's bare names and sections are read by nothing even once (`strict` alone is
silent), and `collect_notes` of `core/src/levels.c` recurses without a bound (a stack overflow under AddressSanitizer
on a chain of 45000 operators). No item of §8 can move to a command.

Mutation checks that break the implementation are run in a scratch worktree and recorded as one line of the task's
commit message; those that break an input (a registry without a golden, a table row naming a retired code) are
self-test cases committed before the change.

The independent audit of the draft (2026-12-17, a subagent that read §1, §4, §8, the registry's lists of §3 and the
draft's §5 to §7, and ran probes on a build of `7afe2769`) gave 24 findings (7 high, 12 medium, 5 low). Each is a change
of the plan above:

- High: `action.variant` would have been `ONCE`, making every action with variants an error (1): D8, S57, S79. The
  sweep's kinds made syntax errors (`diners:` over lines), non-duplicates (`initial` without `doneness`, an action's
  `leaves:` line) and a relaxed run that hid `SCH006` (2): §5's block and paragraph, S68. A serving group needs a
  `property` resolved (3): D8, D12, S81. `ozen bundle` refuses a project with an error, and `G-BUNDLE-STABLE` takes no
  case (4): S9, S77, §5.1. The layer check's `--blank-input` would see a `NAM014` in a section (5): D13, S86, §8. The
  changed outputs missed `defs/fields-forms`, `record/mark-problems`, `record/marks-off`, `record/marks-off-record`,
  `config/severity-same-list` (6): §3, §4.8, S75, S82, S84. The dependency's golden could not pass at P1-1 with a
  `leaves:` written twice (7): §5.2 uses `minDoneness` twice.
- Medium: `@source`'s key (8): D12, S41, S83. The set-like lists of the options, the diners, `smallTools` and the levels'
  annotations (9): D10, S84, §3. A field and a section of one name (10): S75. A parameter and an ingredients line of
  one name, and where `LIN006` goes (11): D11, S80, S47. The owner argument (12): S3 and §4.1's table, D16's example.
  The composed sources, a binding's copies and a bundle file's header (13): D8, §1, S74, S76. No golden ran `debug
  fields` (14): §5.2's green goldens. The documents `reference/estimates.md` and `reference/language.md:1861` (15):
  S67, S88, §4.10. `- Fixed: yes` for `SAF002` (16): D7, S55. The kinds named "once" in `keys.def` (17): D17, S58. The
  sweep's file list and timeouts (18): §5's block. `render`, the syntax error's order, three writings, the diners in
  the other order (19): S9, S78, S2, S87.
- Low: the facts of §3 (20): corrected (`resolve.c:614`, `sema.c:1602`, `sema.c:6295`, 20 subcommands, `:122`, five
  goldens listing the definitions, `test-check-tables.sh`, the 53 and the 45 of §1). Files of §7 and `G-DU-SURFACE`
  (21): `core/README.md`, `core/src/bundle.c`, `docs/gates.md`, `scripts/test-refgen.sh`, the tests that write rows;
  the marks are bare tokens. S67's count (22): an exact heading and a count above `START`. Words a command cannot
  decide in §6 (23): P3-2, P4-1 and R7 reworded. The unit test's example of a code that is lowered (24): a call's
  `NAM013`, not the std's `Allergen`'s.

---

## 6. Phases and tasks

Each phase gate runs `G-DU-PUSH`, `G-DU-SAME`, `G-DU-SURFACE`, `G-DU-TIME`, `G-DU-PUBLIC`, `scripts/goals.sh
G-REPO-NOREPLY`, pushes, and reads `G-DU-CI` before the next phase; from the phase gate P3 on, it runs `G-DU-SWEEP` too.
Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's mutation check
(§5.3, "Break it by") is part of each task's done condition: the break makes the test fail and the undo makes it pass,
recorded as a self-test case or one line of the commit message. A task that changes outputs writes their `- Changed
output:` lines in §9 before its phase gate; its red expected outputs, its green goldens and its code are separate
commits, in that order, and the green commit's SHA is a line of `scripts/red-first-exceptions.txt` (D1).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | The decisions of §2 were decided on 2026-12-17; check them again against the facts at the range start (a fact that contradicts one goes to the owner before the work goes on); commit this file and the overview item (``- `plans/ozen-duplicates.md`: a key written twice is one fixed error, `NAM014` (plan B1); goals `G-DU-*`. In progress.``, generated files by `scripts/rulesync.sh generate`); record the range start and the not-run goals in §9; the confirmations of §3.1 for P0-1 (D3's two blocks replaced if A made them standing) | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-duplicates.md` is 18, `grep -c '^### D[0-9]*\. .*\[open\]' plans/ozen-duplicates.md` is 0, `grep -c '^- \*\*Decision:\*\*' plans/ozen-duplicates.md` is 18; the range start equals `git rev-parse HEAD~1` at that commit; the two commands of the end of §6 give nothing and 0; `G-DU-LINT` |
| P0-2 | Phase gate (push of the start) | `G-DU-CI` |

### Phase 1 — the fixed mark and the registry

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D7: the unit test, the red goldens `levels/duplicate-fixed` and `packages/dependency-duplicate` (on the `NAM014` sites of the range start), and the cases of `scripts/test-check-tables.sh` and `scripts/test-refgen.sh` first; then `core/src/diag_fixed.def`, its reading in `core/src/levels.c`, its rows in `scripts/layers.txt`, `core/README.md` and `scripts/check-tables.py` (`G-CORE-TABLES`' count in `ci/goals.tsv`), `- Fixed: yes` in `tools/refgen/refgen.py`, `reference/diagnostics.md` and `reference/ai-guide.md` regenerated, `reference/language.md`'s two sentences (`:966`–`:975`, `:2003`); the lines of §9 (S5, S6, S52–S56) | its tests fail at the parent and pass; `G-CORE-UNIT`; `G-CORE-UNIT-LIST`; `G-CORE-GOLDEN`; `G-CORE-TABLES`; `G-CORE-LAYERS`; `G-REPO-SELFTESTS`; `G-DOCS-REFERENCE`; `G-DOCS-EXAMPLES`; `G-DU-SAME` with the lines of §9 |
| P1-2 | D8, D10, D12: the green goldens `defs/debug-fields` and `defs/debug-annotations` in a commit of their own; the cases of `scripts/test-rules-core.sh` first; the column of `core/src/fields.def` and `core/src/estimate_fields.def` and their readers (`core/src/defcheck.c`, `core/src/estimate_check.c`, `scripts/rules_core.py`'s `unread-fields`, and the rows written by `scripts/test-check-lang-items.sh`, `scripts/test-check-estimates-separate.sh` and `scripts/test-rules-docs.sh`); the mark of `core/src/annotations.def` and its readers (`core/src/defcheck.c`, `scripts/rules_docs.py`); `core/src/keys.def` and its rows in `scripts/layers.txt` and `core/README.md`; `rules_core.py duplicates`; the row `G-CORE-DUPLICATES` with the gate `plan:plans/ozen-duplicates.md`; the confirmation of §3.1 for P1-2 (S57–S59, S61) | the script's cases fail at the parent and pass; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE`; `G-CORE-UNREAD-FIELDS`; `G-CORE-LANG-ITEMS`; `G-CORE-ESTIMATES-SEPARATE`; `G-DOCS-STRUCTURE`; `G-CORE-LAYERS`; `defs/debug-fields` and `defs/debug-annotations` pass; `G-DU-SAME` with no new line but the two green goldens' |
| P1-3 | Phase gate | `G-DU-PUSH`, `G-DU-SAME`, `G-DU-SURFACE`, `G-DU-TIME`, `G-DU-PUBLIC`, `G-DU-CI` |

### Phase 2 — the one check

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D10–D13: the red goldens of `tests/golden/duplicates/` and the expected outputs of §4.8's existing goldens in one commit; the green goldens in another, named in `scripts/red-first-exceptions.txt` (S1–S4, S7–S46, S63, S74–S86) | `python3 -B scripts/rules_core.py duplicates` passes; `G-REPO-TEST-NAMES`; `G-CORE-GOLDEN` fails on each red golden and on no other input at that commit |
| P2-2 | D6, D8, D11–D13, D16: `core/src/keys.c` (the walk and the helper) and its call, `core/CMakeLists.txt`, its rows in `scripts/layers.txt` and `core/README.md`; the annotations' check in `core/src/defcheck.c`; the moved sites (`NAM003` in `core/src/resolve.c`, `NAM004` in `core/src/defcheck.c` and `core/src/sema.c`, `TYP008` in `core/src/state.c`, `TYP017` and `NAM013` in `core/src/defcheck.c`, `TYP025` in `core/src/sema.c`, `EST003` in `core/src/estimate_check.c`), `minDoneness`'s site removed, the call sites' skip; the case of `scripts/test-check-estimates-layer.sh` first, then `blocked` in `scripts/check-estimates-layer.py` and its reason in `docs/gates.md`; the phrases; "Writing twice" and `TYP025`'s list in `reference/language.md`; the rows of `EST003` in `reference/estimates.md`; `reference/diagnostics.md` and `reference/ai-guide.md` regenerated; `G-CORE-DUPLICATES` moved to `lint`; the lines of §9; the confirmation of §3.1 for P2-2 (S5–S46, S60, S62–S67, S74–S86, S88) | P2-1's goldens pass; `G-CORE-GOLDEN`; `G-CORE-DUPLICATES` at `lint`; `G-API-EMIT-SAME`; `G-API-ESTIMATES-LAYER`; `G-REPO-SELFTESTS`; `G-STD-PHRASES`; `G-STD-CHECK`; `G-DOCS-REFERENCE`; `G-DOCS-EXAMPLES`; `G-CORE-PROPS`; §5.2's greps of the documents; `G-DU-SAME` with the lines of §9 |
| P2-3 | Phase gate | `G-DU-PUSH`, `G-DU-SAME`, `G-DU-SURFACE`, `G-DU-TIME`, `G-DU-PUBLIC`, `G-DU-CI` |

### Phase 3 — what is read, and the sweep

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D9: the red goldens `duplicates/read-first-*` first; then `ozni_key_first` and the readers of §4.3, `core/src/bundle.c`'s header; the lines of §9; the confirmation of §3.1 for P3-1 (S47–S51, S87) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-CORE-PROPS`; `G-DU-SAME` with the lines of §9 |
| P3-2 | D17: run `G-DU-SWEEP`; for each line it prints (`silent` or `without NAM014`), a golden that reproduces the mutant is committed red, then the change that makes it pass (S68) | `G-DU-SWEEP` prints `0 silent, 0 without NAM014`; each golden added fails at its parent |
| P3-3 | Phase gate, with `G-DU-SWEEP` | `G-DU-PUSH`, `G-DU-SAME`, `G-DU-SURFACE`, `G-DU-TIME`, `G-DU-PUBLIC`, `G-DU-SWEEP`, `G-DU-CI` |

### Phase 4 — the audit and the end

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | Audit: a subagent reads §1, §3, §4, §8, the registry and the goldens and cases written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each finding gets a row of §5.3 or a sentence at its end, and a fault it finds is fixed with its test first | the two commands of the end of §6 give nothing and 0; each finding is named at the end of §5.3; the goals of each fix |
| P4-2 | Last gate: `G-DU-PUSH`, `G-DU-SAME`, `G-DU-SURFACE`, `G-DU-TIME`, `G-DU-PUBLIC`, `G-DU-SWEEP`; push | the six goals; `G-DU-CI` |
| P4-3 | The commit that records the end in §9, moves this file to a line of `plans/README.md` and removes the overview item; push (D18) | after it, `test ! -e plans/ozen-duplicates.md`, `grep -c 'ozen-duplicates' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-duplicates.md' plans/README.md` is 1, `grep -c 'G-DU-\|plan:plans/ozen-duplicates' ci/goals.tsv` is 0, `grep -cP '^G-CORE-DUPLICATES\tlint\t' ci/goals.tsv` is at least 1, `G-DU-PUBLIC`, and `G-DU-CI` |

The coverage of this file is checked by two commands (P0-1, P4-1), which give nothing and 0:

```bash
# every S of §4 has a row in §5.3 (no output)
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-duplicates.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-duplicates.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
# every item of §8 has its reason (0)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-duplicates.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2; D7 | `core/src/diag_fixed.def`, `core/src/levels.c`, `core/tests/unit/test_levels.c`, `core/tests/unit/tests.def`, `tests/golden/levels/duplicate-fixed.*`, `tests/golden/packages/dependency-duplicate/`, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `scripts/layers.txt`, `core/README.md`, `ci/goals.tsv` (`G-CORE-TABLES`' count), `tools/refgen/refgen.py`, `scripts/test-refgen.sh`, `reference/diagnostics.md`, `reference/ai-guide.md`, `reference/language.md` (two sentences), `scripts/red-first-exceptions.txt`, this file (§9) |
| P1-2 | P1-1 (both change `scripts/layers.txt` and `core/README.md`); D8, D10, D12 | `tests/golden/defs/debug-fields.*`, `tests/golden/defs/debug-annotations.*`, `core/src/fields.def`, `core/src/estimate_fields.def`, `core/src/annotations.def`, `core/src/keys.def`, `core/src/defcheck.c` (the macros), `core/src/estimate_check.c` (the macro), `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `scripts/test-check-lang-items.sh`, `scripts/test-check-estimates-separate.sh`, `scripts/test-rules-docs.sh`, `scripts/rules_docs.py`, `scripts/layers.txt`, `core/README.md`, `scripts/red-first-exceptions.txt`, `ci/goals.tsv` (`G-CORE-DUPLICATES`), this file (§9) |
| P1-3 | P1-2 | this file (§9) |
| P2-1 | P1-3; D10, D11, D12, D13 | `tests/golden/duplicates/`, the expected outputs of §4.8's existing goldens, `scripts/red-first-exceptions.txt`, this file (§9) |
| P2-2 | P2-1; D6, D8, D11, D12, D13, D16 | `core/src/keys.c`, `core/src/keys.h`, `core/CMakeLists.txt`, `core/README.md`, `core/src/resolve.c`, `core/src/defcheck.c`, `core/src/sema.c`, `core/src/sema_int.h`, `core/src/state.c`, `core/src/estimate_check.c`, `core/src/run.c` or `core/src/check.c` (the call), `scripts/layers.txt`, `scripts/check-estimates-layer.py`, `scripts/test-check-estimates-layer.sh`, `docs/gates.md`, `ci/goals.tsv` (the gate of `G-CORE-DUPLICATES`), `phrases/en.ftl`, `phrases/ja.ftl`, `reference/language.md` ("Writing twice", `TYP025`'s list), `reference/estimates.md`, `reference/diagnostics.md`, `reference/ai-guide.md`, this file (§3, §4.10, §9) |
| P2-3 | P2-2 | this file (§9) |
| P3-1 | P2-3; D9 | `core/src/sema.c`, `core/src/sema_int.h`, `core/src/state.c`, `core/src/ledger.c`, `core/src/plan.c`, `core/src/resolve.c`, `core/src/defcheck.c`, `core/src/bundle.c`, `core/src/estimate.c` (if D13's estimates read the first by a change of theirs), `tests/golden/duplicates/read-first-*`, `scripts/red-first-exceptions.txt`, this file (§4.3, §9) |
| P3-2 | P3-1 | for a fault it finds, the files of the part it concerns and a golden |
| P3-3 | P3-2 | this file (§9) |
| P4-1 | P3-3 | this file; for its findings, the files of the part they concern |
| P4-2 | P4-1 | this file (§9) |
| P4-3 | P4-2 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

`core/src/estimate.c` is changed by P3-1 only if the estimates' reader of a section does not already read the first
(`child`, `core/src/estimate.c:100`–`:118`, reads the first today); if it is, P3-1 adds it to `G-DU-SURFACE`'s
exclusions with its reason. Every task of Phases 1 to 3 runs after the one before it: P1-1 and P1-2 share
`scripts/layers.txt` and `core/README.md`, P2-1 writes the expected outputs P2-2 makes pass, and P2-2 and P3-1 share
`core/src/sema.c`, `core/src/state.c` and `core/src/defcheck.c`.

---

## 8. Handed to the user

- The words of `NAM014` in English and Japanese (D16: `diners of Options is written twice`, `Options の diners を 2 回書いています`) — Reason a command cannot decide: whether a sentence reads well to a writer is a person's reading.
- Whether the diagnostics behind a `NAM014` help a writer who is fixing it (D9: an allergic first diner keeps `SAF004`, an allergic second diner gives none until the duplicate is removed; a first `raw` keeps `SAF001`); the goldens `duplicates/read-first-*` pin what is given — Reason a command cannot decide: whether an extra diagnostic helps or distracts is a person's reading of the output.
- Whether the lines D10 and D12 draw read as writers expect (a repeated `leaves: rawMeat, rawMeat` or `deny: [unended, unended]` is an error, `uses Pot, Pot` is not; `@supplied` twice is an error with the record checks off) — Reason a command cannot decide: which repeats carry meaning is a choice about the language, which the goldens record but cannot make.

---

## 9. Record

Only five kinds of line: the range start, the goals not run on this machine, the phase gates, the changed outputs
(`- Changed output: CONTEXT | PATH | REASON`, the order `scripts/compare-outputs.py` reads, written by the task that
changes them) and the end. Facts found while working change §3, §4 and §5 directly.

- Range start: 7bcf59719af2bae02cc6cc7f78e5e2bb77fa3681
- Not run on this machine (`G-DU-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0-2: push `5bbdbe5c` (the start); ci.yml run 50059106660 and agents.yml run 50059106741 succeeded.
- Phase gate P1-3: the first `push-local` failed `G-API-FORMATS`, `G-API-IR-INVARIANT` and `G-API-SCHEMA` (the goldens `defs/debug-fields` and `defs/debug-annotations` were folders with no package, which those checks run `check` on); `134459d7` gave each a package; then `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DU-SAME` `compare: 2577 contexts, 80903 runs, 0 differ, 229 allowed, 0 stale, 0.3% allowed`; `G-DU-SURFACE` `surface: 0 0 0`; `G-DU-TIME` (`G-CORE-SPEED`) and `G-DU-PUBLIC` (`G-REPO-PUBLIC`) pass; push `134459d7`; ci.yml run 50077076821 and agents.yml run 50077076826 succeeded.
- Phase gate P2-3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DU-SAME` `compare: 2642 contexts, 83369 runs, 0 differ, 2936 allowed, 0 stale, 3.5% allowed`; `G-DU-SURFACE` `surface: 0 0 0`; `G-DU-TIME` (`G-CORE-SPEED`) and `G-DU-PUBLIC` (`G-REPO-PUBLIC`) pass; push `90f6f3cb`; ci.yml run 50094198852 and agents.yml run 50094198647 succeeded.
- Phase gate P3-3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DU-SAME` `compare: 2652 contexts, 83674 runs, 0 differ, 3187 allowed, 0 stale, 3.8% allowed`; `G-DU-SURFACE` `surface: 0 0 0`; `G-DU-SWEEP` `sweep: 328 cases, 401 mutants, 0 silent, 0 without NAM014, 1 syntax`; `G-DU-TIME` (`G-CORE-SPEED`) and `G-DU-PUBLIC` (`G-REPO-PUBLIC`) pass; push `c12db6ec`; ci.yml run 50104328349 and agents.yml run 50104328354 succeeded.
- Phase gate P4-2 (after the audit P4-1): the first `push-local` failed `G-API-ESTIMATES-LAYER` on `duplicates/options-forms` (a field `estimates` beside an estimates section: blanking removes one of the two), mended by `fafd7ed8` with its case first; then `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DU-SAME` `compare: 2660 contexts, 83895 runs, 0 differ, 3387 allowed, 0 stale, 4.0% allowed`; `G-DU-SURFACE` `surface: 0 0 0`; `G-DU-SWEEP` `sweep: 328 cases, 401 mutants, 0 silent, 0 without NAM014, 1 syntax`; `G-DU-TIME` (`G-CORE-SPEED`) and `G-DU-PUBLIC` (`G-REPO-PUBLIC`) pass; push `d6b2d3c7`; ci.yml run 50123431242 and agents.yml run 50123431411 succeeded.
- End (2026-12-18): a key written twice anywhere a writer names one, a field, a record's key, an axis, an argument, a parameter, a name a block binds, an annotation, an item of a set-like list, a rule's case, is one fixed error, `NAM014 duplicateArgument`, which no relaxation lowers (`core/src/diag_fixed.def`), reported by one walk over every file a user or a package wrote (`core/src/keys.c`, the registry `core/src/keys.def` and the tables' columns); every later stage reads the first written; `G-CORE-DUPLICATES` (lint) wants a golden of each keyed place; the duplicate sweep finds no silent loss. No version changed; the release `0.9.0` comes at the end of plan B2.
- Changed output: tests/golden/levels/duplicate-fixed --allow duplicateArgument plain.ozen | * | NAM014 is fixed (D7, S5): --allow by name keeps the error and gives SAF002 at the start of the file
- Changed output: tests/golden/levels/duplicate-fixed --allow NAM plain.ozen | * | NAM014 is fixed (D7, S5): --allow of its category keeps the error and gives SAF002 at the start of the file
- Changed output: tests/golden/levels/duplicate-fixed --warn duplicateArgument plain.ozen | * | NAM014 is fixed (D7, S5): --warn keeps the error and gives SAF002 at the start of the file
- Changed output: tests/golden/levels/duplicate-fixed --options relaxed.ozen plain.ozen | * | NAM014 is fixed (D7, S5): an options block's allow keeps the error and gives SAF002 at the start of the file
- Changed output: tests/golden/levels/duplicate-fixed annotated.ozen | * | NAM014 is fixed (D7, S5): @allow, @expect and a property group keep the error and give SAF002 at each annotation
- Changed output: tests/golden/packages/dependency-duplicate | * | NAM014 is fixed (D7, D15, S6): a dependency's NAM014 is shown to the project as an error
- Changed output: tests/golden/actiondef/signature-until.ozen | * | the input writes the output x<firmness: firm, doneness: done> once, since a key written twice stops debug definitions (S16); the definitions are the range start's but press's output text
- Changed output: tests/golden/argcheck/serve-duplicate.ozen | * | a serve block written twice is NAM014 ["dinner", "main"] at the block, not duplicateDefinition (D11, S36)
- Changed output: tests/golden/config/severity-same-list.ozen --options today | * | deny: [unended, unended] repeats an item of a set-like list, NAM014 ["Options", "unended"] (D10, S84)
- Changed output: tests/golden/control/untaken-annotation.ozen --entry main | * | @useWithin twice on one let is NAM014 (D12, S37)
- Changed output: tests/golden/control/untaken-checks.ozen | * | the named argument written twice is reported by the walk while the project loads (D8, S20), so debug definitions, debug entry and render stop at the error; check is unchanged
- Changed output: tests/golden/defs/annotation-forms.ozen | * | @vessel twice and @useWithin twice on one target are NAM014 (D12, S37), and the later stages read the first of a key written twice (D9, P3-1): the first @useWithin, whose argument is no time, sets no use limit in the schedule
- Changed output: tests/golden/defs/annotation-targets.ozen | * | @serveWithin and @frozen on one let are two of the serving group, NAM014 beside the annotationTarget of the wrong target (D12, S38)
- Changed output: tests/golden/defs/fields-forms.ozen | * | axes and props written as a field and as a section are one key written twice, NAM014 (S75)
- Changed output: tests/golden/dish/unknown-field.ozen | * | liquid written bare and as liquid: true is one field written twice, NAM014 ["Soup", "liquid"] (S10, S75)
- Changed output: tests/golden/duplicates/annotations.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the unmet sameVessel is reported at the first vessel annotation of each let
- Changed output: tests/golden/duplicates/axis-values.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/bundle-header.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/calibration.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/calls.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/checks.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/concentration.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/constructs.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/constructs.ozen --kitchen home | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/constructs.ozen --options lunch | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/enum-values.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/estimates-properties.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-action.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): only the first separates and absorbs give effectForm
- Changed output: tests/golden/duplicates/fields-dish.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-ingredient-estimates.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-ingredient-heating.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-ingredient-props.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-ingredient.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-kind-props.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-kind.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-kitchen --kitchen home.ozen tea.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the second places, tools and tableware sections add no resource to the schedule
- Changed output: tests/golden/duplicates/fields-kitchen home.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-package | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-part-props.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-part.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-source.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-trait.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-variant.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/fields-vessel.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/finer.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/imports.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/ingredients.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the second ingredients block is not read and onion binds its first line, so unended is at the second onion and potato, written only in the second block, gives no judgement
- Changed output: tests/golden/duplicates/kitchen-entries.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/let-names.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/options --options opts.ozen --cooks 2 opts.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the first estimates: on is read
- Changed output: tests/golden/duplicates/options --options opts.ozen --cooks 2 tea.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the first estimates: on is read
- Changed output: tests/golden/duplicates/options --options opts.ozen opts.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the first estimates: on is read
- Changed output: tests/golden/duplicates/options --options opts.ozen tea.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the first estimates: on is read
- Changed output: tests/golden/duplicates/options opts.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/options tea.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/parameters.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/part-names.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/read-first-concentration.ozen | * | a concentration key written twice is judged once and a second concentration section is not read (D9, S47, S49): one concentrationMismatch per key, of the first range
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicFirst | * | diners written twice reads the first (D9, S50): the allergic first diner keeps its allergen beside the NAM014
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicSecond | * | diners written twice reads the first (D9, S87): the allergic second diner gives no allergen beside the NAM014
- Changed output: tests/golden/duplicates/read-first-doneness.ozen | * | doneness written twice in initial or in type arguments reads the first (D9, S51): a first raw keeps its undercooked, a first done gives none
- Changed output: tests/golden/duplicates/read-first-kitchen.ozen --kitchen home | * | a kitchen's entry written twice is one resource and a second tools section is not read (D9, S48)
- Changed output: tests/golden/duplicates/read-first-lines.ozen | * | an ingredients line written twice binds its first line, so unended is at the second (D9, S47)
- Changed output: tests/golden/duplicates/read-first-options.ozen --options lunch | * | cooks written twice reads the first (D9, S47): the schedule has one cook
- Changed output: tests/golden/duplicates/records.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/serve-blocks.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/set-lists.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): a name repeated in separates or absorbs gives effectForm once, and a name repeated in @expect gives one expectUnfulfilled (P4-1, S47)
- Changed output: tests/golden/duplicates/type-arguments.ozen | * | NAM014 for a key written twice (D6, D8, P2-1), and the later stages read the first of a key written twice (D9, P3-1): the onion is raw, which sear accepts, and sear's output keeps the first browning
- Changed output: tests/golden/duplicates/type-fields.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/duplicates/variants.ozen | * | NAM014 for a key written twice (D6, D8, P2-1): a golden of the one check, whose input the range start checks without the error
- Changed output: tests/golden/estimates/evaporation-rate-faults | * | a key of evaporationRate written twice is NAM014, an error with the estimates on and off, not unknownEstimatesField (D13, S44)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | * | a key of evaporationRate written twice is NAM014, an error, not unknownEstimatesField (D13, S44)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | * | a key of evaporationRate written twice is NAM014, an error, not unknownEstimatesField (D13, S44)
- Changed output: tests/golden/estimates/properties-twice.ozen | * | a key of riseTime written twice is NAM014, an error, not unknownEstimatesField (D13, S44)
- Changed output: tests/golden/levels/duplicate-fixed plain.ozen | * | the named argument written twice is reported by the walk while the project loads (D8, S20), so debug definitions, debug entry and render stop at it as at minDoneness; check is unchanged
- Changed output: tests/golden/names/arity-duplicate.ozen | * | the named argument written twice is reported by the walk while the project loads (D8, S20), so debug definitions, debug entry and render stop at the error; check is unchanged
- Changed output: tests/golden/record/lines-bad.ozen | * | @lines twice is NAM014 ["broth", "lines"], not recordMark duplicate (D12, S40)
- Changed output: tests/golden/record/mark-problems | * | @supplied twice is NAM014 ["pepper", "supplied"], not recordMark duplicate (D12, S40)
- Changed output: tests/golden/record/marks-off-record.ozen | * | @lines and @supplied twice are NAM014 with the record checks off too, and the result an error (D12, S82)
- Changed output: tests/golden/record/marks-off.ozen | * | @lines and @supplied twice are NAM014 with the record checks off too, and the result an error (D12, S82)
- Changed output: tests/golden/record/supplied-twice.ozen | * | @supplied twice is NAM014 ["salt", "supplied"], not recordMark duplicate (D12, S40)
- Changed output: tests/golden/silent/annotation-two-timings.ozen | * | two serving annotations on one plate, one through property whileHot, are NAM014, not annotationTarget (D12, S38, S81)
- Changed output: tests/golden/silent/kitchen-entry.ozen | * | a kitchen's entry written twice, in one section or across two, is NAM014 ["home", ENTRY] at the entry, not duplicateDefinition (D11, S30)
- Changed output: tests/golden/typeargs/value-arg-count.ozen | * | the named argument written twice is reported by the walk while the project loads (D8, S20), so debug definitions, debug entry and render stop at the error; check is unchanged
- Changed output: tests/golden/duplicates/deep-records.ozen | * | a key written twice in a record nested 127 braces deep is NAM014, since the walk keeps a stack of its own and stops at no depth (P4-1, S90)
- Changed output: tests/golden/duplicates/diner-records.ozen --options lunch | * | an item repeated in the allergies or picks of a diner written as a record is NAM014, as in a Diner construct (P4-1, S84)
- Changed output: tests/golden/duplicates/read-first-levels.ozen | * | NAM014 for a name repeated in one @expect or an @expect repeated on one let, and the levels read the first (D9, P4-1, S47): one expectUnfulfilled per name
- Changed output: tests/golden/duplicates/rule-cases.ozen --kitchen home --options today | * | a rule's case written twice, its target or its level without a target, is NAM014 (P4-1, S89); the scheduler reads the first case, so no wash is inserted
- Changed output: tests/golden/duplicates/options-forms.ozen --options lunch | * | a bare name or a section of an options block beside a field of the same name is one key written twice, NAM014 (P4-1, S75)

---

## 10. Risks

- **R1. A key that is repeated on purpose**: a project that writes a field twice relying on the first or the last value
  (or two `ingredients` blocks, two `tools` sections) gets an error after this plan and cannot relax it. No input of the
  repository does but those of §4.8 (§3); the reference states the rule (S67), and the change is released as a minor
  version with B2 (D2).
- **R2. A keyed place left out of the registry**: a construct whose children have keys but whose node kind is listed as
  unkeyed passes the lint. The lint asks for a reason for each unkeyed kind (S58), the sweep tries the duplicate kinds
  of the review's findings (S68), and P4-1's audit reads the list.
- **R3. Two codes for one duplicate**: the walk and a remaining site (a call's slot, `minDoneness`), or a file and the
  source composed from it, could report the same occurrence twice. S13, S20 and S74 pin one `NAM014` each.
- **R4. A dependency's file shows errors**: after Phase 1 a dependency's `NAM014` is shown at its place (D15), which a
  user cannot fix in their project; plan B2 makes it one line (Q3). No package of the repository writes a key twice.
- **R5. The fixed mark grows by habit**: a later plan could add codes to `core/src/diag_fixed.def` without the reason
  U6 asks for. Each row carries a reason (D7), and `check-tables.py` refuses a row whose code is not live.
- **R6. Plan A changes the tools first**: the line forms of `scripts/rulelib.py` and `scripts/compare-outputs.py` and
  the red-first exceptions' reasons are A's; P0-1 reads them (§3.1), and D17 says how the lint is built if A has not
  landed.
- **R7. The sweep's reach**: `G-DU-SWEEP` takes seconds (§3) but reaches only the inputs whose text matches its
  eleven kinds (387 mutants); a place the kinds do not write is held by the goldens of `G-CORE-DUPLICATES` alone.
  Plan B2's standing sweep widens the kinds.
- **R8. The readers' change reaches outputs without a duplicate**: an accessor that reads the first by a different walk
  could change an output where nothing is written twice. `G-DU-SAME` compares every input; a difference outside the
  goldens of §4.8 is a fault.
- **R9. The layer check's new exclusion hides more than a duplicate**: `blocked` leaves out a `NAM014` in a section and
  nothing else (S86's case: any other non-`EST` diagnostic in a section still differs).
