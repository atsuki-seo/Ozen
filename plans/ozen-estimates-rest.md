# Plan for the rest of the estimates boundary (changed outputs)

- Created: 2026-12-06
- Source: none (no upstream code). The starting point is the review of the repository kept outside it (`ozen-structure-redesign.md`): revision 3 (R3.3–R3.8: I4, I5, N1–N3, K11, K12) and revision 4 (R4.x, the C1 parts of plan B). Its trials are cited as "review r3" (`trials/redesign-r3/`) and "review r4" (`trials/redesign-r4/`).
- Target: this repository (`atsuki-seo/Ozen`), `main`, after plan B (`plans/ozen-layer-boundaries.md`) has ended with the tag `lb-end`.
- **Retaken**: this file was written on 2026-12-06 while plan B was in progress in another session (from `3571d9ac`, its P0-2, to `5c0ec264`, its P1-6); what it marks "(predicted)" was read from B's plan. P0-2 retook the facts at `lb-end` on 2026-12-07 (F23–F28) and amended §1, D277, D290, §5.2 and §6 where B's end state differs.
- Rules: `CLAUDE.md` (work on `main`, committed files in English, `G-REPO-NOREPLY` before every push, the pre-commit hook runs the lint goals, the goals of a plan are retired when it ends). The lint goals of `scripts/lint.txt` (with `G-CORE-LAYERS` and `G-CORE-TABLES`, added by B) and the standing goals of `ci/goals.txt` are prerequisite goals of this plan (§5.1).

## 0. How to read this plan

- This plan follows plan B and continues its numbers. Design decisions start at **D277** and spec items at **S1760** (B ends at D276 and S1759).
- This plan changes outputs. Its completion condition is **the list of changed outputs and their reasons**: §9 holds one line per changed pair (context, path), or per path changed in every context, with the S item that predicts it, written before the change is compared; `G-ER-SAME` compares the program of `er-start` with the program of `HEAD` and wants 0 unlisted differences and 0 listed pairs that did not change (stale).
- Every completion condition is a command whose result decides pass or fail. Checks by people are not tasks; they go to the hand-over list in §8.
- Completion conditions refer to the prerequisite goals of §5.1, to the standing goals this plan changes (§5.1), and to the `G-ER-*` goals defined in §5.2. The code block in §5.2 holds the authoritative commands of the `G-ER-*` goals.
- The questions Q1–Q38 of the review were decided by the user before this plan was written. The ones this plan depends on are facts of §1, not decisions of §2.
- The design decisions D277–D292 were decided on 2026-12-06: the user took every recommendation at once, with no question per decision; D293 was decided on 2026-12-08 (§9, "Plan amended at P4-4").
- An independent audit of the first draft (19 findings, all taken; §5.3, end) rewrote §3, §4.10 and §5.2.
- Each checkable claim in §4 has a spec item ID. The coverage table in §5.3 assigns each S item a test, a goal, or a hand-over in §8 with its reason.
- Words used in this plan are those of plan B (§0 of `plans/ozen-layer-boundaries.md`): **layer**, **edge**, **layer exception**, **context**, **path**, **the comparison**. Contexts and paths are written as `scripts/compare-outputs.py` names them: a context is `tests/golden/DIR/NAME.ozen` followed by its arguments, `samples/…`, or `<global>` for the paths with no input; a path is a name of its tables (`check.emit-ir`, `debug.fields`) or `as-written: LINE`. Also:
  - **C1 line**: a line of `scripts/layer-exceptions.txt` or `scripts/estimates-separate-exceptions.txt` whose plan column is `C1`.
  - **baseline program**: the `ozen` program built by `scripts/build-plain.sh er-start`.
  - **the analysis files**: the files of `core/src` whose name starts with `estimate` (B, S1702).
  - **estimates section**: the `estimates { … }` section of an ingredient, in the bundled package or in a user's file.
  - **variant program**: the program built by `scripts/build-plain.sh --estimates DIR`, with another estimates package embedded (D289).
  - **the path sets** of §4.10: `JSON-IR`, `DEFS`, `DIAG` (defined there).

---

## 1. Purpose and scope

**Purpose**: Finish the boundary between the core and the analysis, which plan B left marked C1, and change the outputs that the boundary requires. The core stops naming the estimates model and stops checking the data of the estimates; the analysis checks its own data with its own diagnostics; the language, not the data, chooses the target of `until:`; and a standing goal proves that changing the ingredient data of the estimates changes no diagnostic of the core and no IR beyond the times. Every output that changes is listed with its reason.

### In scope

- **E1** Remove every C1 line. The lines at `lb-end` (retaken by P0-2; the records are in §9):

| # | File | What | Task |
| --- | --- | --- | --- |
| X1 | `scripts/estimates-separate-exceptions.txt`: `core/src/parse.c` | the test for the name `heating` in `removed_call` | P2-3 |
| X2 | as X1 | `ozni_removed_get(OZNI_RM_HEATING_CALL)` in `removed_call` (the row id names the word) | P2-3 |
| X3 | `scripts/estimates-separate-exceptions.txt`: `core/src/resolve.c` | the built-in names `kitchen`, `heating` | P2-2 |
| X4 | `scripts/estimates-separate-exceptions.txt`: `core/src/removed.def` | the rows `PROPS_HEATING`, `PROPS_HARDNESS`, `HEATING_CALL` (not predicted: B P2-2 moved the arguments into `removed.def`) | P1-3 |
| X5 | `scripts/estimates-separate-exceptions.txt`: `core/src/defcheck.c` | the sort `FIELD_HEATING` (three lines) and the call `ozni_estimate_check_heating(k, c, row->inside);` (not predicted) | P3-2 |
| Y1 | `scripts/layer-exceptions.txt`: rule dir, `core/src/fields.def` → `estimate_fields.def` | the include of the fields of the estimates | P3-2 |
| Y2 | `scripts/layer-exceptions.txt`: rule dir, `core/src/lang_items.def` → `estimate_items.def` | the include of `Hardness` and `nominalCutSize` | P3-3 |
| Y3 | `scripts/layer-exceptions.txt`: rule dir, `core/src/defcheck.c` → `ozni_estimate_check_heating` and → `estimate.h` (the include was not predicted) | the call of the check of the heating section | P3-2 |
| Y4 | predicted for the read of `until.food` in the output layer | no such line exists at `lb-end` (F24): the output reads the index without a finding of the layer check | — |

- **E2** How `until.food` is chosen (I5, F3 of the review): the language chooses it; the data does not (D282).
- **E3** The bare name `heating` (I4): it is no longer a built-in name (D283).
- **E4** The removed `heating()`: its message stays, read from the table of removed syntax, and no file of the core outside the analysis names the word (D284).
- **E5** The checks of the data of the estimates move from the core to the analysis (N2): the core no longer reports `NAM001`, `NAM004`, `NAM023`, `TYP001`, `TYP013`, `TYP015` for the fields of an estimates section; the analysis reports new `EST` diagnostics; `fields.def` no longer includes the fields of the estimates (D285, D286). The annotations written inside a section stay the core's (D285).
- **E6** The diagnostics the core gives because of the data of the estimates (N1): the override and the duplicate of an estimates section become `EST` diagnostics; an `@expect` of a diagnostic of the analysis is never `NAM018` (D287).
- **E7** The checks of the values of the data (N3): times and lengths that are not positive, and a heating model with missing fields, are `EST` warnings, and the food is then treated as having no data (D288, Q31).
- **E8** The language items of the estimates (`Hardness`, `nominalCutSize`) leave the core's table (B D272).
- **E9** The estimates layer check (K11): `G-API-ESTIMATES-LAYER` also compares the core's outputs with variants of the ingredient data (an empty package, scaled numbers, the input's estimates sections blanked) and checks that a broken package is reported, and the list `SCHEDULE` of `scripts/check-estimates-layer.py` is derived from the files of the schedule layer (D289, D290). The prelude of the package (`nominalCutSize`) is not varied.
- **E10** The bundled data is checked by the analysis itself through `debug std-check` (K12; D291).
- **E11** The comparison of plan B accepts a changed-output line for any context, and a line for a path in every context (D281); `scripts/build-plain.sh` can embed another estimates package (D289).
- **E12** At the end, `scripts/check-layers.py` and `scripts/check-estimates-separate.py` accept only the mark `C2`, and the layer check keeps the diagnostics of the analysis inside the analysis files (D292).
- **E13** The documents: `reference/estimates.md`, `reference/language.md`, the generated `reference/diagnostics.md`, the messages of `phrases/`, the argument kinds of `renderers/lib/names.mjs`.
- The decisions of the review, taken as given (the user, "all as recommended"):
  - **Q1**: a diagnostic of the analysis is at most a warning (`deny` can raise it).
  - **Q3**: an `until:` with no time uses the estimate as an assumption of the schedule; with no estimate it is `SCH012`.
  - **Q20, Q24**: `ASM010` stays in `ASM`; the layer of each diagnostic is the append-only table `core/src/diag_layers.def` (B D270), whose `EST` category and `ASM010` row are the analysis.
  - **Q22**: the outputs changed by plan C are released in 0.4.0, at the end of plan 3 of the review.
  - **Q25**: the estimate of `until:` is a table per IR node since plan B; only how `until.food` is chosen is left to this plan.
  - **Q26, Q28–Q30, Q37**: the text written inside checks, the schedule with unknown times, `check -k`, reversed ranges and the silent skip of an unregistered std check belong to plan C2.
  - **Q27**: plan C is split: C1 (this plan, the core and the analysis) and C2 (the consistency of the judgement).
  - **Q31**: an error in the data of the estimates is an `EST` warning, and that food is treated as having no data; the bundled data is kept free of such errors by a gate.
  - **Q32**: the commit-time checks may grow by at most 2 s. This plan adds cases to existing checkers and one rule to the layer check; it adds no lint goal.
  - **Q33, Q34**: the comparison is a plan goal run by hand at each task; contexts with `--max-*` and `--fail-alloc-at` stay in it.
- `CONTRIBUTING.md` and `core/README.md`, where they describe the comparison and the analysis files.

### Out of scope (reasons)

- **The schedule with unknown times, `check -k`, the people count 0, reversed ranges, the limits, the retired codes, the undocumented names, the text inside checks, the silent skip of an unregistered std check** (N4–N7, I12–I14, I16 C2 part, I17, Q37): plan C2. In particular, the set of schedule codes keeps meaning "the codes whose result the estimates may change", and the codes that disappear with `--estimates off` (F29 of the review) stay as they are.
- **A reversed range in the data** (`5..3 min`): plan C2 decides reversed ranges for the whole language (Q30); this plan does not check them.
- **The fields that nothing reads** (`heating.direct` and others, F13 of the review): plan C2.
- **A change of the models or of the bundled values**: `estimates/*.ozen` and its version do not change (D278). If the new checks find an error in the bundled data, the task stops and the user decides (R3).
- **Varying the prelude of the package** (`nominalCutSize`): the variants change the ingredient sections only; a change of `nominalCutSize` changes the IR's cut sizes, which the analysis owns by design (review r3, `a2`).
- **The program's version**: unchanged (Q22, D278).
- **Coverage measurement** (gcov): as in plan B.
- **Checks by people**: handed over in §8.

---

## 2. Design decisions

### D277. Where to work, when to start, commits and pushing [decided]

- **Decision:** Work on `main`; start P0-2 when the user says so, on a clean tree containing `lb-end`; ask before every push and hand start. (2026-12-06, the user: all as recommended) Amended 2026-12-07 by the user when the work started: commits, pushes and tags are done by the agent as the work needs them, with no question; `G-REPO-NOREPLY` still runs before each push.
- **Recommendation**: work on `main`. P0-2 starts when the user says so, on a clean working tree where `git tag -l lb-end` prints `lb-end`, `HEAD` contains `lb-end`, and `scripts/plan-goals.txt` holds its header only; it sets the tag `er-start`. Commits are per task or smaller. The commits that add or remove the goals of this plan have a subject starting with `Plan goals:`. Ask the user before every push and every hand start of a workflow, and run `G-REPO-NOREPLY` before a push.
  - Reason: as in plan B (D260); this plan needs the end state of B's exception files and tools, which exist only at `lb-end`.
- Alternative: one permission for all pushes and hand starts, asked once at P4-2.

### D278. Version numbers [decided]

- **Decision:** The program stays at 0.3.0 and the estimates package at 0.1.0. (2026-12-06, the user: all as recommended)
- **Recommendation**: the program stays at 0.3.0 and the estimates package (`estimates/package.ozen`) stays at 0.1.0. `G-ER-SURFACE` checks both.
  - Reason: Q22 puts the outputs changed by plan C into 0.4.0, at the end of plan 3; the comparison needs the same version strings on both sides, because both appear in every JSON output (F14), so a raise would make nearly every run differ and hide the changes this plan lists; the package's own rule raises its version when a model or a value changes (`estimates/README.md:28`), and this plan changes neither.
- Alternative: raise the estimates package to 0.2.0 in a last commit after the final comparison, because the analysis now reports new diagnostics. Its version then tells a reader which checks ran, but the raise changes every JSON output after the last comparison, so no comparison covers that commit.

### D279. The prefix of the goals and the tags [decided]

- **Decision:** Goals `G-ER-*`, tags `er-start` and `er-end`. (2026-12-06, the user: all as recommended)
- **Recommendation**: goals `G-ER-*` ("estimates rest"), tags `er-start` and `er-end`.
  - Reason: as Q35 for plan B; `ER` differs from every prefix of the standing goals and from `ES` of the estimates split.
- Alternative: `G-C1-*` with `c1-start`: shorter, but the review's name of the plan is not a word of the repository.

### D280. The order of a changed output, and where the list is written [decided]

- **Decision:** Goldens first (red), then the change with the `- Changed output:` lines written from §4.10; a wrong prediction is corrected first in a commit of its own. (2026-12-06, the user: all as recommended)
- **Recommendation**: for each change of behaviour, (1) a commit that changes or adds the goldens with the new expected outputs, red at its parent; (2) the commit of the change, which also adds to §9 the lines `- Changed output: CONTEXT | PATH | S#### reason` that §4.10 predicts: for each row, its contexts times its path set, where the path sets are defined by the writers that print what changes (`git grep` in the output-layer files, recorded at P3-1 before the comparison runs); (3) `G-ER-SAME`. A difference that the lines do not name, or a stale line, is a bug of the change or a wrong prediction: the cause is found and, for a wrong prediction, §4.10 and its S item are corrected first, with the reason (`- Prediction corrected:`), in a commit of its own.
  - Reason: the golden is red before the change and green after it, so no red-first exception is needed (B D276); a list written from the comparison's own output would prove nothing, while a list written from the spec makes the comparison a test of the spec; a stale line shows a predicted change that did not happen.
- Alternative: write the lines after a first run of the comparison, reviewing each difference by hand. Fewer wrong predictions to explain, but the list then records what happened, not what was meant.

### D281. Changed-output lines for any context, and for a path in every context [decided]

- **Decision:** `--changed` accepts any context and `* | PATH | REASON` lines, test-first. (2026-12-06, the user: all as recommended)
- **Recommendation**: `scripts/compare-outputs.py --changed` accepts a line for any context, and a line `* | PATH | REASON` that allows `PATH` to differ in every context (stale when no context differs on that path); the rest of B's rule stays (three parts, a reason, stale fails). The summary counts the runs allowed by a `*` line in `allowed`. The change is test-first.
  - Reason: B limited the lines to the contexts of `--max-*` and `--fail-alloc-at` (B S1686, `scripts/compare-outputs.py:295`) because B changed no output; this plan changes outputs on purpose. Appending seven codes to the registry changes the list of diagnostics that the definitions paths print for every context (F18): about 7,600 runs, which one line per pair would list by hand. A `*` line names the path and the reason once; `G-ER-DEFINITIONS` checks separately that only the registry list changed on those paths.
- Alternative: keep one line per pair and generate the lines of the definitions paths by a script from the path set and the list of contexts. The list stays explicit, but its 7,600 lines say nothing a reader can review.

### D282. How `until.food` is chosen (I5) [decided]

- **Decision:** `until.food` is the first leaf whose value on the axis is below the target. (2026-12-06, the user: all as recommended)
- **Recommendation**: `until.food` is the type of the first leaf of the input, in the order of its leaves, whose value on the axis of `until:` is below the target; the analysis still estimates the time from every leaf that has data, but its result no longer chooses the food.
  - Reason: the language already computes this set to decide whether `until:` can be reached (`apply_until`, F4); the food is then the leaf that `until:` actually changes. A probe on a copy (F4): no golden changes (1246 of 1246 pass), and among the JSON IR of every golden and sample input (2808 runs) one input changes: `composite/effect-raise`, where `simmer([boiled carrot, onion], until: doneness >= par)` names `Onion` instead of `Carrot`, the carrot having been boiled already.
- Alternative 1: the first component of the input, as when no data is found today. Simpler, but `until/list-time-and-until` changes from `Egg` to the chicken that was already simmered for 10 minutes (F4), which `until:` does not change.
- Alternative 2: every leaf below the target, as a list. Most faithful, but `until.food` changes from a string to a list in the IR and the schema, which C1 does not otherwise touch.

### D283. The bare name `heating` (I4) [decided]

- **Decision:** `heating` leaves the built-in names; a bare undefined `heating` is `NAM001`. (2026-12-06, the user: all as recommended)
- **Recommendation**: `heating` leaves the built-in names of `resolve.c`; a bare `heating` used as a value is then an ordinary name: `NAM001 undefined` when nothing defines it, and a user's own value named `heating` (`let heating = …`) resolves as any other. A call of `heating` stays `SYN018` (D284), also when the user defines an action of that name.
  - Reason: a probe (F5): `boil(water, heating)` passes with no diagnostic today and gives `NAM001` after the change; no golden and no JSON IR changes. A name is free for users unless the language reserves it, and `heating` is not reserved (`lex.c`).
- Alternative: report a bare `heating` as `SYN018 removedSyntax`, like `heating()`. A clearer message for an old recipe, but the parser would then refuse a user's own value `heating`.

### D284. The removed `heating()` [decided]

- **Decision:** Keep `SYN018` for a call of `heating`, read from `removed.def`; the separation check skips `removed.def`. (2026-12-06, the user: all as recommended)
- **Recommendation**: keep `SYN018` with the arguments `["heating()", "until:"]` for a call of `heating` (and `x |> heating`); the parser takes the name and the arguments from the row of `core/src/removed.def` (B S1716), and `scripts/check-estimates-separate.py` skips `removed.def` (test-first), so the C1 lines X1 and X2 are removed.
  - Reason: every removed syntax of the reference keeps its message (17 rows, B F11), and a recipe written for 0.2 still gets the replacement; the rows of `removed.def` are the removed-syntax table, which `G-CORE-TABLES` keeps equal to the reference (B S1725), so they can name a removed word without naming the model.
- Alternative: drop the message: `heating(x)` becomes `NAM001` like any undefined callee, the row leaves `removed.def` and the reference. Nothing in the core names `heating`, but the two goldens `removed/heating-builtin` and `removed/heating-forms` change and an old recipe loses its hint.

### D285. Where the checks of the estimates data go, and their codes (N2, E8) [decided]

- **Decision:** `core/src/estimate_check.c` with the seven codes `EST003`–`EST009` of the table; annotations inside a section stay the core's. (2026-12-06, the user: all as recommended)
- **Recommendation**: a new analysis file `core/src/estimate_check.c` checks every estimates section of the bundled package and of the user's files against `estimate_fields.def` (which it includes itself) and reports, with the analysis's own table of names (`estimate_items.def`, included by the analysis only):

| Code | Name | Severity | Arguments | Replaces, for the fields of an estimates section |
| --- | --- | --- | --- | --- |
| `EST003` | `unknownEstimatesField` | warning | section, field | `NAM023` |
| `EST004` | `estimatesFieldType` | warning | field, wanted, got | `TYP001`, `TYP013`, `TYP015` |
| `EST005` | `unknownEstimatesMethod` | warning | name | `NAM001` (a key of the heating section that names no action) |
| `EST006` | `duplicateEstimates` | warning | ingredient | `NAM004` (D287) |
| `EST007` | `estimatesOverride` | info | ingredient, package | `NAM006` (D287) |
| `EST008` | `estimatesValueRange` | warning | field, value | — (new, D288) |
| `EST009` | `incompleteModel` | warning | ingredient, method, field | — (new, D288) |
| `EST010` | `cutSizeValue` | warning | style, value | — (new, D293) |

  They are appended to `diag_codes.def` in this order, each in the task that first emits it. The core keeps the syntax of the section, the rule that `estimates` is a section of an ingredient, and the annotations written inside it (`@source(name)` resolved as a name, `NAM001`; an unknown annotation, `NAM022`; an unknown diagnostic in `@allow` and the like, `NAM017`), because annotations are the language's.
  - Reason: N2 and U4 (each layer checks its own input); one code per kind keeps the messages and the documents as precise as today's core diagnostics; Q31 fixes the severity; names without the four words keep `diag_codes.def` clean for `G-CORE-ESTIMATES-SEPARATE`.
- Alternative: three codes (field, section, value) with the kind as an argument. Fewer rows in the registry and the documents, but `@allow` and `@deny` can no longer pick one kind.

### D286. `debug fields` after the move [decided]

- **Decision:** `debug fields` prints the rows of `fields.def` only. (2026-12-06, the user: all as recommended)
- **Recommendation**: `debug fields` prints the rows of `fields.def` only, so the six rows of the estimates (`ingredient.estimates heating` and `hardness`, the four of `ingredient.heating`) disappear from it; `reference/language.md` loses them and `reference/estimates.md` lists them as the fields of the estimates.
  - Reason: `debug fields` documents the fields the core checks (`G-DOCS-REFERENCE` reads it, B F20); after the move the core does not check these; one table per fact (U3).
- Alternative: `debug fields` prints the core's rows, then the analysis's rows. Its output keeps the six rows but changes their order, and the core's command prints a table of the analysis.

### D287. The override, the duplicate and `@expect` (N1) [decided]

- **Decision:** `EST007` (info) and `EST006` (warning); an `@expect` that matches only diagnostics of the analysis is never `NAM018`. (2026-12-06, the user: all as recommended)
- **Recommendation**: the analysis reports `EST007` (info) where a user's section overrides the package's, and `EST006` (warning) for two sections of the same origin, which then give the ingredient no data (Q31); `resolve.c` keeps choosing the section that wins but reports neither `NAM006` nor `NAM004` for an estimates section. An `@expect` whose selector matches only diagnostics of the analysis (by code or by name, through the predicate of `diag_layers.def`) is never reported as `NAM018`, with the estimates on or off.
  - Reason: F8: `NAM006` appears only when the package has data for the ingredient, and `NAM018` appears when it has none; the core cannot know whether the analysis will report something, which is the analysis's own business (U4). With the estimates off, `NAM018` is already silent for such an `@expect` (`levels.c:324`); the probe (F8) changes no golden and no JSON IR.
- Alternative: the analysis checks the `@expect` of its own codes and reports an `EST` diagnostic when one is unmet with data present. Stricter, but a second mechanism for one annotation.

### D288. What the checks of the values look at (N3) [decided]

- **Decision:** `EST008` for times and `at` not above 0; `EST009` for a partial model, first missing field in the order `heatUp`, `at`, `soften`. (2026-12-06, the user: all as recommended)
- **Recommendation**: `EST008` for a time field (`heatUp`, `soften`, `direct`, each stage field such as `done` or `par`) whose lower end is not above 0 s, and for `at` whose lower end is not above 0 mm; `EST009` for a method section that has one or two of `heatUp`, `at`, `soften` (the fields the model reads, `estimate.c:204-217`) but not all three, naming the first missing in the order `heatUp`, `at`, `soften`. A field counts as written even when it has an `EST004`; a section with `EST005` is not a method and gets no `EST009`; a section with only stage fields gets no `EST009`. A food with such a section has no data in that run (Q31).
  - Reason: F9: `at: 0 mm` is today the same as no data, silently, and `done: 0 min` estimates 0 s; a partial model is never used and never reported (four goldens have one, F21). Positive values and reversed ranges are left alone (C2, Q30).
- Alternative: check only `at` (the division) and `done` (0 s). Fewer rules, but `heatUp: 0 s` and a partial model stay silent.

### D289. The variants of the data in the estimates layer check (K11) [decided]

- **Decision:** `build-plain.sh --estimates DIR` and the variants `empty`, `scaled`, `broken` and `--blank-input` in `G-API-ESTIMATES-LAYER`. (2026-12-06, the user: all as recommended)
- **Recommendation**: `scripts/build-plain.sh` gains `--estimates DIR` (the `.ozen` files of `DIR` are embedded instead of `estimates/` of `REV`); `scripts/check-estimates-layer.py` gains `--variant NAME=OZEN` (compare each input on the program and on a variant program), `--blank-input` (compare each input with a copy whose estimates sections are blanked, lines and columns kept), and `--make-variants DIR`, which writes three packages: `empty` (no ingredient section), `scaled` (every time multiplied by 7 at its lower end and by 9 at its upper end, every `at` set to 2 mm, as review r3's `a1` and `b1`), and `broken` (one `at: 0 mm`). The comparison reads the core's diagnostics and the JSON IR with the times masked (which holds `until.food`), and reads an `ASM010` of the program that becomes `SCH012` in the variant as the expected change of Q3, as the comparison with the estimates off already does (`expected_off`). `G-API-ESTIMATES-LAYER` (CI, `checks`) builds the three variant programs with gcc, runs the comparisons on the goldens and the samples, and wants `debug std-check` of the `broken` program to report one `EST008`.
  - Reason: review r3's experiment found the holes with these variants (F15); the variant programs are built the same way as the comparison's programs; the checks job has gcc (`need gcc`); the `broken` package proves that `debug std-check` reads the package, which a clean package cannot show. The goldens part needs no pyyaml (F11), so the plan goal runs it on this machine.
- Alternative: keep the variants as a plan goal only, run by hand, and leave `G-API-ESTIMATES-LAYER` as it is. Less CI time, but nothing keeps the boundary after the plan.

### D290. The list `SCHEDULE` [decided]

- **Decision:** The schedule codes are derived from the files of the schedule layer and compared with §9. (2026-12-06, the user: all as recommended)
- **Recommendation**: `scripts/check-estimates-layer.py` derives the set from the code: the diagnostics of the categories `SCH` and `MAC` named (`OZNI_D_<CATEGORY>_<name>`, mapped through `diag_codes.def`) in the files whose layer in `scripts/layers.txt` is `schedule`, except `SCH012`, which the check reads by its own rule (Q3, `UNKNOWN`); it prints the set on a line `schedule codes: …` before its summary, fails on an empty set, and `G-API-ESTIMATES-LAYER` wants the printed set to equal the line recorded in §9 at P1-2 (copied into its body). Predicted set (F10): `SCH003`, `SCH005`–`SCH011` and `MAC001`.
  - Amended at P0-2 (F27): at `lb-end` the schedule layer also names `SCH012` (`ozni_sema_unknown_times`, `plan.c`) and `ASM007` (`provisionalValue`, `plan.c`). `SCH012` is the code of no estimate (Q3), which the check matches against `ASM010` and must not drop; `ASM007` is an assumption of the plate, not a result of the times. Taking the categories of the schedule and leaving out the code of Q3 keeps the predicted set.
  - Reason: the set is "what the schedule computes from the estimates", which is exactly what the schedule layer emits (U4); a handwritten list drifts (B F11). `SCH001`, `SCH002`, `SCH012`, `SCH101` are emitted by the check layer and stay outside, as today.
- Alternative: keep the handwritten list and check it against the files of the schedule layer in a case of the self-test. The list stays readable in one place, but two lists are kept.

### D291. Where the bundled data is checked (K12) [decided]

- **Decision:** `debug std-check` runs the analysis's checks on the bundled package. (2026-12-06, the user: all as recommended)
- **Recommendation**: `debug std-check` runs the checks of the analysis on the bundled estimates package (it already loads it, F12), so `G-STD-CHECK` (CI, `checks`) wants 0 diagnostics from them; the plan goal `G-ER-STD-CHECK` runs it on this machine with the plain build, and with the `broken` variant (D289) it wants one `EST008`.
  - Reason: the checks live in the analysis once (U3); a second checker in Python for the commit-time lint would repeat their rules. A change of `estimates/*.ozen` is caught in the push's CI run, before a release.
- Alternative: a Python checker in the lint (commit time, as R3.4.2 of the review first proposed). The error is found before the commit, but its rules are a second copy of `estimate_check.c`.

### D292. What stays after the plan [decided]

- **Decision:** Keep the changed standing goals, rule own, the goldens and the tool options; remove every `G-ER-*` goal. (2026-12-06, the user: all as recommended)
- **Recommendation**: the changed standing goals `G-API-ESTIMATES-LAYER` (variants, blanked inputs, the broken package, the derived schedule codes), `G-STD-CHECK` (the analysis's checks), `G-CORE-ESTIMATES-SEPARATE` and `G-CORE-LAYERS` (only `C2` accepted, no C1 line, and a new rule **own** of `scripts/check-layers.py`: a diagnostic whose layer in `diag_layers.def` is the analysis is emitted only in analysis-layer files, the reverse of B's rule est), the new and changed goldens, `--estimates DIR` and the `--changed` lines for any context with their self-test cases. Every `G-ER-*` goal is removed at the end, `scripts/plan-goals.txt` keeps its header only, and the tag `er-end` is set.
  - Reason: as plan B (D274); the comparison to the tag is only for this plan, the boundary checks are the lasting rule; without rule own, nothing after the plan keeps the core from emitting an `EST` diagnostic again.
- Alternative: keep `G-ER-SAME` as a standing goal comparing with the last release. It would fail at every intended change of C2.

---

### D293. The values of `nominalCutSize` (N-1) [decided]

- **Decision:** the analysis checks each value of `nominalCutSize` with a new code `EST010` and uses no nominal size for a value it reports; the override itself stays allowed (S1830). (2026-12-08, the user: as recommended, after the structure review r5 found N-1)
- **Recommendation**: `EST010 cutSizeValue` (warning) for each entry of the record of `nominalCutSize`, the package's or a project's that replaces it, whose value is not a quantity of `Length` with its lower end above 0 mm (a mass, a negative size, a zero lower end), with the cut style and the value; and for a value of `nominalCutSize` that is not a record, with `nominalCutSize` and the value. A cut with no written size whose style has such a value is estimated as a cut of a style that the record does not list (the default size of `cut`). With the estimates off there is no `EST010`.
  - Reason: S1830 lets a project replace `nominalCutSize`, but nothing checked its values: `3 g`, `-5 mm` or `0 mm` gave only `NAM006` (info) and changed the estimates (`cut(roughChop) |> simmer(until: doneness >= done)` of an onion went from 1920..3300 s to 480..900 s). `EST004` and `EST008` say "so this ingredient has no estimates", which is not what happens to a cut size.
- Alternative: refuse the override with an error of the analysis. Simpler, but it takes back S1830.

## 3. Facts checked (2026-12-06)

The product files (`core/`, `cli/`, `stdlib/`, `estimates/`, `reference/`, `docs/`, `tests/`) at `5c0ec264` are those of `lb-start` (B has changed only scripts and lists so far). The probes of F4, F5 and F8 were built by hand in a scratch folder outside the repository (F16); the audit built `HEAD` with `scripts/build-plain.sh` in a scratch folder; nothing in the repository was changed.

- **F1** Plan B is in progress in another session: `git tag -l 'lb-*'` prints `lb-start` only; at `5c0ec264` its §9 records P0-2 to P1-6. `scripts/build-plain.sh REV DIR` (exactly two arguments) and `scripts/compare-outputs.py` exist; `scripts/check-estimates-separate.py` accepts `B`, `C1`, `C2` (`63dbc413`); `scripts/check-layers.py`, `scripts/layers.txt` and `scripts/layer-exceptions.txt` exist (`5f363c3f`). The split of `sema.c`, the tables and the moves of B's Phases 2–3 are still to come, so every name after them is a prediction.
- **F2** `scripts/estimates-separate-exceptions.txt` held, before B, 19 lines: 16 marked `B` (`defcheck.c` 4, `fields.def` 6, `lang_items.def` 6) and 3 marked `C`: `parse.c` `if (n->kind == OZNI_N_Name && … memcmp(w.p, "heating", 7) == 0) {`, `parse.c` `ozni_str args[2] = {{"heating()", 9}, {"until:", 6}};`, `resolve.c` `static const char *const names[] = {"ceil", …, "kitchen", "heating"};`. B marks the three `C1` (P1-5), removes the `B` lines (P3-10), and updates the line of `resolve.c` when `builtins.def` lists the seven functions (P2-2). B predicts no layer exception of C1 before its P3-10 (B F7); after P3-10 the includes of D272 and D273 and the call of `ozni_estimate_check_heating` are layer exceptions marked C1 (B D272, D273, S1748, S1749).
- **F3** `scripts/compare-outputs.py --changed FILE` accepts only contexts with `--max-` or `--fail-alloc-at` (`scripts/compare-outputs.py:295`); a context is `tests/golden/DIR/NAME.ozen` with its arguments (the output options removed), a sample run, or `<global>`; the paths are the names of `CONTEXT_PATHS`, `PACKAGE_PATHS`, `FILE_PATHS` and `GLOBAL_PATHS` (`:22-67`, for example `check.emit-ir`, `check.mask-golden-json`, `debug.definitions`, `build.sarif`, `render`, `debug.fields`) and `as-written: LINE`; its summary is `compare: C contexts, R runs, D differ, A allowed, S stale` (`:408`).
- **F4** `until.food` today (`core/src/sema.c:5143-5145`, `:5169-5171`): the type of the first component of the input, replaced by the component of index `until_est.first` when the analysis found data (`ozni_estimate_until`, `core/src/estimate.c:219-256`: `first` is the first part with data for the action and the stage). The set of leaves whose axis value is below the target is computed just before (`reached`, `sema.c:5113-5121`). Probe A (the first leaf below the target, no use of `first`): `scripts/run-golden.sh` 1246 passed, 0 failed; `check --format json --emit ir,steps` and `check --format json --emit ir --estimates off` on every tracked `.ozen` of `tests/golden` and `samples` (2808 runs): 2 runs differ, both `tests/golden/composite/effect-raise.ozen` (`"food":"Carrot"` → `"food":"Onion"`). Probe B (the first component): 1 golden fails, `until/list-time-and-until` (`Egg` → `Chicken`). The text IR (`debug ir`) does not print `food`. Of the comparison's paths, `check.emit-ir`, `check.emit-all`, `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json` and `check.json.estimates-off` print it for `composite/effect-raise`; `render` stops on `NAM009` there (audit).
- **F5** `heating` is a built-in name (`core/src/resolve.c:943`, `is_builtin`); `boil(water, heating)` and `let other = heating` give no diagnostic. With `heating` removed from the names (probe C, on top of probe A): two `NAM001 undefined`; goldens 1246 passed; the JSON IR of the 2808 runs equal to probe A. `heating` is not a reserved word (`core/src/lex.c:7-12`).
- **F6** `removed_call` (`core/src/parse.c:698-705`) reports `SYN018 removedSyntax ["heating()", "until:"]` for any call whose callee is the name `heating`, also when the user defines an action of that name; `x |> heating` is a call (`removed/heating-forms.out`, three `SYN018`). The goldens `removed/heating-builtin` and `removed/heating-forms` pin it.
- **F7** The core checks the fields of estimates sections: the field rows `fields.def:15-20`, the sort `FIELD_HEATING` and the function `heating` (`defcheck.c:487`, `:727-753`, `:780`, `:797`), the language items `Hardness` and `nominalCutSize` (`lang_items.def`). Review r3's variant `d-proj` (the input's estimates sections blanked) changed the diagnostics of 10 goldens of kind K5 and 2 of `NAM004` (F15). Their exit status (audit): 1 → 0 when every error lies inside estimates sections: `estimates/section-dims`, `estimates/section-hardness-value`, `estimates/section-heating-keys` (both argument lines), `estimates/section-unknown-field`, `silent/heating-keys`, `estimates/extend-twice`, `estimates/inline-and-extend`; 1 stays 1 because errors outside remain: `defs/fields-forms`, `defs/fields-sort`, `defs/fields-unknown`, `silent/props-dim`, `silent/props-enum`. The three `NAM023` of `estimates/extend-other-field` are for `props`, `axes` and `structural` of an `extend ingredient` (`:3`, `:6`, `:7`), outside the estimates section, and stay.
- **F8** `add_section` (`core/src/resolve.c:1620-1645`) reports `NAM004` for two sections of the same origin and `NAM006 localOverride` when a user's section overrides the package's; `resolve.c:665` reports `NAM006` for other overrides. Review r3's variant `a1` (an empty package) removed the `NAM006` of `estimates/extend-override`, `extend-other-field`, `extend-replace-whole`, and made `estimates/expect-off` report `NAM018` (F15). `levels.c:324` reports `NAM018` unless the estimates are off and the selector names a code of the analysis. Probe D (on top of C, the condition `est.on ||` dropped): goldens 1246 passed; the 2808 JSON IR runs equal to probe C. `reference/language.md:721-722` and `reference/estimates.md:105-106` describe the override and the duplicate as `localOverride` and `duplicateDefinition`.
- **F9** The heating model reads `heatUp`, `at` and `soften` (`core/src/estimate.c:204-217`) and divides by `at`; a division that fails is the same as no data (review r3 F31: `at: 0 mm` gives `SCH012` only). `done: 0 min` estimates 0 s (review r3 n03). Nothing checks a partial model.
- **F10** `scripts/check-estimates-layer.py:24` lists `SCHEDULE = {SCH003, SCH005, SCH006, SCH007, SCH008, SCH009, SCH010, SCH011}`; it drops these codes from the expected output with the estimates off when a step lost its time. The registry has `SCH001`–`SCH012` and `SCH101`; `SCH004` is retired (`core/tests/diag-retired.txt`). Today the check part emits `SCH001`, `SCH002`, `SCH012`, `SCH101`; `schedule_text` emits `SCH003`, `SCH006`, `SCH007`; the schedule part emits `MAC001` (B F16). After B, `SCH003`, `SCH006`, `SCH007` are emitted by the schedule stage (B S1738) (predicted).
- **F11** `G-API-ESTIMATES-LAYER` (`scripts/goals.sh:537-546`, CI job `checks`) starts with `need_py yaml`, so on this machine (no pyyaml) the whole goal fails; `scripts/check-format-same.py:68` imports `yaml` only for the samples, so the checker itself runs on the goldens here.
- **F12** `debug std-check` (`cli/src/main.c:1712`) loads the std and the estimates package with no user file; `G-STD-CHECK` (`scripts/goals.sh:517`, CI `checks`) wants `result ok errors=0 warnings=0 infos=0`.
- **F13** A new diagnostic touches: `core/src/diag_codes.def` (append-only, `G-CORE-DIAG-APPEND`), `core/tests/diag-names.txt`, `phrases/en.ftl` and `phrases/ja.ftl` (`diag-<kebab name>`), `renderers/lib/names.mjs` (`ARG_KINDS`, keyed by name), `reference/diagnostics.md` (generated by `tools/refgen/refgen.py`; `G-DOCS-REFERENCE` wants one entry per registry row, `scripts/goals.sh:502`), and `core/src/diag_layers.def` only for a new category (B D270). `G-CORE-DIAG-REGISTRY` already checks that no `EST` code is above warning.
- **F14** `VERSION` is `0.3.0`; `estimates/package.ozen:3` is `version: "0.1.0"`, raised by hand when a model or a value changes (`estimates/README.md:28`). Both appear in every JSON output (B F3).
- **F15** Review r3's layer experiment (`trials/redesign-r3/lang/layer/`, `L01`–`L05`) built nine variants and found, beside the schedule changes: K1 (`until.food`) 5 runs (`samples/T2` three runs, `until/list-time`, `until/list-time-and-until`), K4 4 inputs (F8), K5 10 inputs and 2 `NAM004` (F7).
- **F16** The probes were built with gcc and the release flags from `git archive HEAD core cli VERSION`, with the generated files of `build/core-gcc-release`; about 4 s on 16 cores.
- **F17** Files that name `heating` outside `core/` (besides the goldens): `docs/concept.md`, `docs/record-requirements.md`, `estimates/README.md`, `estimates/ingredients.ozen`, `reference/estimates.md`, `reference/language.md`, `tests/cli/es-sample-t2.sh`, `tests/cli/lr-debug-fields.sh`. `reference/language.md` has no list of the built-in names.
- **F18** The definitions paths print the whole registry: the JSON of `--emit definitions` holds `definitions.definitions` and `definitions.diagnostics`, the latter one row per registry code (`tests/golden/estimates/definitions-section.out` has 140 `"code":` rows; `tests/golden/api/local-not-listed.out:287`). Appending seven codes changes, in every context, `check.emit-definitions`, `check.emit-all`, `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json`, and `debug.definitions` where the context has no error: 7,644 runs at `HEAD` (audit, `compare-outputs.py --list`), and the goldens `estimates/definitions-section` and `api/local-not-listed`.
- **F19** For the goldens whose exit status goes from 1 to 0 (F7), `debug.definitions` prints the definitions instead of the diagnostics, `debug.entry` and `render` report "no entry" instead of the diagnostics; `build` and `build.sarif` exit 2 ("no entry") before and after for an input with no recipe, and write another `diagnostics.json` for an input with recipes (`extend-override`, `extend-replace-whole`) (audit).
- **F20** Annotations inside an estimates section are checked by the core: `@source(nope)` gives `NAM001`, `@bogus` gives `NAM022`, `@allow(x)` gives `NAM017`, at positions inside the section (audit, a scratch input).
- **F21** Partial heating models in today's goldens (audit): `estimates/definitions-section.ozen:10` (`simmer` with `heatUp` only), `defs/fields-forms.ozen:22` (`soften` only) and `:26` (`heatUp` only, under an unknown method), `silent/props-dim.ozen:11` (`heatUp` and `at`).
- **F22** `scripts/goals.sh:39` fixes `OZ=build/core-gcc-release/ozen`, a cmake build, and this machine has no cmake, so the standing goals that run the program read an old build here; `scripts/check-red-first.sh` builds with `scripts/build-core.sh` (cmake) and exits 3 here. On this machine the goldens of a task are therefore checked only with the plain build (`G-ER-GOLDEN-LOCAL`), and the standing goals that need the program run in CI (P4-2). `scripts/run-cli-tests.sh` takes exactly `OZEN DIR`; a single CLI test runs as `bash tests/cli/NAME.sh OZEN` and exits 0 when it passes.

Retaken at `lb-end` (P0-2, 2026-12-07, `HEAD` `ea884d39`, one commit after `lb-end`, which records B's end):

- **F23** The tools are as F1 and F3 say: `scripts/build-plain.sh REV DIR` (exactly two arguments); `--changed` of `scripts/compare-outputs.py` still accepts only the contexts with `--max-` or `--fail-alloc-at` (`:295`). `sema.c` was not split into several files: it stays one file of the check layer; the estimates stage is `estimate_stage.c` (with `estimate.c`, `estimate.h`, `estimate_fields.def`, `estimate_items.def`, layer analysis), the request table `estimate_req.h` is of the check layer, the schedule is `sched.c` and `plan.c`, the outputs are `defs.c`, `ir_out.c`, `record_out.c`, `plan_out.c`, `render.c`. Line numbers of F4–F12 below refer to the files before B; the ones that matter are retaken here.
- **F24** `until.food`: `apply_until` (`sema.c:4642`) sets `s->until_food` to the type of the first component (`:4710-4712`) after computing `reached` (`:4668-4676`); the output replaces it in `until_food` (`ir_out.c:98-107`) by `r->types[r->first]` of the request of `until:` with data. The layer check has no finding for this read (the request table is of the check layer), so there is no C1 line Y4. Until index: `types\[r->first\]` (a pattern of `git grep`).
- **F25** The C1 lines at `lb-end` are the 14 lines of the table of E1: 4 in `scripts/layer-exceptions.txt` and 10 in `scripts/estimates-separate-exceptions.txt`.
- **F26** `removed_call` (`parse.c:699-707`) already reads the word and the replacement of `SYN018` from the row `HEATING_CALL` of `removed.def` (B P2-2), but tests the callee with `memcmp(w.p, "heating", 7)` and names the row by its id. `resolve.c:947` lists `"kitchen", "heating"`. `defcheck.c` includes `estimate.h` (`:5`), has the sort `FIELD_HEATING` (`:478`, `:752`, `:769`) and calls `ozni_estimate_check_heating` (`:770`, defined in `estimate_stage.c:113`). `levels.c:323` is the condition of `NAM018`; `add_section` is `resolve.c:1629`, with `NAM004` at `:1637` and `NAM006` at `:1642`; other overrides give `NAM006` at `:665`.
- **F27** The files of the schedule layer (`sched.c`, `sched.h`, `plan.c`, `plan.h`) name `SCH003`, `SCH005`–`SCH012`, `MAC001` and `ASM007`; `SCH012` is also named in `sema.c:5414`. D290 is amended for `SCH012` and `ASM007`.
- **F28** `scripts/goals.sh`: `G-CORE-LAYERS` `:373`, `G-CORE-ESTIMATES-SEPARATE` `:378`, `G-STD-CHECK` `:494`, `G-API-ESTIMATES-LAYER` `:515`. `debug std-check` is `cli/src/main.c:1766`. The last rows of `diag_codes.def` are `EST001`, `EST002` (`:140-141`), so `EST003` is the next code.

---

## 4. Behaviour spec

Each checkable claim has one item ID. "The core" is every file of `core/src` outside the analysis files; "reports nothing" means no diagnostic line.

### 4.1 The C1 lines and the marks (E1, E12; D292)

- **S1760** P0-2 records each C1 line of the two exception files at `lb-end` in §9, one line `- C1 line: FILE | RULE or TEXT | TASK`, each with one task of §6; a predicted line of §1 that does not exist and a line that exists but was not predicted are recorded too, and the plan is amended (tasks added or removed) before P0-3.
- **S1761** Each C1 line is removed in the commit of its task, and after that commit its checker reports the line's finding neither as found nor as a stale exception.
- **S1762** At the end, no line of `scripts/layer-exceptions.txt` or `scripts/estimates-separate-exceptions.txt` is marked `C1`.
- **S1763** After P3-8, `scripts/check-layers.py` and `scripts/check-estimates-separate.py` accept only `C2` in the plan column; `C1` and `B` are malformed.
- **S1821** Rule own of `scripts/check-layers.py` finds a diagnostic whose layer in `diag_layers.def` is the analysis, named in a file outside the analysis layer, and nothing for one named in an analysis file.

### 4.2 The comparison (E11; D280, D281)

- **S1764** `scripts/compare-outputs.py --changed` accepts a line `CONTEXT | PATH | REASON` for any context; a line of another form, a line without a reason, and a listed pair that does not differ still fail.
- **S1822** A line `* | PATH | REASON` allows `PATH` to differ in every context; it is stale when no context differs on `PATH`; its runs count as allowed.
- **S1765** `G-ER-SAME` compares the baseline program with the program of `HEAD`, reading the lines `- Changed output:` of this plan as committed at `HEAD`; it wants at least one context and one run, 0 differ and 0 stale.
- **S1766** Each line's context is a context of a row of §4.10 (its input named in the first column, `*`, or `<global>` for `debug fields`), and its reason starts with an S item named in that row.
- **S1767** Each commit that adds `- Changed output:` lines also changes a file under `core/src` or `cli/src`.
- **S1768** Each golden whose expected output changes, and each new golden that differs, is committed before the change that makes it pass, red at its parent (`G-REPO-RED-FIRST`, `G-REPO-SEPARATION`); the lines added to `scripts/red-first-exceptions.txt` in `er-start..HEAD` are for the goldens marked "pins today" in §4.10 only.
- **S1769** The goldens changed or added in `er-start..HEAD` are those of §4.10, and the CLI tests changed are `tests/cli/lr-debug-fields.sh` only.
- **S1770** `scripts/build-plain.sh --estimates DIR REV OUT` embeds the `.ozen` files of `DIR` instead of `estimates/` of `REV`; everything else comes from `REV`.

### 4.3 The target of `until:` (E2; D282)

- **S1771** `until.food` is the type of the first leaf, in the order of the leaves of the input, whose value on the axis of `until:` is below the target.
- **S1772** A leaf that comes first but has reached the target already is not chosen (`until/food-first-below`).
- **S1773** It does not depend on the data: with an earlier leaf without data and a later leaf with data, the earlier leaf is chosen, with the estimates on and off (`until/food-data-later`).
- **S1774** The estimated time of `until:` still comes from every leaf with data: the goldens under `until/` and `estimates/until-*` keep their outputs.
- **S1775** `composite/effect-raise` prints `"food":"Onion"` instead of `"food":"Carrot"` on the paths of the set `JSON-IR` (F4).
- **S1776** Outside the analysis files, no file reads the index of the leaf whose data the analysis used (`until_est.first`, or the name P0-2 records for it after B), while at `er-start` at least one file outside the analysis reads it.

### 4.4 The names `heating` (E3, E4; D283, D284)

- **S1777** A bare `heating` used as a value that nothing defines is `NAM001 undefined` (`removed/heating-bare`, recipe `bare`).
- **S1778** A user's own value named `heating` (`let heating = …`, then used) resolves as any other name, with no diagnostic (`removed/heating-bare`, recipe `ownValue`).
- **S1823** A call of `heating` stays `SYN018` also when the user defines an action named `heating` (`removed/heating-own-action`, pins today: a `SYN018` stops the check of its file, so it has a golden of its own).
- **S1779** A call of `heating` and `x |> heating` stay `SYN018 removedSyntax ["heating()", "until:"]`: `removed/heating-builtin` and `removed/heating-forms` keep their outputs.
- **S1780** The parser takes the name and the arguments of that message from the row of `core/src/removed.def`; no file of the core except `removed.def` names `heating`, `hardness`, `Hardness` or `nominalCutSize` (`G-CORE-ESTIMATES-SEPARATE` with no C1 line).
- **S1781** `scripts/check-estimates-separate.py` does not read `core/src/removed.def`.
- **S1782** `reference/language.md` and `reference/estimates.md` describe the override and the duplicate of an estimates section as `estimatesOverride` (`EST007`) and `duplicateEstimates` (`EST006`), and no longer as `localOverride` and `duplicateDefinition`.

### 4.5 The checks of the data in the analysis (E5, E8; D285, D286)

- **S1783** The core reports nothing for the fields of an estimates section: no `NAM001`, `NAM004`, `NAM023`, `TYP001`, `TYP013`, `TYP015` at a position inside it, except the diagnostics of annotations (S1824) and `SYN` diagnostics.
- **S1824** The annotations written inside an estimates section are still checked by the core: `NAM001` for an unknown `@source` name, `NAM022` for an unknown annotation, `NAM017` for an unknown diagnostic (`estimates/section-annotations`, pins today).
- **S1784** A field that `estimate_fields.def` does not list is `EST003 unknownEstimatesField` (warning) with the section and the field.
- **S1785** A value of the wrong kind, dimension or enum value is `EST004 estimatesFieldType` (warning) with the field, the wanted and the given.
- **S1786** A key of the heating section that names no action is `EST005 unknownEstimatesMethod` (warning) with the name.
- **S1787** An ingredient whose section has an `EST003`–`EST006`, `EST008` or `EST009` has no data in that run: its `until:` gets `SCH012`, not `ASM010` (`estimates/bad-data-no-estimate`, one recipe per code).
- **S1788** With `--estimates off` or `Options.estimates: off`, no `EST003`–`EST010` is reported, and an estimates section with errors gives no diagnostic at all (`estimates/off-bad-data`, two argument lines).
- **S1789** `fields.def` does not include `estimate_fields.def`; at least one analysis file includes it, and no other file does.
- **S1790** `debug fields` prints the rows of `fields.def` only: no line starts with `ingredient.estimates ` or `ingredient.heating `, the line `ingredient estimates Section` stays, and the count of lines is six less than at `er-start`.
- **S1791** `reference/language.md` names none of `heatUp`, `soften` and `ingredient.heating`; `reference/estimates.md` names each of the six fields; `tests/cli/lr-debug-fields.sh` passes with the plain build.
- **S1792** `lang_items.def` does not include `estimate_items.def`; at least one analysis file includes it, and no other file does; `G-CORE-LANG-ITEMS` passes.
- **S1830** A definition of the user named `Hardness` or `nominalCutSize` is not `NAM024 reservedName`: the core reserves the names of `lang_items.def` only, so it is a definition of the project that replaces the package's (`NAM006 localOverride`, an info), as for any other name of a package.
- **S1793** On the definitions paths, `definitions.definitions` of every golden context is the same for the baseline program and `HEAD`, except for the goldens of §4.10.
- **S1825** On the definitions paths, `definitions.diagnostics` gains the rows of `EST003`–`EST010` in this order after `EST002`, and loses none (the `*` lines of §4.10).
- **S1794** `EST003`–`EST010` are emitted only in analysis files.
- **S1826** The rows of `EST003`–`EST010` in `diag_codes.def` are, in order, those of the table of D285 (code, name, severity).

### 4.6 The override, the duplicate and `@expect` (E6; D287)

- **S1795** A user's section that overrides the package's is `EST007 estimatesOverride` (info) with the ingredient and the package; no `NAM006` is reported for it.
- **S1796** Two sections of the same origin are `EST006 duplicateEstimates` (warning) with the ingredient; no `NAM004` is reported for them.
- **S1797** `NAM006` and `NAM004` for definitions other than estimates sections keep their outputs (the goldens that report them outside estimates sections are unchanged).
- **S1798** An `@expect` whose selector matches only diagnostics of the analysis is not `NAM018` with the estimates on and no data, whether it names a category (`EST`) or a name (`estimatedDuration`) (`estimates/expect-no-data`); with the estimates off it keeps today's output (`estimates/expect-off`). A selector that also matches a diagnostic of another layer, such as the category `ASM`, is still `NAM018` when unmet (`estimates/expect-mixed`).
- **S1799** An `@expect` that names a diagnostic of the core and is unmet is still `NAM018` (the existing goldens of `NAM018` are unchanged).

### 4.7 The values of the data (E7; D288)

- **S1800** A time field (`heatUp`, `soften`, `direct`, or a stage field) whose lower end is not above 0 s is `EST008 estimatesValueRange` (warning) with the field and the value.
- **S1801** An `at` whose lower end is not above 0 mm is `EST008`.
- **S1802** A method section with one or two of `heatUp`, `at`, `soften`, but not all three, is `EST009 incompleteModel` (warning) with the ingredient, the method and the first missing field in the order `heatUp`, `at`, `soften`.
- **S1827** A field with an `EST004` counts as written for `EST009`; a section with `EST005` gets no `EST009`.
- **S1803** A method section with stage fields only, or with all three, gets no `EST009`; positive values (1 s, 1 mm) get no `EST008`.
- **S1804** With `at: 0 mm`, the `until:` of that food gets `EST008` and `SCH012`, not `ASM010` (`estimates/value-zero-at`).
- **S1805** With `done: 0 min`, the `until:` of that food gets `EST008` and no estimate of 0 s (`estimates/value-zero-done`).
- **S1806** `debug std-check` reports 0 diagnostics: the bundled package has no `EST003`–`EST010`.
- **S1828** `debug std-check` of the program built with the `broken` package reports exactly one `EST008` and `warnings=1`.
- **S1831** Each entry of `nominalCutSize`, the package's or a project's that replaces it, whose value is not a `Length` with its lower end above 0 mm (`3 g`, `-5 mm`, `0..2 mm`) is `EST010 cutSizeValue` (warning) with the cut style and the value; a value of `nominalCutSize` that is not a record (`30 mm`) is `EST010` with `nominalCutSize` and the value; a positive length (`1 mm`) is not; with the estimates off there is no `EST010` (`estimates/cut-size-values`, `estimates/cut-size-not-record`).
- **S1832** A cut with no written size whose style has a value with `EST010` gets the estimate of a style that `nominalCutSize` does not list (the default size of `cut`), and a value of `nominalCutSize` that is not a record gives no nominal size to any style (`estimates/cut-size-values`, `estimates/cut-size-not-record`).

### 4.8 The estimates layer check (E9, E10; D289–D291)

- **S1807** `check-estimates-layer.py --variant NAME=OZEN` runs each input on the program and on the variant program, both with the estimates on, and finds a difference of the core's diagnostics (all but `EST`, `ASM010`, the set of S1812, and the `SCH012` that replaces an `ASM010` at the same span) or of the JSON IR with the times masked (`until.food` included).
- **S1808** `--make-variants DIR` writes `DIR/empty` (the package with no ingredient section), `DIR/scaled` (each time multiplied by 7 at its lower end and by 9 at its upper end, each `at` set to 2 mm) and `DIR/broken` (the package with one `at: 0 mm`); the prelude is copied unchanged.
- **S1809** `--blank-input` runs each input and a copy of it whose estimates sections are replaced by blanks, with lines and columns kept, and finds a difference as in S1807.
- **S1820** `--blank-input` skips an input that has a `SYN` diagnostic or a diagnostic of an annotation (S1824) inside an estimates section, and its summary counts the skipped inputs.
- **S1810** Its last line for each comparison is `layer: N inputs, D differ` (with the skipped count for `--blank-input`); 0 inputs fails.
- **S1811** At `er-start`, the variant `empty` and `--blank-input` each find at least one difference on the goldens (the holes K1, K4, K5 exist); P1-2 records the counts.
- **S1812** The set of the schedule codes is derived from the diagnostics of the categories `SCH` and `MAC`, except `SCH012`, named in the files whose layer in `scripts/layers.txt` is `schedule`; the checker prints `schedule codes: …` before its last line and fails on an empty set; `SCHEDULE` is no longer written in the script.
- **S1813** `G-API-ESTIMATES-LAYER` runs the plain comparison, the variants `empty` and `scaled`, and `--blank-input`, on the goldens and the samples, each with 0 differ; it wants the `broken` result of S1828 and the printed set equal to the `- Schedule codes:` line of §9 copied into its body.

### 4.9 Documents (E13)

- **S1814** `reference/estimates.md` names `EST003`–`EST010` and says what each checks.
- **S1815** `reference/language.md` says that the food of `until:` is the first leaf of the input that is below the target.
- **S1816** `phrases/en.ftl` and `phrases/ja.ftl` have a message for each of `EST003`–`EST010`, the Japanese one with Japanese characters and different from the English one; `renderers/lib/names.mjs` lists the argument kinds of each of the seven names; `core/tests/diag-names.txt` lists them; `reference/diagnostics.md` has an entry for each (`G-DOCS-REFERENCE`, `G-STD-PHRASES`, `G-REND-TESTS`).

### 4.10 The changed outputs

The path sets (names of `scripts/compare-outputs.py`, F3):

- **`JSON-IR`**: `check.emit-ir`, `check.emit-all`, `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json`, `check.json.estimates-off`, the `as-written` lines of the context whose output holds the JSON IR, and `render` for a context that renders (the renderer reads the JSON IR).
- **`DEFS`**: `check.emit-definitions`, `check.emit-all`, `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json`, `debug.definitions`, and `render` (its output holds the definitions given to the renderer).
- **`DIAG`**: the paths of `CONTEXT_PATHS` that print the diagnostics or the exit status of the context, and its `as-written` lines; for an input with no recipe, not `build`, `build.sarif` and `render` (they stop on "no entry" before and after, F19); `debug.entry` only when the core's check of the definitions gives an error before or after (it prints those errors instead of the entry or "no entry", and no other diagnostic); for an input with several recipes and no entry, not `build` and `build.sarif` (they stop on "no entry" too). P3-1 records the set by writer (D280).

The rows (`G-ER-GOLDEN-ONLY` reads the goldens of the first column; "differs" says that the baseline program gives another output, so that the row needs `- Changed output:` lines; "pins today" marks a new golden that is green at its parent):

| Golden or context | Change | S items | Paths that change |
| --- | --- | --- | --- |
| `*` (every context) | the registry list of the definitions gains `EST003`–`EST010` | S1825 | `DEFS` (`*` lines) |
| `estimates/definitions-section`, `api/local-not-listed` | the registry list in their expected output; `definitions-section` also gets `EST009` (`simmer` with `heatUp` only, F21) | S1825, S1802 | `DEFS`; for `definitions-section` also `DIAG` |
| `composite/effect-raise` | `until.food` `Carrot` → `Onion` (no golden output changes) | S1775 | `JSON-IR` |
| `until/food-first-below` | new; differs | S1772 | `JSON-IR` |
| `until/food-data-later` | new; differs | S1773 | `JSON-IR` |
| `removed/heating-bare` | new; differs (today no diagnostic for `bare`) | S1777, S1778 | `DIAG` |
| `removed/heating-own-action` | new; pins today (`SYN018` for a call of the user's action `heating`) | S1823 | none |
| `estimates/section-dims`, `estimates/section-hardness-value`, `estimates/section-heating-keys`, `estimates/section-unknown-field`, `silent/heating-keys` | core diagnostics inside estimates sections → `EST003`–`EST005`; exit 1 → 0 | S1783–S1786 | `DIAG` |
| `defs/fields-forms`, `defs/fields-sort`, `defs/fields-unknown`, `silent/props-dim`, `silent/props-enum` | the same for their estimates sections; exit stays 1; `fields-forms` and `props-dim` also get `EST009` (F21) | S1783–S1786, S1802 | `DIAG` |
| `estimates/extend-override`, `estimates/extend-other-field`, `estimates/extend-replace-whole` | `NAM006` → `EST007` (the `NAM023` of `extend-other-field` stay, F7) | S1795 | `DIAG` |
| `estimates/extend-twice`, `estimates/inline-and-extend` | `NAM004` (error) → `EST006` (warning); exit 1 → 0 | S1796 | `DIAG` |
| `estimates/expect-no-data` | new; differs (today `NAM018`) | S1798 | `DIAG` |
| `estimates/expect-mixed` | new; with the estimates on the same as at `er-start` (`NAM018` for an unmet `@expect(ASM)`) and red at its parent; with them off differs (today no `NAM018`) | S1798 | `DIAG` |
| `estimates/section-forms` | new; pins today (`EST004` for a value where a section is wanted and a section where a value is wanted; a project's section with `EST008` that replaces the package's leaves no data); differs from `er-start` (today the core's errors) | S1785, S1787 | `DIAG`, `JSON-IR` |
| `estimates/cut-size-values`, `estimates/cut-size-not-record` | new; differ (at `er-start` `NAM024` for the project's `nominalCutSize`; before D293 no `EST010` and the values used) | S1830, S1831, S1832 | `DIAG`, `JSON-IR` |
| `estimates/expect-off` | the runs of the record, which have no estimate (`SCH012`), lose the `NAM018` of `@expect(estimatedDuration)` (no golden output changes) | S1798 | `check.record`, `check.record.json`, `debug.record` |
| `estimates/value-zero-at`, `estimates/value-zero-done`, `estimates/model-incomplete` | new; differ (today no `EST`, and a 0 s estimate for `done: 0 min`) | S1800, S1801, S1802, S1803, S1804, S1805, S1827 | `DIAG`, `JSON-IR` |
| `estimates/bad-data-no-estimate` | new; differs (today the core's errors) | S1787 | `DIAG`, `JSON-IR` |
| `estimates/off-bad-data` | new; differs (today the core's errors with the estimates off) | S1788 | `DIAG` |
| `estimates/section-annotations` | new; pins today (the core's annotation diagnostics stay) | S1824 | none |
| `debug fields` (`<global>`) | six rows fewer | S1790 | `debug.fields` |
| `decl/enum`, `decl/menu`, `decl/recipe` | the `enum Hardness` of `decl/enum.ozen`: `NAM024` (error) → `NAM006` (info), exit stays 1; `menu` and `recipe` see it through `build`, which reads the whole folder (no golden output changes) | S1830 | `DIAG` but the `DEFS` paths of the `*` lines; for `menu` and `recipe`, `build` and `build.sarif` |

### 4.11 Boundaries of the plan

- **S1817** Nothing under `stdlib/`, `schemas/`, `bindings/`, `samples/`, `core/include/`, and not `VERSION`, `estimates/package.ozen`, `estimates/prelude.ozen`, `estimates/ingredients.ozen`, changes in `er-start..HEAD`; each of these paths names tracked files at `er-start`.
- **S1818** Each commit that changes a checker of the six pairs follows a commit that changed its self-test since the checker's previous change, and the self-test fails at the commit's parent with `<n> cases, <k> failed`, `k ≥ 1`. The pairs: `scripts/test-compare-outputs.sh` for `scripts/compare-outputs.py` and `scripts/build-plain.sh`; `scripts/test-check-estimates-layer.sh`, `scripts/test-check-estimates-separate.sh`, `scripts/test-check-layers.sh`, `scripts/test-check-lang-items.sh` for the checker of the same name (`check-lang-items.py` may stay unchanged).
- **S1819** The commits `Plan goals:` change in `scripts/goals.sh` only the `goal_G_ER_*` functions, and besides it only `scripts/plan-goals.txt`, `.rulesync/`, the generated agent files and `plans/`.
- **S1829** After each task, the goldens and `tests/cli/lr-debug-fields.sh` pass with the plain build of `HEAD`, and each golden changed or added (not "pins today") fails with the plain build of the parent of its commit.

---

## 5. Machine-checked goals

### 5.1 Prerequisite and standing goals

Every goal of `scripts/lint.txt` and `ci/goals.txt` is a prerequisite, including `G-CORE-LAYERS` and `G-CORE-TABLES` that plan B adds: it passes at `er-start` (in the lint on this machine; the goals that run the program or need pyyaml or cmake in the CI run of P4-2, F11, F22) and after each task. This plan changes these standing goals:

| Goal | Gate | Checks after this plan |
| --- | --- | --- |
| `G-API-ESTIMATES-LAYER` | CI `checks` | S1807–S1813, S1820, S1828 (variants, blanked inputs, the broken package, derived schedule codes), with `need gcc` |
| `G-STD-CHECK` | CI `checks` | S1806 (the analysis's checks of the bundled data) |
| `G-CORE-ESTIMATES-SEPARATE` | lint | S1762, S1763, S1780, S1781 |
| `G-CORE-LAYERS` | lint | S1762, S1763, S1789, S1792, S1794, S1821 (rule own) |
| `G-CORE-GOLDEN`, `G-CLI-TESTS` | CI `linux` | the goldens of §4.10 and `tests/cli/lr-debug-fields.sh` |
| `G-DOCS-REFERENCE`, `G-STD-PHRASES`, `G-REND-TESTS` | CI `checks` | S1791, S1816 |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY` | lint | the eight codes appended (S1826, D293) |
| `G-REPO-RED-FIRST` | CI `checks` | S1768 |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | CI `checks`, lint | the new cases of the six self-tests |

### 5.2 Goals of this plan

Placed in `scripts/plan-goals.txt` while the plan is in progress (`GOAL plans/ozen-estimates-rest.md`), run by hand at each task and phase gate, removed in P4-5. P0-2 checks the options of B's tools at `lb-end` and amends the commands if they differ.

```bash
ER=plans/ozen-estimates-rest.md
plain() { scripts/build-plain.sh "$@" >/dev/null; }   # plain [--estimates DIR] REV DIR

# G-ER-DECISIONS: every decision of §2 is decided and recorded (P0-1)
grep -c '^### D[0-9]*\. .*\[decided\]' $ER      # 17
grep -c '^### D[0-9]*\. .*\[open\]' $ER         # 0
grep -c '^- \*\*Decision:\*\*' $ER              # 17

# G-ER-COVERAGE: every S item has a row in §5.3; every §8 item has a reason; every case named in §5.3 exists;
# every row with a way to break has a mutation record (P4-3)
diff <(sed -n '/^## 4\./,/^## 5\./p' $ER | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' $ER | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)   # empty
sed -n '/^## 8\./,/^## 9\./p' $ER | grep '^- ' | grep -vc 'Reason a command cannot decide:'  # 0
sed -n '/^### 5\.3/,/^## 6\./p' $ER | grep '^| S' | while IFS='|' read -r _ s _ test _; do
  t=$(grep -oE 'test-[a-z-]+\.sh' <<< "$test" | head -n 1); [ -n "$t" ] || continue
  for c in $(grep -oE '`[a-z0-9-]+`' <<< "${test#*$t}" | tr -d '`'); do grep -qF -- "$c" "scripts/$t" || echo "$s: $t has no case $c"; done
done                                            # empty
for s in $(sed -n '/^### 5\.3/,/^## 6\./p' $ER | grep '^| S' | grep -v '| — |' | grep -oE '^\| S[0-9]+' | tr -d '| '); do
  grep -q "^- Mutation check: .*— $s[,;]" $ER || echo "$s: no mutation record"
done                                            # empty

# G-ER-RECORDS: the records of P0-2 and P1-2 (S1760, S1811)
for f in scripts/layer-exceptions.txt scripts/estimates-separate-exceptions.txt; do
  git show "er-start:$f" | grep -P '\tC1\t' | cut -f1-3 | while IFS=$'\t' read -r a b c; do
    grep -q "^- C1 line: .*$(printf '%s' "$b" | head -c 40 | sed 's/[][\.*^$/]/\\&/g')" $ER || echo "no record: $f $a $b"
  done
done                                            # empty
grep -c '^- C1 line: ' $ER                      # >= 1
sed -n 's/^- Variants at er-start: empty \([0-9]*\), scaled [0-9]*, blanked \([0-9]*\)$/\1 \2/p' $ER \
  | awk '{ print ($1 >= 1 && $2 >= 1) ? "red" : "not red" }'   # red
grep -c '^- Until index: ' $ER                  # 1

# G-ER-SAME: the outputs of er-start and HEAD differ exactly by the lines of §9 (S1765)
w=$(mktemp -d)
plain er-start "$w/base" && plain HEAD "$w/new"
git show "HEAD:$ER" | sed -n 's/^- Changed output: //p' > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --changed "$w/changed.txt" "$w/base/ozen" "$w/new/ozen" tests/golden samples | tail -n 1
# ^compare: [1-9][0-9]* contexts, [1-9][0-9]* runs, 0 differ, [0-9]+ allowed, 0 stale$
rm -rf "$w"

# G-ER-REASONS: each line belongs to a row of §4.10 and names one of its S items; each comes with a change of the code
# (S1766, S1767)
rows=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep '^| ' | grep -v '^| Golden\|^| ---')
git show "HEAD:$ER" | grep '^- Changed output: ' | sed 's/^- Changed output: //' | while IFS='|' read -r ctx path why; do
  ctx=$(sed 's/^ *//; s/ *$//' <<< "$ctx"); read -r s _ <<< "$why"
  case $ctx in
    '*') key='`*`' ;;
    '<global>') key='`debug fields`' ;;
    tests/golden/*) key=$(echo "$ctx" | cut -d' ' -f1 | sed 's#^tests/golden/##; s#\.ozen$##; s#^#`#; s#$#`#') ;;
    *) echo "bad: $ctx"; continue ;;
  esac
  row=$(grep -F -- "$key" <<< "$rows" | head -n 1)
  [ -n "$row" ] || { echo "bad: no row for $ctx"; continue; }
  awk -F'|' '{ print $4 }' <<< "$row" | grep -qF "$s" || echo "bad: $s not in the row of $ctx"
done
for c in $(git rev-list er-start..HEAD); do
  git diff "$c^" "$c" -- $ER | grep -q '^+- Changed output: ' || continue
  [ -n "$(git diff --name-only "$c^" "$c" -- core/src cli/src)" ] || echo "bad: $c adds changed outputs without a change of the code"
done                                            # no "bad" line
# (an S item given as a range in a row, "S1783–S1786", is checked by its first and last number: P0-3 expands the ranges)

# G-ER-GOLDEN-ONLY: the goldens changed or added are those of §4.10; red-first exceptions only for "pins today" (S1768, S1769)
t=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep '^| ')
allowed=$(grep -oE '`[a-z-]+/[a-z0-9-]+`' <<< "$t" | tr -d '`' | sort -u)
pins=$(grep 'pins today' <<< "$t" | grep -oE '`[a-z-]+/[a-z0-9-]+`' | tr -d '`' | sort -u)
git diff --name-only er-start HEAD -- tests/golden | sed -E 's#^tests/golden/##; s#\.(ozen|out)$##' \
  | sort -u | grep -vxF -f <(printf '%s\n' $allowed)                       # empty
git diff --name-only er-start HEAD -- tests/cli | grep -vxF tests/cli/lr-debug-fields.sh   # empty
git diff er-start HEAD -- scripts/red-first-exceptions.txt | grep '^+[^+]' \
  | grep -vF -f <(printf '%s\n' $pins)                                     # empty

# G-ER-NEW-GOLDENS: the new goldens of §4.10 exist and did not exist at er-start
for g in until/food-first-below until/food-data-later removed/heating-bare removed/heating-own-action estimates/expect-no-data \
         estimates/value-zero-at estimates/value-zero-done estimates/model-incomplete estimates/bad-data-no-estimate \
         estimates/off-bad-data estimates/section-annotations estimates/cut-size-values estimates/cut-size-not-record; do
  [ -f "tests/golden/$g.ozen" ] && [ -f "tests/golden/$g.out" ] || echo "missing: $g"
  git cat-file -e "er-start:tests/golden/$g.ozen" 2>/dev/null && echo "existed: $g"
done                                            # empty

# G-ER-GOLDEN-LOCAL: the goldens pass with the plain build, and each changed golden failed at the parent of its commit
# (S1829; F22)
w=$(mktemp -d); plain HEAD "$w/new"
scripts/run-golden.sh "$w/new/ozen" tests/golden --jobs "$(nproc)" | tail -n 1     # golden: N passed, 0 failed, 0 timed out
bash tests/cli/lr-debug-fields.sh "$w/new/ozen"; echo $?                            # 0
pins=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep 'pins today' | grep -oE '`[a-z-]+/[a-z0-9-]+`' | tr -d '`')
for c in $(git rev-list er-start..HEAD -- tests/golden); do
  for g in $(git diff --name-only "$c^" "$c" -- 'tests/golden/*.out' | sed -E 's#^tests/golden/##; s#\.out$##'); do
    grep -qxF "$g" <<< "$pins" && continue
    plain "$c^" "$w/p" || { echo "build failed at the parent of $c"; continue; }
    echo "checked: $g"
    scripts/run-golden.sh "$w/p/ozen" tests/golden --only "$g" >/dev/null 2>&1 && echo "green at the parent: $g ($c)"
  done
done            # at least one "checked:" line; no "green at the parent" or "build failed" line
rm -rf "$w"

# G-ER-DEFINITIONS: the definitions keep their content, only the registry list grows by the codes appended so far, in order (S1793, S1825)
w=$(mktemp -d); plain er-start "$w/base" && plain HEAD "$w/new"
skip=$(sed -n '/^### 4\.10/,/^### 4\.11/p' $ER | grep '^| ' | grep -v '^| `\*`' | grep -oE '`[a-z-]+/[a-z0-9-]+`' | tr -d '`')
n=0 bad=0
for f in $(git ls-files 'tests/golden/*.ozen'); do
  g=${f#tests/golden/}; g=${g%.ozen}; grep -qxF "$g" <<< "$skip" && continue
  d=$(dirname "$f") b=$(basename "$f"); n=$((n + 1))
  for o in base new; do (cd "$d" && "$w/$o/ozen" check --format json --emit definitions "$b") > "$w/$o.json" 2>/dev/null; done
  python3 -B -c 'import json, sys
a, b = (json.load(open(p)).get("definitions", {}) for p in sys.argv[1:3])
new = [r["code"] for r in b.get("diagnostics", [])]
old = [r["code"] for r in a.get("diagnostics", [])]
k = len(new) - len(old)
ok = (not a and not b) or (a.get("definitions") == b.get("definitions") and 1 <= k <= 8 and new == old + ["EST%03d" % i for i in range(3, 3 + k)])
sys.exit(0 if ok else 1)' "$w/base.json" "$w/new.json" || { bad=$((bad + 1)); echo "differs: $g"; }
done
echo "definitions: $n inputs, $bad differ"      # definitions: N inputs, 0 differ (N >= 1)
rm -rf "$w"

# G-ER-C1-END: no C1 line is left (S1762; P3-8, P4-4)
for f in scripts/layer-exceptions.txt scripts/estimates-separate-exceptions.txt; do grep -cP '\tC1\t' "$f"; done   # each 0

# G-ER-PLACE: the analysis owns its codes, fields, items and the food choice (S1776, S1789, S1792, S1794, S1826)
for n in unknownEstimatesField estimatesFieldType unknownEstimatesMethod duplicateEstimates estimatesOverride \
         estimatesValueRange incompleteModel cutSizeValue; do
  f=$(git grep -l "OZNI_D_EST_$n" -- core/src); [ -n "$f" ] || echo "bad: not emitted: $n"
  for x in $f; do case $x in core/src/estimate*) ;; *) echo "bad: outside the analysis: $n $x" ;; esac; done
done
for d in estimate_fields estimate_items; do
  [ -n "$(git grep -l "$d\.def" -- 'core/src/estimate*')" ] || echo "bad: no analysis file includes $d.def"
  git grep -l "$d\.def" -- core/src ':!core/src/estimate*' | sed 's/^/bad: includes '"$d"': /'
done
idx=$(sed -n 's/^- Until index: //p' $ER)
[ -n "$(git grep -l "$idx" er-start -- core/src ':!core/src/estimate*')" ] || echo "bad: $idx not read outside the analysis at er-start"
git grep -l "$idx" -- core/src ':!core/src/estimate*' | sed 's/^/bad: still read: /'
diff <(grep -E '^OZNI_DIAG\(EST0(0[3-9]|10),' core/src/diag_codes.def) <(sed -n '/^### D285\./,/^### D286\./p' $ER \
  | grep -oE '^\| `EST0(0[3-9]|10)` \| `[a-zA-Z]+` \| [a-z]+' \
  | sed -E 's/^\| `(EST0(0[3-9]|10))` \| `([a-zA-Z]+)` \| ([a-z]+)$/OZNI_DIAG(\1, EST, \3, \U\4)/')
                                                # no "bad" line and an empty diff

# G-ER-FIELDS: debug fields has the rows of the core only; the references agree (S1790, S1791)
w=$(mktemp -d); plain er-start "$w/base" && plain HEAD "$w/new"
"$w/new/ozen" debug fields | grep -cE '^ingredient\.(estimates|heating) '   # 0
"$w/new/ozen" debug fields | grep -cx 'ingredient estimates Section'        # 1
echo $(( $("$w/base/ozen" debug fields | wc -l) - $("$w/new/ozen" debug fields | wc -l) ))   # 6
grep -cwE 'heatUp|soften|ingredient\.heating' reference/language.md         # 0
for f in heating hardness heatUp at soften direct; do grep -cw "\`$f\`" reference/estimates.md; done   # each >= 1
rm -rf "$w"

# G-ER-STD-CHECK: the bundled package passes, a broken one is reported (S1806, S1828)
w=$(mktemp -d)
python3 -B scripts/check-estimates-layer.py --make-variants "$w/v"
plain HEAD "$w/new" && plain --estimates "$w/v/broken" HEAD "$w/broken"
"$w/new/ozen" debug std-check | tail -n 1                     # result ok errors=0 warnings=0 infos=0
"$w/broken/ozen" debug std-check | grep -c ' EST008 '          # 1
"$w/broken/ozen" debug std-check | tail -n 1                  # result ok errors=0 warnings=1 infos=0
rm -rf "$w"

# G-ER-LAYER-LOCAL: the estimates layer check with its variants, goldens part, on this machine (S1807–S1813, S1820)
w=$(mktemp -d)
python3 -B scripts/check-estimates-layer.py --make-variants "$w/v"
plain HEAD "$w/new"
for v in empty scaled; do plain --estimates "$w/v/$v" HEAD "$w/$v"; done
python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" tests/golden > "$w/plain.txt"
tail -n 1 "$w/plain.txt"                                      # layer: N inputs, 0 differ
diff <(sed -n 's/^schedule codes: //p' "$w/plain.txt") <(sed -n 's/^- Schedule codes: //p' $ER)   # empty
for v in empty scaled; do
  python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --variant "$v=$w/$v/ozen" tests/golden | tail -n 1
done                                            # each: layer: N inputs, 0 differ (N >= 1)
python3 -B scripts/check-estimates-layer.py --ozen "$w/new/ozen" --blank-input tests/golden | tail -n 1
                                                # layer: N inputs, 0 differ, K skipped (N >= 1)
rm -rf "$w"

# G-ER-SURFACE: no file outside the scope changed (S1817)
for p in stdlib schemas bindings samples core/include VERSION estimates/package.ozen estimates/prelude.ozen \
         estimates/ingredients.ozen; do
  [ -n "$(git ls-tree -r --name-only er-start -- "$p" | head -n 1)" ] || echo "no tracked file: $p"
  git diff --quiet er-start HEAD -- "$p" || echo "changed: $p"
done                                            # empty

# G-ER-TEST-FIRST: self-test before checker, failing at the parent; the plan goal commits (S1818, S1819)
pairs="scripts/test-compare-outputs.sh:scripts/compare-outputs.py scripts/test-compare-outputs.sh:scripts/build-plain.sh
       scripts/test-check-estimates-layer.sh:scripts/check-estimates-layer.py
       scripts/test-check-estimates-separate.sh:scripts/check-estimates-separate.py
       scripts/test-check-layers.sh:scripts/check-layers.py scripts/test-check-lang-items.sh:scripts/check-lang-items.py"
optional="scripts/check-lang-items.py"
body() { git show "${1}:scripts/goals.sh" | awk -v drop="$2" '$0 ~ drop {s=1} !s {print} s && /^}/ {s=0}'; }
bad=0 commits=0; declare -A changed last
for pair in $pairs; do last[${pair##*:}]=er-start; done
for c in $(git rev-list --reverse er-start..HEAD); do
  commits=$((commits + 1))
  if [[ $(git log -1 --format=%s "$c") == "Plan goals:"* ]]; then
    diff -q <(body "$c^" '^goal_G_ER_') <(body "$c" '^goal_G_ER_') >/dev/null \
      || { echo "plan goals commit $c changes more of goals.sh"; bad=1; }
    extra=$(git diff --name-only "$c^" "$c" -- . ':!scripts/goals.sh' ':!scripts/plan-goals.txt' ':!.rulesync' ':!plans' \
            ':!CLAUDE.md' ':!AGENTS.md' ':!.cursor' ':!.github/copilot-instructions.md')
    [ "$c" = 9cbdf169f82915ea2818ee66d1b8ec3c3547e0ac ] && [ "$extra" = tests/golden/estimates/expect-no-data.ozen ] && extra=""
    [ -z "$extra" ] || { echo "plan goals commit $c changes other files"; bad=1; }
    continue
  fi
  for pair in $pairs; do
    t=${pair%%:*} k=${pair##*:}
    git diff --quiet "$c^" "$c" -- "$k" && continue
    prev=${last[$k]}; last[$k]=$c; changed[$k]=1
    [ -n "$(git log --format=%H "$prev..$c^" -- "$t")" ] || { echo "$c changes $k with no self-test change before"; bad=1; continue; }
    w=$(mktemp -d); git worktree add -q --detach "$w" "$c^" || { echo "cannot check out the parent of $c"; bad=1; continue; }
    out=$(cd "$w" && bash "$t" 2>/dev/null | tail -n 1)
    [[ $out =~ ^[0-9]+\ cases,\ [1-9][0-9]*\ failed$ ]] || { echo "$t at the parent of $c: '$out'"; bad=1; }
    git worktree remove --force "$w"
  done
done
for pair in $pairs; do k=${pair##*:}; [ -n "${changed[$k]:-}" ] || [ "$k" = "$optional" ] || { echo "never changed: $k"; bad=1; }; done
echo "test-first: $commits commits, ${#changed[@]} checkers, $bad"   # test-first: N commits, 5 or 6 checkers, 0 — and no other line

# G-ER-DOCS: the documents name the new codes, the rule of until: and the new names (S1782, S1814–S1816)
for c in EST003 EST004 EST005 EST006 EST007 EST008 EST009 EST010; do grep -cw "$c" reference/estimates.md; done   # each >= 1
grep -ciE 'first leaf.*below' reference/language.md                                                     # >= 1
grep -cE 'localOverride|duplicateDefinition' reference/estimates.md                                     # 0
sed -n '/^The section .estimates./,/^$/p' reference/language.md | grep -cE 'localOverride|duplicateDefinition'  # 0
grep -cw EST006 reference/language.md; grep -cw EST007 reference/language.md                          # each >= 1
for n in unknownEstimatesField estimatesFieldType unknownEstimatesMethod duplicateEstimates estimatesOverride \
         estimatesValueRange incompleteModel cutSizeValue; do
  grep -cE "^  $n: \[" renderers/lib/names.mjs
  k=$(sed -E 's/([A-Z])/-\L\1/g' <<< "$n")
  en=$(sed -n "s/^diag-$k = //p" phrases/en.ftl); ja=$(sed -n "s/^diag-$k = //p" phrases/ja.ftl)
  [ -n "$en" ] && [ "$en" != "$ja" ] && grep -qP '[\x{3040}-\x{30ff}\x{4e00}-\x{9fff}]' <<< "$ja" && echo 1 || echo 0
done                                            # each 1

# G-ER-CI: the newest push runs of ci.yml and agents.yml, and the newest hand run of ci.yml,
# on a commit that differs from HEAD only under plans/, succeeded (P4-2, P4-4)
for spec in "ci.yml push" "agents.yml push" "ci.yml workflow_dispatch"; do
  set -- $spec
  r=
  for sha in $(git log --format=%H -n 30 HEAD); do
    git diff --quiet "$sha" HEAD -- . ':!plans/' || continue
    r=$(gh run list --workflow "$1" --event "$2" --commit "$sha" --limit 1 --json conclusion --jq '.[0].conclusion // empty')
    [ -n "$r" ] && break
  done
  echo "$1 $2 ${r:-none}"
done                                            # exactly: "ci.yml push success", "agents.yml push success", "ci.yml workflow_dispatch success"

# G-ER-ALL: the lint, the lint goals this plan changes, and the goals above that run here
scripts/goals.sh --lint; echo $?                # 0
scripts/goals.sh --local G-CORE-LAYERS G-CORE-ESTIMATES-SEPARATE G-CORE-LANG-ITEMS G-CORE-DIAG-APPEND \
  G-CORE-DIAG-REGISTRY G-REPO-SELFTEST-COVERAGE; echo $?   # 0
for g in G-ER-SAME G-ER-REASONS G-ER-GOLDEN-ONLY G-ER-NEW-GOLDENS G-ER-GOLDEN-LOCAL G-ER-DEFINITIONS G-ER-C1-END \
         G-ER-PLACE G-ER-FIELDS G-ER-STD-CHECK G-ER-LAYER-LOCAL G-ER-SURFACE G-ER-TEST-FIRST G-ER-DOCS; do
  scripts/goals.sh "$g" | tail -n 1
done                                            # each "goal G-ER-…: pass …"
```

- When a test fails, the test is not loosened: the cause is found, and a mismatch with the spec is reported to the user. A difference in `G-ER-SAME` that no line names is a bug of the change or a wrong prediction (D280); a stale line is a predicted change that did not happen. Both stop the task until the cause is recorded in §9.
- On this machine, the standing goals that run the program read an old cmake build (F22); `G-ER-GOLDEN-LOCAL`, `G-ER-STD-CHECK`, `G-ER-FIELDS` and `G-ER-LAYER-LOCAL` run the same checks with the plain build, and CI (P4-2) runs the standing goals themselves.
- `G-ER-SAME` with the lines of §9, `G-ER-REASONS`, `G-ER-DEFINITIONS`, the goldens and `G-ER-GOLDEN-ONLY` are the machine check of "only the listed outputs changed"; `G-ER-LAYER-LOCAL` and, after the plan, `G-API-ESTIMATES-LAYER` and rule own are the machine check of the boundary. Only the pushes and hand starts, the choice of a task for an unpredicted C1 line, and the wording of the new Japanese messages go to §8.

### 5.3 Coverage table

| S item | Aspect | Test or goal | Way to break | Main task |
| --- | --- | --- | --- | --- |
| S1760 | data completeness | `G-ER-RECORDS` (each C1 line at `er-start` has a record) | — | P0-2 |
| S1761 | real path | `G-CORE-LAYERS`, `G-CORE-ESTIMATES-SEPARATE` after each task (a stale line fails them) | leave the line after the move | P1-3, P2-1–P2-3, P3-2, P3-3 |
| S1762 | end state | `G-ER-C1-END` | leave one C1 line | P3-8 |
| S1763 | persistence (after the plan) | `test-check-estimates-separate.sh` `plan-c1-malformed`, `test-check-layers.sh` `plan-c1-malformed` | accept `C1` | P3-8 |
| S1821 | normal, not applying, persistence | `test-check-layers.sh` `own-est-outside`, `own-est-inside`; `G-CORE-LAYERS` | skip rule own | P3-8 |
| S1764 | normal, boundary | `test-compare-outputs.sh` `changed-any-context`, `changed-no-reason`, `changed-stale` | keep the alloc-only rule | P1-1 |
| S1822 | normal, stale | `test-compare-outputs.sh` `changed-star-allowed`, `changed-star-stale` | read `*` as a context name | P1-1 |
| S1765 | real path | `G-ER-SAME` | allow every pair | every task |
| S1766 | data completeness | `G-ER-REASONS` | write a line for a context of no row | every task with a change |
| S1767 | order | `G-ER-REASONS` | add the lines in a commit of their own | every task with a change |
| S1768 | order, separation | `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` in CI; `G-ER-GOLDEN-LOCAL`; `G-ER-GOLDEN-ONLY` (exceptions for "pins today" only) | commit a golden after its change | every task with a change |
| S1769 | negative | `G-ER-GOLDEN-ONLY` | change a golden outside §4.10 | every task |
| S1770 | normal, real path | `test-compare-outputs.sh` `estimates-dir` (a package with one changed value gives another `debug embedded-estimates`) | ignore `--estimates` | P1-1 |
| S1771 | normal | `until/food-first-below` (`G-ER-GOLDEN-LOCAL`, `G-CORE-GOLDEN`) | keep the first component | P2-1 |
| S1772 | not applying | `until/food-first-below` | choose the first leaf with the axis | P2-1 |
| S1773 | independence of the data | `until/food-data-later` (two argument lines, on and off); `G-ER-LAYER-LOCAL` (variant `empty`, JSON IR) | use `until_est.first` again | P2-1 |
| S1774 | unchanged output | `G-ER-SAME` (no line for the other `until/` contexts) | estimate from the chosen leaf only | P2-1 |
| S1775 | changed output | `G-ER-SAME` (the lines of `composite/effect-raise`) | — | P2-1 |
| S1776 | placement | `G-ER-PLACE` (the index read outside the analysis at `er-start`, not at `HEAD`) | read the index in the output | P2-1 |
| S1777 | normal | `removed/heating-bare` | keep `heating` in the names | P2-2 |
| S1778 | not applying | `removed/heating-bare` (recipe `ownValue`) | report every name `heating` | P2-2 |
| S1823 | boundary | `removed/heating-own-action` | skip `SYN018` when an action `heating` exists | P2-2 |
| S1779 | unchanged output | `removed/heating-builtin`, `removed/heating-forms`; `G-ER-SAME` | drop the row of `removed.def` | P2-3 |
| S1780 | placement | `G-CORE-ESTIMATES-SEPARATE` (no C1 line), `G-CORE-TABLES` | write the name in `parse.c` again | P2-3 |
| S1781 | not applying | `test-check-estimates-separate.sh` `removed-def-skipped`, `removed-def-only` | read `removed.def` | P1-3 |
| S1782 | document | `G-ER-DOCS` | keep `localOverride` in the reference | P4-1 |
| S1783 | negative | `G-ER-LAYER-LOCAL` (`--blank-input`); the goldens of §4.10 | keep `NAM023` for the inside of estimates | P3-2 |
| S1824 | not applying (annotations) | `estimates/section-annotations` | drop the annotation checks inside sections | P3-2 |
| S1784 | normal | `estimates/section-unknown-field`, `defs/fields-unknown` | report `NAM023` | P3-2 |
| S1785 | normal | `estimates/section-dims`, `estimates/section-hardness-value`, `defs/fields-sort`, `estimates/section-forms` | report `TYP001` | P3-2 |
| S1786 | normal | `estimates/section-heating-keys`, `silent/heating-keys` | report `NAM001` | P3-2 |
| S1787 | side effect | `estimates/bad-data-no-estimate` (one recipe per code: `SCH012`, no `ASM010`); `estimates/section-forms` (a project's section with `EST008` over the package's) | use the data anyway | P3-2, P3-4, P3-6 |
| S1788 | not applying (off) | `estimates/off-bad-data` (`--estimates off` and `Options.estimates: off`) | check the sections with the estimates off | P3-2 |
| S1789 | placement | `G-ER-PLACE`; `G-CORE-LAYERS` (no exception) | include it from `fields.def` again | P3-2 |
| S1790 | changed output | `G-ER-FIELDS`; `G-ER-SAME` (the line of `debug.fields`) | print the six rows | P3-2 |
| S1791 | document | `G-ER-FIELDS` (both references); `tests/cli/lr-debug-fields.sh` (`G-ER-GOLDEN-LOCAL`) | leave `heatUp` in `reference/language.md` | P3-2 |
| S1792 | placement | `G-ER-PLACE`; `G-CORE-LANG-ITEMS`; `G-ER-SAME` (no line but those of S1830) | include it from `lang_items.def` again | P3-3 |
| S1830 | changed output | `G-ER-SAME` (the lines of `decl/enum`, `decl/menu`, `decl/recipe`) | keep `Hardness` reserved | P3-3 |
| S1793 | unchanged output | `G-ER-DEFINITIONS` | print the estimates fields with the core's table | P3-2 |
| S1825 | changed output, order | `G-ER-DEFINITIONS`; `G-ER-SAME` (the `*` lines) | append the codes in another order | P3-2, P3-4, P3-6 |
| S1794 | placement | `G-ER-PLACE`; `G-CORE-LAYERS` rules est and own | emit `EST003` in `defcheck.c` | P3-2, P3-4, P3-6 |
| S1826 | data completeness, order | `G-ER-PLACE` (the diff with the table of D285); `G-CORE-DIAG-APPEND` | swap two names | P3-2, P3-4, P3-6 |
| S1795 | normal | `estimates/extend-override`, `extend-other-field`, `extend-replace-whole` | report `NAM006` | P3-4 |
| S1796 | normal | `estimates/extend-twice`, `estimates/inline-and-extend` | report `NAM004` | P3-4 |
| S1797 | not applying | `G-ER-SAME` (no line for the other goldens of `NAM004` and `NAM006`) | drop `NAM006` everywhere | P3-4 |
| S1798 | normal, data dependence, selector forms | `estimates/expect-no-data` (by category and by name); `estimates/expect-off`; `estimates/expect-mixed` (a category of the analysis and the check) | keep `est.on ||` | P3-5 |
| S1799 | not applying | `G-ER-SAME` (no line for the other goldens of `NAM018`) | never report `NAM018` | P3-5 |
| S1800 | boundary (0) | `estimates/value-zero-done` | check `at` only | P3-6 |
| S1801 | boundary (0) | `estimates/value-zero-at` | check times only | P3-6 |
| S1802 | data completeness, order | `estimates/model-incomplete`; `estimates/definitions-section`, `defs/fields-forms`, `silent/props-dim` | name the last missing field | P3-6 |
| S1827 | overlap | `estimates/model-incomplete` (a field with `EST004`; a section with `EST005`) | count a field with `EST004` as missing | P3-6 |
| S1803 | boundary (1), not applying | `estimates/model-incomplete` (a section with stage fields only and one with 1 s and 1 mm) | report `EST009` for stage-only sections | P3-6 |
| S1804 | real path | `estimates/value-zero-at` | give up silently again | P3-6 |
| S1805 | real path | `estimates/value-zero-done` | estimate 0 s | P3-6 |
| S1806 | data completeness | `G-ER-STD-CHECK`; `G-STD-CHECK` in CI | report a warning on the bundled package | P3-6 |
| S1828 | real path (the package is read) | `G-ER-STD-CHECK` (`broken`); `G-API-ESTIMATES-LAYER` | skip the package in `std-check` | P3-6 |
| S1831 | normal, boundary (0, negative, dimension, 1 mm), not applying (estimates off) | `estimates/cut-size-values`, `estimates/cut-size-not-record` | do not report the value | P4-4 |
| S1832 | side effect | `estimates/cut-size-values` (the reported styles get the time of the unlisted style), `estimates/cut-size-not-record` | use the reported value | P4-4 |
| S1807 | normal | `test-check-estimates-layer.sh` `variant-diag-differs`, `variant-ir-differs`, `variant-food-differs`, `variant-time-only`, `variant-asm-to-sch` | compare EST too | P1-2 |
| S1808 | data completeness | `test-check-estimates-layer.sh` `make-variants` | leave one ingredient in `empty` | P1-2 |
| S1809 | normal | `test-check-estimates-layer.sh` `blank-keeps-positions`, `blank-diag-differs` | blank the whole line | P1-2 |
| S1820 | not applying | `test-check-estimates-layer.sh` `blank-syntax-skipped`, `blank-annotation-skipped` | blank an input with a syntax error inside its section | P1-2 |
| S1810 | boundary (0), report | `test-check-estimates-layer.sh` `empty-input`, `summary-last` | pass with 0 inputs | P1-2 |
| S1811 | the hole is real | `G-ER-RECORDS` (the counts at `er-start` are at least 1) | — | P1-2 |
| S1812 | prerequisite fixed | `test-check-estimates-layer.sh` `schedule-from-layers`, `schedule-empty`; `G-ER-LAYER-LOCAL` (the diff with §9) | keep the handwritten set | P1-2 |
| S1813 | real path (CI) | `G-API-ESTIMATES-LAYER` in CI; `G-ER-LAYER-LOCAL` | drop a variant from the goal | P3-7 |
| S1814 | document | `G-ER-DOCS` | leave `EST009` out of the reference | P4-1 |
| S1815 | document | `G-ER-DOCS` | delete the sentence | P4-1 |
| S1816 | document, data completeness | `G-ER-DOCS` (names, both messages); `G-DOCS-REFERENCE`, `G-STD-PHRASES`, `G-REND-TESTS` in CI | copy the English message into `ja.ftl` | P3-2, P3-4, P3-6 |
| S1817 | negative | `G-ER-SURFACE` | touch `estimates/ingredients.ozen` | every task |
| S1818 | order | `G-ER-TEST-FIRST` | commit a checker before its self-test | every task with a checker |
| S1819 | order | `G-ER-TEST-FIRST` | edit a checker in a `Plan goals:` commit | P0-3, P4-5 |
| S1829 | real path (goldens here) | `G-ER-GOLDEN-LOCAL` | commit the change before its golden | every task with a change |

Audit of the first draft (2026-12-06, an independent subagent, 19 findings, all taken): the registry list of the definitions paths in every context and the two goldens that hold it (D281, S1793, S1822, S1825, F18, `G-ER-DEFINITIONS`); the path sets by the names of the tool, and the exit statuses (§4.10, F3, F7, F19); `extend-other-field` and the partial models of four goldens (F7, F21, S1802, S1827); the annotations inside sections (D285, S1824, S1820, F20); the broken package for `std-check` (D289, D291, S1828); the JSON IR and the `ASM010` → `SCH012` of the variant comparison, the schedule codes compared with §9, the last line (S1807, S1810, `G-ER-LAYER-LOCAL`); the old build of `$OZ` and the red goldens checked with the plain build (F11, F22, S1829, `G-ER-GOLDEN-LOCAL`); the context and the S item of each line tied to §4.10 (S1766, `G-ER-REASONS`); the user's action named `heating` (D283, S1778, S1823); the documents of the override and the duplicate, the absent list of built-ins, both references of the fields (S1782, S1791, F8, F17); the patterns of `debug fields` (S1790); `Options.estimates: off`, the data that gives no estimate, the forms of the selector (S1787, S1788, S1798); the reverse rule of the analysis's codes (D292, S1821); `G-ER-PLACE` that could pass with nothing found (S1776, S1789, S1792); `names.mjs`, the registry rows against D285, the order of the tasks (S1816, S1826, §7); the pair of `check-lang-items.py` (S1818); the completion conditions as commands (`G-ER-RECORDS`, P0-3, P2-3, P3-3, P3-7, `G-ER-ALL`); the parts of §8 that a command decides (`G-ER-RECORDS`, `G-ER-DOCS`); B's tools that already exist (F1, F3); the prelude kept out of the variants (§1).

---

## 6. Phases and tasks

Status is reported per phase and per kind of check. Example: "Phase 3: `G-ER-SAME` 0 differ, 8,042 allowed, 0 stale at P3-4; the goldens pass with the plain build. CI: not pushed."

Each task that changes a checker commits the self-test cases first and records in §9 the mutation checks of its rows. Each task that changes behaviour follows D280: goldens first (red), then the change with its `- Changed output:` lines, then `G-ER-SAME`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-ER-GOLDEN-LOCAL`, `G-ER-SURFACE` and the lint, recorded in §9. "No output changes" in a task means: `git diff HEAD^ HEAD -- plans/ozen-estimates-rest.md | grep -c '^+- Changed output:'` gives 0 for its commit, and `G-ER-SAME` passes.

### Phase 0 — Decisions and preparation

- **P0-1** Decide D277–D292 with the user and write the decisions into this file. Done when: `G-ER-DECISIONS` gives 16, 0, 16.
- **P0-2** Start and retake. Precondition: the user asked to start; `git status --short` is empty; `git tag -l lb-end` prints `lb-end`; `git merge-base --is-ancestor lb-end HEAD` exits 0; `grep -c '^G-' scripts/plan-goals.txt` gives 0. Then: read the two exception files and record each C1 line (S1760); record `- Until index: <name>`, the name through which the output reads the analysis's leaf index after B; retake §3 at `HEAD` (the file names and line numbers after B, the options of `scripts/build-plain.sh` and `scripts/compare-outputs.py`, `scripts/layers.txt` for the schedule layer); amend §1, §3, §4, §5.2 and §6 where B's end state differs from the predictions, in one commit `Retake the facts of the estimates rest plan at lb-end`, and show the amendments to the user (§8); set the tag `er-start`; record `- P0-2 record: <commit of er-start>`. Done when: `git tag -l er-start` prints `er-start`; `grep -c '^- P0-2 record:' plans/ozen-estimates-rest.md` gives 1; the C1 and `Until index` parts of `G-ER-RECORDS` pass.
- **P0-3** Goals, in a commit whose subject starts with `Plan goals:`. Turn §5.2 into `goal_G_ER_*` (expanding the ranges of S items in §4.10 for `G-ER-REASONS`); write `scripts/plan-goals.txt`; add this plan to the list of plans in `.rulesync/rules/overview.md` with the sentence `In progress: its goals are in scripts/plan-goals.txt.` and the prefix `G-ER-*`, remove "Every plan below has ended", and generate the agent files. Done when: `diff <(grep -oE '^# G-ER-[A-Z0-9-]+' plans/ozen-estimates-rest.md | tr -d '# ' | sort) <(scripts/goals.sh --list | grep -oE '^G-ER-[A-Z0-9-]+' | sort)` is empty; `G-ER-DECISIONS` passes; `scripts/goals.sh --lint` exits 0.

### Phase 1 — The tools

- **P1-1** E11: the cases of S1764, S1770, S1822 in `scripts/test-compare-outputs.sh`; then `scripts/compare-outputs.py` and `scripts/build-plain.sh --estimates DIR`. Done when: the self-test ends with `0 failed`; `G-ER-SAME` passes with 0 allowed; mutations recorded.
- **P1-2** E9 tools: the cases of S1807–S1810, S1812, S1820 in `scripts/test-check-estimates-layer.sh`; then `scripts/check-estimates-layer.py` (`--variant`, `--blank-input`, `--make-variants`, the JSON IR comparison, the derived schedule codes). `G-API-ESTIMATES-LAYER` does not change yet. Run the variants on the baseline program and record `- Variants at er-start: empty <D>, scaled <D>, blanked <D>` (S1811) and `- Schedule codes: <set>` in §9. Done when: the self-test ends with `0 failed`; the plain comparison of the checker on the goldens with the plain build of `HEAD` ends with `0 differ`; the variants part of `G-ER-RECORDS` gives `red`; mutations recorded.
- **P1-3** E4 tool: the cases `removed-def-skipped`, `removed-def-only` in `scripts/test-check-estimates-separate.sh`; then the checker skips `core/src/removed.def` (S1781), removing the C1 lines that this makes stale (X4, the three rows of `removed.def`). Done when: the self-test ends with `0 failed`; `G-CORE-ESTIMATES-SEPARATE` passes; mutations recorded.
- **P1-4** Gate. Done when: `G-ER-SAME` (0 allowed), `G-ER-SURFACE`, `G-ER-TEST-FIRST` (its line "never changed" allowed for `check-layers.py`) pass; `scripts/goals.sh --lint` exits 0.

### Phase 2 — The language side

- **P2-1** E2 (D282): commit the new goldens `until/food-first-below` and `until/food-data-later` (red); then the choice in the check layer, the read of `until.food` in the output without the analysis's index, the C1 line Y4 if it exists, and the `- Changed output:` lines (S1771–S1776). Done when: `G-ER-SAME`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-ER-GOLDEN-LOCAL`, and the `Until index` part of `G-ER-PLACE` pass; mutations recorded.
- **P2-2** E3 (D283): commit `removed/heating-bare` with the recipes `bare` and `ownValue` (red), and `removed/heating-own-action` (with its red-first exception, "pins today"); then `heating` leaves the built-in names, the C1 line X3 updated or removed, and the changed-output lines (S1777, S1778, S1823). Done when: `G-ER-SAME`, `G-ER-GOLDEN-LOCAL`, `G-CORE-ESTIMATES-SEPARATE` pass; mutations recorded.
- **P2-3** E4 (D284): the parser finds a removed call by the rows of kind `CALL` of `removed.def`, comparing the callee with the row's word without its `()`, and reads the arguments from that row, so `parse.c` names neither the word nor the row's id; the C1 lines X1, X2 are removed (S1779, S1780). No output changes. Done when: the no-output-change condition holds; `G-CORE-ESTIMATES-SEPARATE` and `G-CORE-TABLES` pass.
- **P2-4** Gate: as P1-4, and `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-ER-GOLDEN-LOCAL` pass.

### Phase 3 — The analysis side

- **P3-1** Preparation: record in §9 the line `- Paths of DIAG: …` and `- Paths of JSON-IR: …`, the paths of `CONTEXT_PATHS` whose writers print the diagnostics, the exit status or the JSON IR, from `git grep` of the output-layer files and of `cli/src/main.c` (D280). Done when: `grep -c '^- Paths of \(DIAG\|JSON-IR\): ' plans/ozen-estimates-rest.md` gives 2.
- **P3-2** E5 (D285, D286): commit the expected outputs of the goldens of N2 in §4.10, of `estimates/definitions-section` and `api/local-not-listed`, of `tests/cli/lr-debug-fields.sh`, and the new goldens `estimates/section-annotations` (with its red-first exception, "pins today"), `estimates/off-bad-data` and `estimates/bad-data-no-estimate` (the recipes of `EST003`–`EST005`) (red); then `core/src/estimate_check.c`, `EST003`–`EST005` appended with their messages, names and reference entry, the core's checks of the fields of estimates sections removed, `fields.def` no longer including `estimate_fields.def`, the check of the heating section moved, the C1 lines X5, Y1 and Y3 removed, `reference/language.md` and `reference/estimates.md` for the fields, and the changed-output lines, with the `*` lines of `DEFS` (S1783–S1791, S1793, S1794, S1816, S1824–S1826). Done when: `G-ER-SAME`, `G-ER-DEFINITIONS`, `G-ER-FIELDS`, `G-ER-GOLDEN-LOCAL`, `G-CORE-LAYERS`, `G-CORE-DIAG-APPEND` pass, and `G-ER-PLACE` reports only the codes of P3-4 and P3-6 and the names of P3-3; mutations recorded.
- **P3-3** E8: `lang_items.def` no longer includes `estimate_items.def`; the analysis reads its own table; the C1 line Y2 removed; `scripts/lang-items-allow.txt` lists `Hardness`, the type of the field `hardness` of `estimate_fields.def`; the changed-output lines of S1830 (S1792, S1830). Done when: `G-ER-SAME` passes with those lines; `G-CORE-LANG-ITEMS`, `G-CORE-LAYERS` pass, and `G-ER-PLACE` reports only the codes of P3-4 and P3-6.
- **P3-4** E6, sections (D287): commit the expected outputs of the five goldens of N1 in §4.10 and the recipe of `EST006` in `estimates/bad-data-no-estimate` (red); then `EST006`, `EST007` appended and emitted by the analysis, `add_section` without `NAM004`/`NAM006` for estimates sections, the ingredient of a duplicate without data, and the changed-output lines (S1787, S1795–S1797). Done when: `G-ER-SAME`, `G-ER-DEFINITIONS`, `G-ER-GOLDEN-LOCAL` pass, and `G-ER-PLACE` reports only the codes of P3-6 and, if P3-3 is not done, its names; mutations recorded.
- **P3-5** E6, `@expect` (D287): commit `estimates/expect-no-data` (red); then `levels.c` and the changed-output lines (S1798, S1799). Done when: `G-ER-SAME`, `G-ER-GOLDEN-LOCAL` pass; mutations recorded.
- **P3-6** E7, E10 (D288, D291): commit `estimates/value-zero-at`, `estimates/value-zero-done`, `estimates/model-incomplete`, the recipes of `EST008` and `EST009` in `estimates/bad-data-no-estimate`, and the `EST009` of `estimates/definitions-section`, `defs/fields-forms`, `silent/props-dim` (red); then `EST008`, `EST009` appended, the checks of the values and of the model, `debug std-check` running the analysis's checks on the package, and the changed-output lines (S1800–S1806, S1827, S1828). If `debug std-check` reports an `EST` diagnostic on the bundled package, the task stops (R3). Done when: `G-ER-SAME`, `G-ER-STD-CHECK`, `G-ER-PLACE`, `G-ER-DEFINITIONS`, `G-ER-GOLDEN-LOCAL` pass; mutations recorded.
- **P3-7** E9 goal (D289, D290): `goal_G_API_ESTIMATES_LAYER` runs the variants, `--blank-input` and the broken package with `need gcc`, and wants the schedule codes of §9 (S1813). Done when: `G-ER-LAYER-LOCAL` passes; `bash -n scripts/goals.sh` exits 0 and `grep -c 'need gcc' <(sed -n '/^goal_G_API_ESTIMATES_LAYER()/,/^}/p' scripts/goals.sh)` gives 1; the goal itself runs in P4-2.
- **P3-8** End of the C1 lines: the cases `plan-c1-malformed` in the two self-tests and the cases of rule own; then the two checkers accept only `C2`, and `scripts/check-layers.py` gains rule own (S1762, S1763, S1821). Gate: as P2-4, and `G-ER-C1-END`, `G-ER-NEW-GOLDENS`, `G-ER-DEFINITIONS`, `G-ER-LAYER-LOCAL`, `G-ER-STD-CHECK`, `G-ER-FIELDS` pass.

### Phase 4 — Documents, CI and the end

- **P4-1** `reference/estimates.md` (the seven codes, the checks, the override and the duplicate), `reference/language.md` (the rule of `until:`, the override and the duplicate), `core/README.md` (`estimate_check.c`), `CONTRIBUTING.md` (`--estimates DIR`, the `--changed` lines, the variants of the estimates layer check). Done when: `G-ER-DOCS` passes; `scripts/goals.sh --lint` exits 0.
- **P4-2** First CI runs. Ask the user before the push and before the hand start (D277); run `G-REPO-NOREPLY`; push; start `gh workflow run ci.yml --ref main`; read the runs. If a goal fails in CI (`G-CORE-GOLDEN` in four configurations, `G-API-ESTIMATES-LAYER` with the samples and the variants, `G-STD-CHECK`, `G-STD-PHRASES`, `G-REND-TESTS`, `G-DOCS-REFERENCE`, `G-REPO-RED-FIRST` and the others that need tools this machine lacks), the task stops, and §9 records the cause and the user's answer before the next push. Done when: `G-ER-CI` passes; `git rev-parse origin/main` equals `git rev-parse HEAD`.
- **P4-3** Coverage audit: compare §9 with the S items and §5.3; judge each §8 item again; ask an independent subagent the audit question of the verifiable-plan method, with the sources of the self-tests and the new goldens; add tests or write the reason in §9. Done when: `G-ER-COVERAGE` gives empty, 0, empty and empty; §9 has a line `- Coverage audit: <k> findings, <m> taken`.
- **P4-4** Final gate: ask the user before the push; push; run every goal of §5; record in §9 the number of changed-output lines by S item. Done when: `G-ER-ALL`, `G-ER-C1-END` and `G-ER-CI` pass and §9 has the record.
- **P4-5** End, in a commit whose subject starts with `Plan goals:`: remove every `goal_G_ER_*`; leave `scripts/plan-goals.txt` with its header only; in `.rulesync/rules/overview.md`, drop the in-progress sentence and put back "Every plan below has ended"; generate the agent files; set the tag `er-end`; record `- Retired goals: <date>, <commit>` in §9; ask the user before the push. Done when: `grep -c '^goal_G_ER_' scripts/goals.sh` gives 0; `grep -c '^G-' scripts/plan-goals.txt` gives 0; `G-REPO-SETUP` passes; `grep -c 'Every plan below has ended' CLAUDE.md` gives 1; `git tag -l er-end` prints `er-end`.

---

## 7. Dependencies between tasks

- P0-1 → P0-2 → P0-3 → Phase 1. P0-2 waits for `lb-end`; if B's end state differs from the predictions, the amendments of P0-2 come before P0-3.
- P1-1 first: every later task uses `G-ER-SAME`. P1-2 and P1-3 are independent of each other.
- P2-1, P2-2 and P2-3 are independent of each other after P1-1; P2-3 after P1-3.
- P3-1 before P3-2. The codes are appended in the order `EST003`–`EST009`, so P3-2 → P3-4 → P3-6; P3-3 after P3-2; P3-5 independent of P3-4 and P3-6.
- P3-7 after P1-2, P2-1, P3-2, P3-4, P3-5 and P3-6 (the variants pass only when the holes are closed).
- P3-8 after every task that removes a C1 line.
- P4-1 after P3-8; P4-2 after P4-1 and the user's answer; P4-3, P4-4 and P4-5 last, in this order.

---

## 8. Checks handed to the user

- Each push and each hand start of a workflow — Reason a command cannot decide: a push publishes and a hand start spends CI time, which the user decides (D277); on 2026-12-07 the user decided once for the whole plan that the agent does them as the work needs.
- Which task takes a C1 line that P0-2 finds but §1 did not predict, and whether a predicted change still applies after B — Reason a command cannot decide: `G-ER-RECORDS` checks that every C1 line has a record and a task, but the choice of the task is a design choice.
- The wording of the Japanese messages of `EST003`–`EST010` in `phrases/ja.ftl` — Reason a command cannot decide: `G-ER-DOCS` checks that each message exists, is Japanese and differs from the English one; whether it reads naturally to a cook is a judgment.

---

## 9. Facts to record during the work

- P0-2: one line `- C1 line: FILE | RULE or TEXT | TASK` per C1 line; `- Until index: <name>`; the facts retaken; `- P0-2 record: <commit of er-start>`.
- P1-2: `- Variants at er-start: empty <D>, scaled <D>, blanked <D>`; `- Schedule codes: <set>`.
- P3-1: `- Paths of DIAG: …`; `- Paths of JSON-IR: …`.
- Each task with a change: the lines `- Changed output: CONTEXT | PATH | S#### reason`, in the commit of the change (D280); then `- <task>: compare: <C> contexts, <R> runs, 0 differ, <A> allowed, 0 stale`.
- Each task: the mutation checks, one line each: `- Mutation check: <test> — <S item>, <way to break>: <how it failed>. Restored: pass`.
- A wrong prediction: `- Prediction corrected: <S item>, <what differed>, <why>`.
- P1-4, P2-4, P3-8, P4-2, P4-4: the gate results.
- P4-3: `- Coverage audit: <k> findings, <m> taken`, and each finding not taken with its reason.
- P4-5: `- Retired goals: <date>, <commit>`, then the goals removed.

---

## 10. Risks

- **R1** B ends in another state than its plan predicts (other file names, other C1 lines, other options of its tools). Detection: P0-2 (S1760, `G-ER-RECORDS`); the amendments go to the user before P0-3 (§8).
- **R2** A change shows on a path the prediction missed, such as the steps writer printing `until.food` or a definitions path printing estimates fields with the core's table. Detection: `G-ER-SAME` (an unlisted difference), `G-ER-DEFINITIONS`; D280 corrects the S item first.
- **R3** The new checks find an error in the bundled package (`debug std-check`, `G-ER-STD-CHECK`). Mitigation: the task stops; fixing the data changes the outputs of many contexts and the package's version rule (D278), which the user decides.
- **R4** A warning in place of an error changes the exit status, and with it `debug.definitions`, `debug.entry`, `render` and `build` of the goldens of N2 (F19). Detection: the set `DIAG` of §4.10 and P3-1; `G-ER-SAME` finds the rest.
- **R5** The variants need gcc in the checks job of CI and three more builds (about 10 s each on 4 cores, estimated). Detection: `need gcc` fails the goal where gcc is missing; P4-2 records the time.
- **R6** The `*` lines allow any difference on the definitions paths, so a change of the definitions themselves would pass `G-ER-SAME`. Mitigation: `G-ER-DEFINITIONS` compares `definitions.definitions` of every golden and wants the registry list to grow by exactly the seven codes.
- **R7** The choice of `until.food` meets a composite input whose leaves are nested; the probe covered the goldens and samples only (F4). Detection: the goldens of S1771–S1773 and the variant `empty` with the JSON IR on every input.
- **R8** The machine's `$OZ` is an old cmake build (F22): a standing goal run here may pass or fail for the old program. Mitigation: the plan goals use the plain build; the standing goals are judged in CI (P4-2).

### Records

- C1 line: scripts/layer-exceptions.txt | dir | core/src/fields.def | estimate_fields.def | P3-2
- C1 line: scripts/layer-exceptions.txt | dir | core/src/lang_items.def | estimate_items.def | P3-3
- C1 line: scripts/layer-exceptions.txt | dir | core/src/defcheck.c | estimate.h | P3-2
- C1 line: scripts/layer-exceptions.txt | dir | core/src/defcheck.c | ozni_estimate_check_heating | P3-2
- C1 line: core/src/removed.def | OZNI_REMOVED(PROPS_HEATING, FIELD, "ingredient.props", "props.heating", "estimates") | P1-3
- C1 line: core/src/removed.def | OZNI_REMOVED(PROPS_HARDNESS, FIELD, "ingredient.props", "props.hardness", "estimates") | P1-3
- C1 line: core/src/removed.def | OZNI_REMOVED(HEATING_CALL, CALL, "expression", "heating()", "until:") | P1-3
- C1 line: core/src/defcheck.c | FIELD_HEATING, | P3-2
- C1 line: core/src/defcheck.c | bool holds = sort == FIELD_SECTION || sort == FIELD_PARTS || sort == FIELD_HEATING || sort == FIELD_ENTRIES || | P3-2
- C1 line: core/src/defcheck.c | } else if (sort == FIELD_HEATING) { | P3-2
- C1 line: core/src/defcheck.c | ozni_estimate_check_heating(k, c, row->inside); | P3-2
- C1 line: core/src/parse.c | if (n->kind == OZNI_N_Name && n->text != 0 && w.len == 7 && memcmp(w.p, "heating", 7) == 0) { | P2-3
- C1 line: core/src/parse.c | ozni_removed_row row = ozni_removed_get(OZNI_RM_HEATING_CALL); | P2-3
- C1 line: core/src/resolve.c | "kitchen", "heating"}; | P2-2
- Until index: types\[r->first\]
- P0-2 facts retaken: F23–F28; amended: the table of E1 (X4, X5 and the include of `estimate.h` were not predicted; Y4 does not exist), D277 (the user's decision of 2026-12-07 on commits, pushes and tags), D290 and S1812 (the categories `SCH` and `MAC` without `SCH012`), P1-3, P2-3, P3-2.
- P0-2 record: 943e7133
- P1-1: compare: 1869 contexts, 54136 runs, 0 differ, 0 allowed, 0 stale (`d76f957e`).
- Mutation check: `test-compare-outputs.sh` `changed-any-context` — S1764, keep the rule that only contexts with `--max-` or `--fail-alloc-at` may be listed (the checker at the parent of `d76f957e`): `changed-any-context` and its status failed. Restored: pass
- Mutation check: `test-compare-outputs.sh` `changed-star-allowed` — S1822, read `*` as a context name (no match by path alone): `changed-star-allowed` and its status failed. Restored: pass
- Mutation check: `test-compare-outputs.sh` `estimates-dir` — S1770, ignore `--estimates`: `estimates-dir` failed. Restored: pass
- Variants at er-start: empty 6, scaled 0, blanked 15
- Schedule codes: MAC001, SCH003, SCH005, SCH006, SCH007, SCH008, SCH009, SCH010, SCH011
- P1-2 record: on the goldens, the baseline program (`er-start`) against the variant `empty` differs on 6 inputs (K1: `until/list-time`, `until/list-time-and-until`, the JSON IR; K4: `estimates/expect-off` `NAM018`, the `NAM006` of `estimates/extend-other-field`, `extend-override`, `extend-replace-whole`), against `scaled` on none; `--blank-input` differs on 15 (K5: the 10 inputs of F7, the 2 `NAM004`, and the 3 `NAM006` of K4) and skips none. The plain comparison with the plain build of `HEAD` gives `layer: 1247 inputs, 0 differ`. Two cases were added beyond the plan's list: a step whose `ASM010` an `@allow` hides loses its time in a variant and gets `SCH012` with no `ASM010` to match (`estimates/line-allowed`), so the comparison allows as many `SCH012` as the steps the JSON IR marks `timeUnknown` on one side only (`variant-hidden-estimate`); and `package estimates {` at the top level is a name, not a section (`estimates/package-name-reserved`, `blank-top-level`). The samples part needs pyyaml, which this machine lacks (F11); it runs in CI.
- Mutation check: `test-check-estimates-layer.sh` `variant-time-only` — S1807, compare the EST diagnostics too: `variant-time-only`, `variant-asm-to-sch`, `variant-sch-elsewhere` failed. Restored: pass
- Mutation check: `test-check-estimates-layer.sh` `make-variants` — S1808, leave one ingredient in `empty`: `make-variants` failed. Restored: pass
- Mutation check: `test-check-estimates-layer.sh` `blank-keeps-positions` — S1809, blank the line ends too: `blank-keeps-positions` failed. Restored: pass
- Mutation check: `test-check-estimates-layer.sh` `blank-syntax-skipped` — S1820, never skip: `blank-syntax-skipped`, `blank-annotation-skipped` failed. Restored: pass
- Mutation check: `test-check-estimates-layer.sh` `blank-empty-input` — S1810, pass with 0 inputs: `blank-empty-input` failed. Restored: pass
- Mutation check: `test-check-estimates-layer.sh` `schedule-from-layers` — S1812, keep the handwritten set: `schedule-from-layers`, `schedule-not-from-other-layers`, `schedule-empty`, `schedule-printed` failed. Restored: pass
- Mutation check: `test-check-estimates-separate.sh` `removed-def-skipped` — S1781, read `core/src/removed.def` (the checker at the parent of the change): `removed-def-skipped` failed. Restored: pass
- P1-4 gate: `G-ER-SAME` compare: 1869 contexts, 54136 runs, 0 differ, 0 allowed, 0 stale; `G-ER-SURFACE` pass; `G-ER-TEST-FIRST` gives `test-first: 15 commits, 4 checkers, 1` with the one line `never changed: scripts/check-layers.py`, which P1-4 allows; `scripts/goals.sh --lint` exits 0.
- Prediction corrected: S1772, S1773, the path set `JSON-IR` lacked `render`: the comparison of P2-1 on the working tree found `render` different for `until/food-first-below` and `until/food-data-later`, because the renderer is given the JSON IR, which holds `until.food`; `composite/effect-raise` does not render (`NAM009`, F4), so its lines stay as predicted. The set now includes `render` for a context that renders.
- Changed output: tests/golden/composite/effect-raise.ozen | check.emit-ir | S1775 the food of until: is the first leaf below the target
- Changed output: tests/golden/composite/effect-raise.ozen | check.emit-all | S1775 the food of until: is the first leaf below the target
- Changed output: tests/golden/composite/effect-raise.ozen | check.mask-bindings | S1775 the food of until: is the first leaf below the target
- Changed output: tests/golden/composite/effect-raise.ozen | check.mask-bindings-types | S1775 the food of until: is the first leaf below the target
- Changed output: tests/golden/composite/effect-raise.ozen | check.mask-golden-json | S1775 the food of until: is the first leaf below the target
- Changed output: tests/golden/composite/effect-raise.ozen | check.json.estimates-off | S1775 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-first-below.ozen | check.emit-ir | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-first-below.ozen | check.emit-all | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-first-below.ozen | check.mask-bindings | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-first-below.ozen | check.mask-bindings-types | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-first-below.ozen | check.mask-golden-json | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-first-below.ozen | check.json.estimates-off | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | check.emit-ir | S1773 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | check.emit-all | S1773 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | check.mask-bindings | S1773 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | check.mask-bindings-types | S1773 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | check.mask-golden-json | S1773 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | check.json.estimates-off | S1773 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-first-below.ozen | render | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | render | S1773 the food of until: does not depend on the data
- Changed output: tests/golden/until/food-first-below.ozen | as-written: check --format json --emit ir | S1772 the food of until: is the first leaf below the target
- Changed output: tests/golden/until/food-data-later.ozen | as-written: check --format json --emit ir | S1773 the food of until: does not depend on the data
- Changed output: tests/golden/until/food-data-later.ozen | as-written: check --format json --emit ir --estimates off | S1773 the food of until: does not depend on the data
- Mutation check: `until/food-first-below` — S1771, keep the first component (`apply_until` sets `until_food` to the first component): `until/food-first-below` and `until/list-time-and-until` failed. Restored: pass
- Mutation check: `until/food-first-below` — S1772, choose the first leaf with the axis, below the target or not: `until/food-first-below` failed. Restored: pass
- Mutation check: `until/food-data-later` — S1773, use the analysis's index again (the program of `er-start`): `until/food-data-later` and `until/food-first-below` failed (their red commit `00189532`). Restored: pass
- Mutation check: `G-ER-PLACE` — S1776, read the index in the output (`er-start`): the index part of `G-ER-PLACE` finds `types\[r->first\]` in `core/src/ir_out.c` at `er-start` and nowhere outside the analysis at `fbd7fda0`. Restored: pass
- Plan amended at P2-2: a `SYN018` stops the check of its whole file (the parser fails), so the recipe `ownAction` of `removed/heating-bare` would hide the `NAM001` of `bare`; S1823 moves to a golden of its own, `removed/heating-own-action`, which pins today's `SYN018` (§4.4, §4.10, §5.2 `G-ER-NEW-GOLDENS`, §5.3, P2-2).
- Prediction corrected: S1777, the path set `DIAG` kept `build` and `build.sarif` for an input with several recipes and no entry: the comparison of P2-2 on the working tree found both stale for `removed/heating-bare` (two recipes), because `build` stops on "no entry" before it checks, as for an input with no recipe (F19). The set now leaves them out for such an input.
- Changed output: tests/golden/removed/heating-bare.ozen | check | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.json | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.sarif | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-ir | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-schedule | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-steps | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-signatures | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-definitions | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-types | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-record | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.emit-all | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.mask-bindings | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.mask-bindings-types | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.mask-golden-json | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.text.emit-schedule | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.text.emit-steps | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.estimates-on | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.estimates-off | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.json.estimates-off | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.record | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.record.json | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.strict | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.strict.json | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | check.fixes | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.steps | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.requires | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.ir | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.schedule | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.schedule.json | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.schedule.estimates-on | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.schedule.estimates-off | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.ir.estimates-off | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.record | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.definitions | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | debug.entry | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | render | S1777 a bare heating is an ordinary name, undefined here
- Changed output: tests/golden/removed/heating-bare.ozen | as-written: check | S1777 a bare heating is an ordinary name, undefined here
- Mutation check: `removed/heating-bare` — S1777, keep `heating` in the built-in names: `removed/heating-bare` failed. Restored: pass
- Mutation check: `removed/heating-bare` — S1778, report every name `heating` (made a reserved word in `lex.c`, so `let heating` is refused): `removed/heating-bare` failed. Restored: pass
- Mutation check: `removed/heating-own-action` — S1823, skip `SYN018` (the call of `diag_at` in `removed_call` dropped): `removed/heating-own-action` and `removed/heating-forms` failed. Restored: pass
- P2-1: compare: 1871 contexts, 54221 runs, 0 differ, 23 allowed, 0 stale (on the tree of `fbd7fda0`). P2-2: compare: 1873 contexts, 54305 runs, 0 differ, 83 allowed, 0 stale. P2-3: no output changes (no `- Changed output:` line in `7b1ab094`).
- P2-4 gate: `G-ER-SAME`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-ER-GOLDEN-LOCAL`, `G-ER-SURFACE` pass; `G-ER-TEST-FIRST` gives `test-first: 24 commits, 4 checkers, 1`, the one line `never changed: scripts/check-layers.py` (P3-8 changes it); `G-CORE-TABLES` and `G-CORE-ESTIMATES-SEPARATE` pass; `scripts/goals.sh --lint` exits 0.
- Paths of DIAG: every path of `CONTEXT_PATHS` of `scripts/compare-outputs.py` (`check`, `check.json`, `check.sarif`, the `check.emit-*` paths, `check.emit-all`, the three `check.mask-*`, `check.text.emit-schedule`, `check.text.emit-steps`, `check.estimates-on`, `check.estimates-off`, `check.json.estimates-off`, `check.record`, `check.record.json`, `check.strict`, `check.strict.json`, `check.fixes`, the `debug.*` paths of a context, `render`, `build`, `build.sarif`) and the context's `as-written` lines: every command of a context prints the diagnostics or the exit status (`cli/src/main.c` writes the diagnostics of the check before the output it was asked for, and the JSON writers hold them); for an input with no recipe, not `build`, `build.sarif`, `render`, `debug.entry`; for an input with several recipes and no entry, not `build`, `build.sarif`. The paths of a file (`debug.ast*`) only parse.
- Paths of JSON-IR: `check.emit-ir`, `check.emit-all`, `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json`, `check.json.estimates-off`, `render` for a context that renders, and the `as-written` lines whose arguments hold `--emit ir` or a list with `ir`.
- Prediction corrected: S1825, the path set `DEFS` lacked `render`: the comparison of P3-2 on the working tree found `render` different for every context that renders or stops on "no entry" after the check, because the output of `render` holds the definitions with the registry of the diagnostics. The set now includes `render`.
- Prediction corrected: S1783, S1788, the path set `DIAG` left out `debug.entry` for every input with no recipe: the comparison of P3-2 on the working tree found it different for the ten goldens of N2 and for `estimates/off-bad-data`, because `debug entry` prints the errors of the core's check of the definitions instead of "no entry" when there are some, and those errors are gone after the move. The set now keeps `debug.entry` for such an input.
- Changed output: * | check.emit-definitions | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: * | check.emit-all | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: * | check.mask-bindings | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: * | check.mask-bindings-types | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: * | check.mask-golden-json | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: * | debug.definitions | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: * | render | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: <global> | debug.fields | S1790 debug fields prints the rows of fields.def only, without the six rows of the estimates
- Changed output: tests/golden/estimates/definitions-section.ozen | as-written: debug definitions | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: tests/golden/api/local-not-listed.ozen | as-written: check --format json --emit definitions | S1825 the registry of the definitions gains EST003, EST004 and EST005
- Changed output: tests/golden/estimates/section-dims.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-dims.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-hardness-value.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-heating-keys.ozen | as-written: check --estimates off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/section-unknown-field.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/heating-keys.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-forms.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-sort.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/defs/fields-unknown.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-dim.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.sarif | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-signatures | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.emit-all | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.mask-bindings | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.mask-bindings-types | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.mask-golden-json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.text.emit-schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.text.emit-steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.json.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.record.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.strict | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.strict.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | check.fixes | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.steps | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.requires | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.ir | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.schedule | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.schedule.json | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.schedule.estimates-on | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.schedule.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.ir.estimates-off | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.record | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.definitions | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | debug.entry | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/silent/props-enum.ozen | as-written: check | S1783 the analysis checks the fields of the estimates section instead of the core
- Changed output: tests/golden/estimates/off-bad-data.ozen | check | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.sarif | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-ir | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-schedule | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-steps | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-signatures | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-definitions | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-types | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-record | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.emit-all | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.mask-bindings | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.mask-bindings-types | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.mask-golden-json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.text.emit-schedule | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.text.emit-steps | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.estimates-on | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.json.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.record | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.record.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.strict | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.strict.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | check.fixes | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.steps | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.requires | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.ir | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.schedule | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.schedule.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.schedule.estimates-on | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.schedule.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.ir.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.record | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.definitions | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | debug.entry | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen | as-written: check --estimates off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.sarif | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-ir | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-schedule | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-steps | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-signatures | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-definitions | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-types | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-record | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.emit-all | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.mask-bindings | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.mask-bindings-types | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.mask-golden-json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.text.emit-schedule | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.text.emit-steps | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.estimates-on | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.json.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.record | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.record.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.strict | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.strict.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | check.fixes | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.steps | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.requires | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.ir | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.schedule | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.schedule.json | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.schedule.estimates-on | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.schedule.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.ir.estimates-off | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.record | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.definitions | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | debug.entry | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | as-written: check --options today | S1788 the sections are not checked with the estimates off, and the analysis checks them with the estimates on
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.json | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.sarif | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-ir | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-schedule | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-steps | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-signatures | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-definitions | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-types | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-record | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.emit-all | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.mask-bindings | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.mask-bindings-types | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.mask-golden-json | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.text.emit-schedule | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.text.emit-steps | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.estimates-on | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.estimates-off | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.json.estimates-off | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.record | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.record.json | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.strict | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.strict.json | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | check.fixes | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.steps | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.requires | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.ir | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.schedule | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.schedule.json | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.schedule.estimates-on | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.schedule.estimates-off | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.ir.estimates-off | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.record | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.definitions | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | debug.entry | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | render | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | as-written: check | S1787 an ingredient whose section has EST003-EST005 has no data in that run
- Plan amended at P3-2: `G-ER-DEFINITIONS` wanted all seven codes `EST003`–`EST009` after the registry at every task, so it could not pass at P3-2 or P3-4, which append three and two of them; it now wants the codes appended so far, in order (one to seven). That all seven are appended stays with `G-ER-PLACE`, which compares the rows with the table of D285, and whose lines for the codes and names of later tasks are allowed in the "Done when" of P3-2, P3-3 and P3-4. `G-ER-REASONS` read the context of a line with an unquoted `echo`, so the context `*` of the `DEFS` lines became the names of the files of the folder; it now strips the blanks without the shell. `G-ER-DEFINITIONS` also counted as different the 44 goldens whose syntax error leaves no definitions in either output; two outputs without definitions are now the same.
- Mutation check: `estimates/section-dims` — S1783, the core descends into the estimates section again (`fields.def` gives it the inside `ingredient.estimates`): `estimates/section-dims`, `estimates/section-unknown-field` and `silent/props-enum` failed. Restored: pass
- Mutation check: `estimates/section-annotations` — S1824, `annotated` skips the estimates section as it skips `meta`: `estimates/section-annotations` failed. Restored: pass
- Mutation check: `estimates/section-unknown-field` — S1784, the analysis reports `NAM023` instead of `EST003`: `estimates/section-unknown-field` and `defs/fields-unknown` failed. Restored: pass
- Mutation check: `estimates/section-dims` — S1785, the analysis reports `TYP001` instead of `EST004`: `estimates/section-dims`, `estimates/section-hardness-value` and `defs/fields-sort` failed. Restored: pass
- Mutation check: `estimates/section-heating-keys` — S1786, the analysis reports `NAM001` instead of `EST005`: `estimates/section-heating-keys` and `silent/heating-keys` failed. Restored: pass
- Mutation check: `estimates/bad-data-no-estimate` — S1787, a section with a warning keeps its data: `estimates/bad-data-no-estimate` failed. Restored: pass
- Mutation check: `estimates/off-bad-data` — S1788, the driver runs the analysis's check with the estimates off: `estimates/off-bad-data` and `estimates/section-heating-keys` failed. Restored: pass
- Mutation check: `G-CORE-LAYERS`, `G-ER-PLACE`, `tests/cli/lr-debug-fields.sh` — S1789, S1790, `fields.def` includes `estimate_fields.def` again (with the sort `FIELD_HEATING` back): `layers: … 1 findings`, `bad: includes estimate_fields: core/src/fields.def`, `number of fields: got '64', want '58'`. Restored: pass
- Mutation check: `G-ER-FIELDS` — S1791, `reference/language.md` names `heatUp` again: `fields of the estimates in reference/language.md: got '1', want '0'`. Restored: pass
- Mutation check: `G-ER-DEFINITIONS` — S1793, the definitions print the members of an estimates section as empty: `definitions: 1320 inputs, 1276 differ` (the comparison of the goal run on a build of the mutated tree). Restored: `1320 inputs, 0 differ`
- Mutation check: `G-ER-DEFINITIONS`, `G-ER-PLACE` — S1825, S1826, the row of `EST004` before that of `EST003` in `diag_codes.def`: `definitions: 1320 inputs, 1276 differ`; with the names of the two rows swapped instead, `G-ER-PLACE` prints the two rows that differ from the table of D285. Restored: pass
- Mutation check: `G-ER-PLACE` — S1794, `defcheck.c` reports `EST003` for an unknown field: `bad: outside the analysis: unknownEstimatesField core/src/defcheck.c`; `G-CORE-LAYERS` passes until rule own (P3-8). Restored: pass
- Mutation check: `G-ER-DOCS` — S1816, the Japanese message of `unknownEstimatesField` copied from the English one: `messages of unknownEstimatesField: got '0', want '1'`; its row of `names.mjs` removed: `argument kinds of unknownEstimatesField: got '0', want '1'`. Restored: pass
- P3-2: compare: 1877 contexts, 54470 runs, 0 differ, 8582 allowed, 0 stale (on the tree of `4337208d`). Gate: `G-ER-SAME`, `G-ER-DEFINITIONS` (`1320 inputs, 0 differ`), `G-ER-FIELDS`, `G-ER-GOLDEN-LOCAL`, `G-CORE-LAYERS`, `G-CORE-DIAG-APPEND`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-ER-SURFACE` pass; `G-ER-PLACE` reports only `EST006`–`EST009` and the names of P3-3.
- Mutation check: `tests/cli/lr-debug-fields.sh` — S1790, `fields.def` includes `estimate_fields.def` again (the mutation of S1789): `number of fields: got '64', want '58'`. Restored: pass
- Mutation check: `G-ER-PLACE` — S1826, the names of the rows of `EST003` and `EST004` swapped in `diag_codes.def`: `G-ER-PLACE` prints the two rows that differ from the table of D285. Restored: pass
- Prediction corrected: S1830 (new), P3-3 predicted no output change: the comparison of P3-3 on the working tree found `decl/enum` different on 29 paths and `decl/menu`, `decl/recipe` on `build` and `build.sarif`, because `enum Hardness` of `decl/enum.ozen` was `NAM024 reservedName` only while `Hardness` was a row of `lang_items.def`. The core reserves the names it reads; after the move it does not read `Hardness`, which becomes an ordinary name of the package `estimates` that a definition of the project replaces (`NAM006`, as `CutStyle` of `std` in the same golden). Keeping it reserved would need the core to know a name of the analysis again, which D285 removes. Plan amended at P3-3: S1830, its row of §5.3 and of §4.10, and P3-3.
- Changed output: tests/golden/decl/enum.ozen | check | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.json | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.sarif | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.emit-ir | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.emit-schedule | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.emit-steps | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.emit-signatures | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.emit-types | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.emit-record | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.text.emit-schedule | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.text.emit-steps | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.estimates-on | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.estimates-off | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.json.estimates-off | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.record | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.record.json | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.strict | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.strict.json | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | check.fixes | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.steps | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.requires | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.ir | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.schedule | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.schedule.json | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.schedule.estimates-on | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.schedule.estimates-off | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.ir.estimates-off | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.record | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/enum.ozen | debug.entry | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/menu.ozen | build | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/menu.ozen | build.sarif | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/recipe.ozen | build | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Changed output: tests/golden/decl/recipe.ozen | build.sarif | S1830 a user's enum Hardness replaces the package's instead of being a reserved name
- Mutation check: `G-CORE-LAYERS`, `G-ER-PLACE` — S1792, `lang_items.def` includes `estimate_items.def` again: `layers: … 1 findings`, `bad: includes estimate_items: core/src/lang_items.def`. Restored: pass
- Mutation check: `G-ER-SAME` — S1830, `Hardness` reserved again (the mutation of S1792): `compare: 1877 contexts, 54470 runs, 0 differ, 8582 allowed, 33 stale`, the 33 lines of S1830. Restored: 0 stale
- P3-3: compare: 1877 contexts, 54470 runs, 0 differ, 8616 allowed, 0 stale (on the tree of `179dc280`). Gate: `G-ER-SAME`, `G-CORE-LANG-ITEMS`, `G-CORE-LAYERS`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-CORE-ESTIMATES-SEPARATE` pass; `G-ER-PLACE` reports only `EST006`–`EST009`.
- Prediction corrected: S1795, the path set `DIAG` kept `debug.entry` for an input with a recipe: the comparison of P3-4 on the working tree found it stale for `estimates/extend-override` and `estimates/extend-replace-whole`, because `debug entry` prints no diagnostic but the errors of the core's check of the definitions, and these inputs have none. The set now keeps `debug.entry` only for an input with such an error before or after, with or without a recipe.
- Changed output: tests/golden/estimates/extend-override.ozen | check | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.sarif | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-ir | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-signatures | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-definitions | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-types | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.emit-all | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.mask-bindings | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.mask-bindings-types | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.mask-golden-json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.text.emit-schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.text.emit-steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.estimates-on | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.json.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.record.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.strict | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.strict.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | check.fixes | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.requires | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.ir | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.schedule.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.schedule.estimates-on | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.schedule.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.ir.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | debug.definitions | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | render | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | build | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | build.sarif | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-override.ozen | as-written: debug ir | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.sarif | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-ir | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-signatures | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-definitions | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-types | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.emit-all | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.mask-bindings | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.mask-bindings-types | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.mask-golden-json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.text.emit-schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.text.emit-steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.estimates-on | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.json.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.record.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.strict | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.strict.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | check.fixes | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.requires | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.ir | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.schedule.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.schedule.estimates-on | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.schedule.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.ir.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.definitions | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | debug.entry | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-other-field.ozen | as-written: check | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.sarif | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-ir | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-signatures | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-definitions | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-types | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.emit-all | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.mask-bindings | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.mask-bindings-types | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.mask-golden-json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.text.emit-schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.text.emit-steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.estimates-on | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.json.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.record.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.strict | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.strict.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | check.fixes | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.steps | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.requires | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.ir | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.schedule | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.schedule.json | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.schedule.estimates-on | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.schedule.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.ir.estimates-off | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.record | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | debug.definitions | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | render | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | build | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | build.sarif | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-replace-whole.ozen | as-written: check | S1795 the analysis reports the override of the package's section as EST007, not the core as NAM006
- Changed output: tests/golden/estimates/extend-twice.ozen | check | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.sarif | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-ir | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-schedule | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-steps | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-signatures | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-definitions | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-types | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-record | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.emit-all | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.mask-bindings | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.mask-bindings-types | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.mask-golden-json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.text.emit-schedule | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.text.emit-steps | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.estimates-on | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.json.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.record | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.record.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.strict | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.strict.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | check.fixes | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.steps | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.requires | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.ir | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.schedule | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.schedule.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.schedule.estimates-on | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.schedule.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.ir.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.record | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.definitions | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | debug.entry | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/extend-twice.ozen | as-written: check | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.sarif | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-ir | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-schedule | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-steps | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-signatures | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-definitions | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-types | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-record | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.emit-all | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.mask-bindings | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.mask-bindings-types | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.mask-golden-json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.text.emit-schedule | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.text.emit-steps | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.estimates-on | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.json.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.record | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.record.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.strict | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.strict.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | check.fixes | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.steps | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.requires | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.ir | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.schedule | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.schedule.json | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.schedule.estimates-on | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.schedule.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.ir.estimates-off | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.record | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.definitions | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | debug.entry | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Changed output: tests/golden/estimates/inline-and-extend.ozen | as-written: check | S1796 the analysis reports two sections of the same origin as EST006, not the core as NAM004
- Mutation check: `estimates/extend-override` — S1795, the analysis reports `NAM006` (`localOverride`) instead of `EST007`: `estimates/extend-override`, `estimates/extend-replace-whole` and `estimates/extend-other-field` failed. Restored: pass
- Mutation check: `estimates/extend-twice` — S1796, the analysis reports `NAM004` (`duplicateDefinition`) instead of `EST006`: `estimates/extend-twice` and `estimates/inline-and-extend` failed. Restored: pass
- Mutation check: `estimates/bad-data-no-estimate` — S1787, the sections of a duplicate keep their data (`origins` does not mark them unusable): `estimates/bad-data-no-estimate` failed. Restored: pass
- Mutation check: `modules/local-overrides-import` — S1797, the core drops `NAM006` and `NAM004` everywhere: `modules/local-overrides-import` and `names/duplicate-definition` failed, `estimates/extend-override` passed. Restored: pass
- P3-4: compare: 1877 contexts, 54470 runs, 0 differ, 8774 allowed, 0 stale (on the tree of `d4b95113`). Gate: `G-ER-SAME`, `G-ER-DEFINITIONS` (`1317 inputs, 0 differ`), `G-ER-GOLDEN-LOCAL`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-CORE-LAYERS`, `G-CORE-DIAG-APPEND` pass; `G-ER-PLACE` reports only `estimatesValueRange` and `incompleteModel` (P3-6).
- Plan amended at P3-5: S1798 named the selector forms of `@expect` as a code (`ASM010`) and a name, but a code is not a selector (`@expect(ASM010)` is `NAM017`); the forms are a category (`EST`) and a name (`estimatedDuration`).
- Prediction corrected: S1798, §4.10 left out `estimates/expect-off`: the comparison of P3-5 on the working tree found `check.record`, `check.record.json` and `debug.record` different, because the runs of the record have no estimate with the estimates on, so their `@expect(estimatedDuration)` is a selector of the analysis with no data. A row for it is added.
- Changed output: tests/golden/estimates/expect-no-data.ozen | check | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.json | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.sarif | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.emit-ir | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.emit-schedule | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.emit-steps | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.emit-signatures | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.emit-types | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.emit-record | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.text.emit-schedule | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.text.emit-steps | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.estimates-on | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.record | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.record.json | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.strict | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.strict.json | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | check.fixes | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | debug.steps | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | debug.requires | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | debug.ir | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | debug.schedule | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | debug.schedule.json | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | debug.schedule.estimates-on | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | debug.record | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-no-data.ozen | as-written: check | S1798 an @expect of a selector of the analysis is not NAM018 when the estimates are on and the food has no data
- Changed output: tests/golden/estimates/expect-off.ozen | check.record | S1798 the record runs have no estimate, so the @expect of a selector of the analysis is not NAM018
- Changed output: tests/golden/estimates/expect-off.ozen | check.record.json | S1798 the record runs have no estimate, so the @expect of a selector of the analysis is not NAM018
- Changed output: tests/golden/estimates/expect-off.ozen | debug.record | S1798 the record runs have no estimate, so the @expect of a selector of the analysis is not NAM018
- Mutation check: `estimates/expect-no-data` — S1798, keep `pr->c->est.on ||` in `levels.c` (the program of its red commit `875fd6a9`): `estimates/expect-no-data` failed (`NAM018` for `@expect(EST)` and `@expect(estimatedDuration)`). Restored: pass
- Mutation check: `diag/expect-unfulfilled` — S1799, never report `NAM018`: `diag/expect-unfulfilled` failed. Restored: pass
- P3-5: compare: 1878 contexts, 54513 runs, 0 differ, 8808 allowed, 0 stale (on the tree of `7105cdec`). Gate: `G-ER-SAME`, `G-ER-GOLDEN-LOCAL`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY` pass.
- Changed output: tests/golden/estimates/definitions-section.ozen | check | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.json | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.sarif | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.emit-ir | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.emit-schedule | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.emit-steps | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.emit-signatures | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.emit-types | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.emit-record | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.text.emit-schedule | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.text.emit-steps | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.estimates-on | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.record | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.record.json | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.strict | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.strict.json | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | check.fixes | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | debug.steps | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | debug.requires | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | debug.ir | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | debug.schedule | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | debug.schedule.json | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | debug.schedule.estimates-on | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/definitions-section.ozen | debug.record | S1802 the simmer section with heatUp only is EST009 incompleteModel, and its ingredient has no data
- Changed output: tests/golden/estimates/model-incomplete.ozen | check | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.json | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.sarif | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.emit-ir | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.emit-schedule | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.emit-steps | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.emit-signatures | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.emit-types | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.emit-record | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.text.emit-schedule | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.text.emit-steps | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.estimates-on | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.estimates-off | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.json.estimates-off | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.record | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.record.json | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.strict | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.strict.json | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | check.fixes | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.steps | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.requires | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.ir | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.schedule | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.schedule.json | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.schedule.estimates-on | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.schedule.estimates-off | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.ir.estimates-off | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.record | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | debug.entry | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/model-incomplete.ozen | as-written: check | S1802 a method section with one or two of heatUp, at and soften is EST009 incompleteModel, and a field with EST004 counts as written
- Changed output: tests/golden/estimates/value-zero-at.ozen | check | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.json | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.sarif | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.emit-ir | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.emit-schedule | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.emit-steps | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.emit-signatures | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.emit-types | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.emit-record | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.text.emit-schedule | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.text.emit-steps | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.estimates-on | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.record | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.record.json | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.strict | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.strict.json | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | check.fixes | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | debug.steps | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | debug.requires | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | debug.ir | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | debug.schedule | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | debug.schedule.json | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | debug.schedule.estimates-on | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | debug.record | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-at.ozen | as-written: check | S1801 an at whose lower end is not above 0 mm is EST008 estimatesValueRange, and the until: of that food is SCH012
- Changed output: tests/golden/estimates/value-zero-done.ozen | check | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.json | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.sarif | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.emit-ir | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.emit-schedule | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.emit-steps | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.emit-signatures | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.emit-types | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.emit-record | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.text.emit-schedule | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.text.emit-steps | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.estimates-on | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.record | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.record.json | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.strict | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.strict.json | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | check.fixes | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | debug.steps | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | debug.requires | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | debug.ir | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | debug.schedule | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | debug.schedule.json | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | debug.schedule.estimates-on | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | debug.record | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Changed output: tests/golden/estimates/value-zero-done.ozen | as-written: check | S1800 a time whose lower end is not above 0 s is EST008 estimatesValueRange, and done: 0 min gives no estimate of 0 s
- Plan amended at P3-6: the row of `estimates/value-zero-at`, `estimates/value-zero-done` and `estimates/model-incomplete` in §4.10 named its S items as the range `S1800–S1805`, which `G-ER-REASONS` reads as two items; it now lists them one by one.
- Mutation check: `estimates/value-zero-done` — S1800, the analysis checks `at` only: `estimates/value-zero-done` failed. Restored: pass
- Mutation check: `estimates/value-zero-at` — S1801, the analysis checks the times only: `estimates/value-zero-at` failed. Restored: pass
- Mutation check: `estimates/model-incomplete` — S1802, `EST009` names the last missing field: `estimates/model-incomplete` and `defs/fields-forms` failed. Restored: pass
- Mutation check: `estimates/model-incomplete` — S1827, a field with `EST004` counts as missing: `estimates/model-incomplete`, `defs/fields-forms` and `silent/props-dim` failed. Restored: pass
- Mutation check: `estimates/model-incomplete` — S1803, `EST009` for a section with stage fields only: `estimates/model-incomplete` and `estimates/value-zero-done` failed. Restored: pass
- Mutation check: `estimates/value-zero-at` — S1804, the section with `at: 0 mm` gives no data without `EST008`: `estimates/value-zero-at` failed. Restored: pass
- Mutation check: `estimates/value-zero-done` — S1805, the stage fields are not checked, so `done: 0 min` estimates 0 s: `estimates/value-zero-done` failed. Restored: pass
- Mutation check: `estimates/bad-data-no-estimate` — S1787, a section with `EST008` or `EST009` keeps its data: `estimates/bad-data-no-estimate` (its recipes `valueRange` and `incompleteModel` get `ASM010`) and `estimates/value-zero-done` failed. The first draft of the two recipes used `at: 0 mm` and a model with no stage field, which give no estimate with the data used or not; the red commit `36112180` uses `heatUp: 0 s` and a partial model with `done: 5 min` instead. Restored: pass
- Mutation check: `G-ER-STD-CHECK` — S1806, the analysis reports a warning on the bundled package (the mutation of S1803, which reports the sections of stage fields of `Egg`): `debug std-check` gives `result ok errors=0 warnings=6 infos=0`, not the 0 warnings of `bundled package`. Restored: pass
- Mutation check: `G-ER-STD-CHECK` — S1828, `debug std-check` skips the package (the call in `check.c` dropped): the `broken` program reports 0 `EST008` and `warnings=0`. Restored: pass
- Mutation check: `G-ER-PLACE` — S1826, the names of the rows of `EST008` and `EST009` swapped in `diag_codes.def`: `G-ER-PLACE` prints the two rows that differ from the table of D285. Restored: pass
- Mutation check: `G-ER-PLACE` — S1794, `defcheck.c` names `OZNI_D_EST_estimatesValueRange`: `bad: outside the analysis: estimatesValueRange core/src/defcheck.c`. Restored: pass
- P3-6: compare: 1881 contexts, 54639 runs, 0 differ, 8931 allowed, 0 stale (on the tree of `cb3d75ed`). `debug std-check` of the bundled package reports no diagnostic. Gate: `G-ER-SAME`, `G-ER-STD-CHECK`, `G-ER-PLACE`, `G-ER-DEFINITIONS`, `G-ER-GOLDEN-LOCAL`, `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-CORE-LAYERS`, `G-CORE-DIAG-APPEND` pass; `G-ER-DOCS` reports only the food of `until:` in `reference/language.md` (P4-1).
- Mutation check: `G-API-ESTIMATES-LAYER` — S1813, the lines of the variant `empty` and of the blanked inputs run with the programs of `er-start` (the holes open): `layer: 1258 inputs, 7 differ` and `layer: 1258 inputs, 18 differ, 1 skipped`, so a goal that dropped them would miss the holes. Restored (the programs of `d5b426aa`): 0 differ for both
- P3-7: `G-ER-LAYER-LOCAL` passes (`plain`, `empty`, `scaled`: `layer: 1258 inputs, 0 differ`; blanked: `layer: 1258 inputs, 0 differ, 1 skipped`); `bash -n scripts/goals.sh` exits 0 and the body of `goal_G_API_ESTIMATES_LAYER` has one `need gcc`. `scripts/goals.sh --local G-API-ESTIMATES-LAYER` with a plain build as `$OZ` passes its goldens part (8 checks) and stops at `need: yaml missing` for the samples, which run in CI (P4-2).
- Plan amended at P3-8: the plan goals commit `9cbdf169` also added `tests/golden/estimates/expect-no-data.ozen`, which was staged for the red commit `875fd6a9` that followed; both were pushed, so `G-ER-TEST-FIRST` accepts that one file in that one commit (the red commit holds its expected output, and the golden was red until `7105cdec`).
- Mutation check: `G-ER-C1-END` — S1762, a `C1` line left in `scripts/layer-exceptions.txt`: `C1 lines in scripts/layer-exceptions.txt: got '1', want '0'`, and `G-CORE-LAYERS` reports it as malformed. Restored: pass
- Mutation check: `plan-c1-malformed` — S1763, the checkers accept `C1` (their state at `e7b3b792`, the parent of `a59bb93c`): `test-check-layers.sh` `plan-c1-malformed` and `test-check-estimates-separate.sh` `plan-c1-malformed` failed. Restored: pass
- Mutation check: `own-est-outside` — S1821, no rule own (the parent `e7b3b792`): `own-est-outside` and `own-code-outside` failed; on the tree of `a59bb93c` with `OZNI_D_EST_estimatesValueRange` named in `core/src/defcheck.c`, `scripts/check-layers.py` reports `own	core/src/defcheck.c	OZNI_D_EST_estimatesValueRange` and `1 findings`. Restored: pass
- P3-8 gate: `scripts/goals.sh --lint` exits 0; `G-ER-SAME`, `G-ER-SURFACE`, `G-ER-TEST-FIRST` (after the amendment of P3-8, `test-first: … 0`), `G-ER-REASONS`, `G-ER-GOLDEN-ONLY`, `G-ER-GOLDEN-LOCAL`, `G-ER-C1-END`, `G-ER-NEW-GOLDENS`, `G-ER-DEFINITIONS`, `G-ER-LAYER-LOCAL`, `G-ER-STD-CHECK`, `G-ER-FIELDS` pass.
- P4-1: `G-ER-DOCS` passes (24 checks); `scripts/goals.sh --lint` exits 0; `G-DOCS-REFERENCE` passes with `--local` and a plain build.
- P4-2, first CI runs (`ci.yml` push and `workflow_dispatch` on `09ee754c`, and the push runs since `1ad4a660`): four goals failed; the fourth, `G-REPO-SELFTESTS`, was missed here and is recorded in the entry "P4-2, `G-REPO-SELFTESTS`" below. `G-CORE-PURE`: `estimate_check.c` called `strcmp`, which the core may not link (fixed in `6f91e85f` with `ozni_strcmp`). `G-CORE-UNIT` `std_check_other_std`: the test pinned the core's `NAM023` and `TYP001` for the estimates section of its own std, which nothing checked after P3-2 (fixed in `43bb3b83`: `debug std-check` runs the analysis's checks on every std module, std as well as the estimates package; the test expects `EST003`, `EST004`, `EST009`). `G-REND-TESTS` `until-text`: with D282, `simmer([water, beaten], until: doneness >= par)` follows the water, so the sentence said the water becomes soft-cooked; the probe of F4 read the goldens and the samples but not the inputs of the renderer tests. The user's answer (2026-12-08): write the egg first in that input and name the test after the rule of D282, and record the sentence for a mixture whose first leaf below the stage is a liquid as a known limitation for a later plan (done in the commit after `43bb3b83`).
- Known limitation: the renderer names the food of `until:` from `until.food`, so a mixture written with water before the food it cooks says that the water reaches the stage; a later plan may let the language skip such leaves.
- Plan amended at P4-3: the coverage audit found that `G-ER-DOCS` read no line of `reference/language.md` (its range started at `estimates. section`, while the text says "The section `estimates`") and that `G-ER-GOLDEN-LOCAL` took a parent that failed to build as red; the range is corrected, the goal wants `EST006` and `EST007` in `reference/language.md`, and the golden check reports a failed build and wants at least one golden checked. It also found that S1798's "only" was not implemented (`@expect(ASM)` matched `ASM010` and was never `NAM018`) and that no golden had `EST004` for the forms value/section or a project's broken section over the package's; the goldens `estimates/expect-mixed` and `estimates/section-forms` are added to §4.10 and §5.3.
- Changed output: tests/golden/estimates/expect-mixed.ozen | check.estimates-off | S1798 an @expect of a category of the analysis and the check is NAM018 when unmet, with the estimates off as with them on
- Changed output: tests/golden/estimates/expect-mixed.ozen | check.json.estimates-off | S1798 an @expect of a category of the analysis and the check is NAM018 when unmet, with the estimates off as with them on
- Changed output: tests/golden/estimates/expect-mixed.ozen | debug.schedule.estimates-off | S1798 an @expect of a category of the analysis and the check is NAM018 when unmet, with the estimates off as with them on
- Changed output: tests/golden/estimates/expect-mixed.ozen | debug.ir.estimates-off | S1798 an @expect of a category of the analysis and the check is NAM018 when unmet, with the estimates off as with them on
- Changed output: tests/golden/estimates/expect-mixed.ozen | as-written: check --estimates off | S1798 an @expect of a category of the analysis and the check is NAM018 when unmet, with the estimates off as with them on
- Changed output: tests/golden/estimates/section-forms.ozen | check | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.json | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.sarif | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.emit-ir | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.emit-schedule | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.emit-steps | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.emit-signatures | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.emit-types | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.emit-record | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.text.emit-schedule | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.text.emit-steps | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.estimates-on | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.estimates-off | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.json.estimates-off | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.record | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.record.json | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.strict | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.strict.json | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | check.fixes | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.steps | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.requires | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.ir | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.schedule | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.schedule.json | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.schedule.estimates-on | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.schedule.estimates-off | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.ir.estimates-off | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.record | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | debug.entry | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | build | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | build.sarif | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Changed output: tests/golden/estimates/section-forms.ozen | as-written: check | S1785 a value where a section is wanted and a section where a value is wanted are EST004, not the core's errors
- Mutation check: `G-CORE-LAYERS`, `G-CORE-ESTIMATES-SEPARATE` — S1761, a line removed with its move left behind (the first C1 line of each file at `er-start`, as `C2`): `layers: … 1 stale` (`stale exception: dir core/src/fields.def estimate_fields.def`) and `separate: … 1 stale`. Restored: pass
- Mutation check: `G-ER-SAME` — S1765, a pair allowed that does not differ (`tests/golden/estimates/expect-off.ozen | check`, the comparison on `tests/golden/estimates`): `stale: tests/golden/estimates/expect-off.ozen | check` and `1 stale`. Restored: 0 stale
- Mutation check: `G-ER-REASONS` — S1766, a line for a context of no row (`tests/golden/names/duplicate-definition.ozen`, in a throwaway commit): `bad: no row for tests/golden/names/duplicate-definition.ozen`. Restored: pass
- Mutation check: `G-ER-REASONS` — S1767, lines added in a commit with no change of the code (throwaway commit): `bad: … adds changed outputs without a change of the code`. Restored: pass
- Mutation check: `G-ER-GOLDEN-LOCAL` — S1768, a change committed before its golden (`EST009` names the last missing field, then `estimates/model-incomplete.out` updated in the next throwaway commit): `green at the parent: estimates/model-incomplete`. Restored: pass
- Mutation check: `G-ER-GOLDEN-LOCAL` — S1829, the same throwaway commits: the golden passes with the plain build of the parent of its commit, so the goal reports it. Restored: pass
- Mutation check: `G-ER-GOLDEN-ONLY` — S1769, a golden outside §4.10 changed (`names/duplicate-definition.out`, throwaway commit): `goldens changed outside 4.10: got 'names/duplicate-definition'`. Restored: pass
- Mutation check: `estimates/until-mixture-hull` — S1774, the estimate of `until:` from the first leaf with data only (`break` after the first in `ozni_estimate_until`): `until/list-time`, `estimates/until-mixture-hull` and `estimates/until-nested` failed. Restored: pass
- Mutation check: `removed/heating-builtin` — S1779, the row `HEATING_CALL` of `removed.def` dropped: `removed/heating-builtin`, `removed/heating-forms` and `removed/heating-own-action` failed. Restored: pass
- Mutation check: `G-CORE-ESTIMATES-SEPARATE` — S1780, a function named `heating_again` written in `parse.c`: `separate: 57 files, 1 lines, 1 not excepted`. Restored: pass
- Mutation check: `G-ER-DOCS` — S1782, `localOverride` written in `reference/estimates.md`: `old names in reference/estimates.md: got '1'`; after the amendment of P4-3, the sentence of `reference/language.md` written with `localOverride`: `old names for the estimates section in reference/language.md: got '1'` and `EST007 in reference/language.md: got '0'`. Restored: pass
- Mutation check: `G-ER-DOCS` — S1814, `EST009` left out of `reference/estimates.md`: `EST009 in reference/estimates.md: got '0'`. Restored: pass
- Mutation check: `G-ER-DOCS` — S1815, the paragraph of the food of `until:` deleted from `reference/language.md`: `the food of until: in reference/language.md: got '0'`. Restored: pass
- Mutation check: `G-ER-SURFACE` — S1817, a line added to `estimates/ingredients.ozen` (throwaway commit): `changed: estimates/ingredients.ozen`. Restored: pass
- Mutation check: `G-ER-TEST-FIRST` — S1818, `scripts/check-layers.py` changed with no self-test change before (throwaway commit): `… changes scripts/check-layers.py with no self-test change before`. Restored: pass
- Mutation check: `G-ER-TEST-FIRST` — S1819, `scripts/check-estimates-separate.py` changed in a `Plan goals:` commit (throwaway commit): `plan goals commit … changes other files`. Restored: pass
- Mutation check: `estimates/expect-mixed` — S1798, a selector that matches a diagnostic of the analysis is enough (the program of its red commit `cefbd259`): `estimates/expect-mixed` failed (no `NAM018` for `@expect(ASM)`). Restored: pass
- Mutation check: `estimates/section-forms` — S1785, a section where a value is wanted goes to the heating check instead of `EST004`: `estimates/section-forms` failed. Restored: pass
- Mutation check: `estimates/section-forms` — S1787, the package's section is used when the project's that replaces it has `EST008` (the flag `shadowed` ignored in `ozni_project_estimates`): `estimates/section-forms` failed. Restored: pass
- Mutation check: `scripts/test-check-estimates-layer.sh` — S1809, `--blank-input` compares the diagnostics only (`or ir_difference(ir, ir2)` dropped): `blank-ir-differs` failed (`80 cases, 1 failed`). Restored: pass
- Coverage audit: 6 findings, 6 taken (2026-12-08, an independent subagent on the plan, the checkers, their self-tests and the new goldens): `G-ER-DOCS` read no line of `reference/language.md` (range corrected, `EST006` and `EST007` wanted); "only" of S1798 was not implemented (`levels.c`, golden `estimates/expect-mixed`); no golden had `EST004` for the forms value/section (golden `estimates/section-forms`); `--blank-input` had no self-test of the JSON IR (case `blank-ir-differs`); `G-ER-GOLDEN-LOCAL` took a parent that did not build as red (it now reports it and wants a golden checked); no golden had a broken section of the project over the package's (`estimates/section-forms`). The §8 items were judged again with no change.
- P4-2, `G-REPO-SELFTESTS` (failed on `09ee754c` with the three goals above, and again on `6ab21667`): `scripts/test-goals.sh` failed; the goal wants cmake and ctest for all its self-tests, so it runs only in CI, although `scripts/test-goals.sh` itself needs no cmake and was not run by hand at the gates. Two fixtures had not followed this plan: `separate-pass` listed a `C1` line, which the checker no longer accepts after P3-8, and `layer-selftest-fails` gave the goal rewritten in P3-7 no plain builds and no variants (fixed in `05d87975`; the fixture now fakes `scripts/build-plain.sh` and the checker, and the goal passes with 13 checks while the self-test of its checker fails). The user's answer (2026-12-08): push the fix and go on.
- Plan amended at P4-4: the structure review r5 (N-1, from another session) found that a project's `nominalCutSize` with a mass, a negative or a zero size gave only `NAM006` and changed the estimates; the user decided (2026-12-08) to check the values in this plan: D293, S1831, S1832, the code `EST010` (D285), the goldens `estimates/cut-size-values` and `estimates/cut-size-not-record` (§4.10, §5.3), and `G-ER-NEW-GOLDENS`, `G-ER-DEFINITIONS`, `G-ER-PLACE` and `G-ER-DOCS` take the eighth code.
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.json | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.sarif | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.emit-ir | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.emit-schedule | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.emit-steps | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.emit-signatures | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.emit-types | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.emit-record | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.text.emit-schedule | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.text.emit-steps | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.estimates-on | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.estimates-off | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.json.estimates-off | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.record | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.record.json | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.strict | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.strict.json | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | check.fixes | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.steps | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.requires | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.ir | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.schedule | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.schedule.json | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.schedule.estimates-on | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.schedule.estimates-off | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.ir.estimates-off | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.record | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | debug.entry | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | build | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | build.sarif | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | as-written: check | S1831 a project's nominalCutSize that is not a record is EST010 and gives no nominal size, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.json | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.sarif | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.emit-ir | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.emit-schedule | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.emit-steps | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.emit-signatures | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.emit-types | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.emit-record | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.text.emit-schedule | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.text.emit-steps | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.estimates-on | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.estimates-off | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.json.estimates-off | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.record | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.record.json | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.strict | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.strict.json | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | check.fixes | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.steps | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.requires | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.ir | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.schedule | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.schedule.json | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.schedule.estimates-on | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.schedule.estimates-off | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.ir.estimates-off | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.record | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | debug.entry | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | as-written: check | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Changed output: tests/golden/estimates/cut-size-values.ozen | as-written: check --estimates off | S1831 the values of a project's nominalCutSize that are not lengths above 0 are EST010 and give the time of an unlisted style, where er-start gave NAM024
- Mutation check: `estimates/cut-size-values` — S1831, an entry of `nominalCutSize` that is not a length above 0 is not reported (the report in `cut_size` dropped): `estimates/cut-size-values` failed. Restored: pass
- Mutation check: `estimates/cut-size-values` — S1831, every entry is reported, the positive `dice: 1 mm` too: `estimates/cut-size-values` failed. Restored: pass
- Mutation check: `estimates/cut-size-not-record` — S1831, a `nominalCutSize` that is not a record is not reported: `estimates/cut-size-not-record` failed. Restored: pass
- Mutation check: `estimates/cut-size-values` — S1832, the analysis uses a value with `EST010` (the length and sign conditions of `nominal` dropped): `estimates/cut-size-values` failed. Restored: pass
- P4-4 final gate (2026-12-09, at `eb1c726c`): `scripts/goals.sh --lint` exits 0; every goal of §5.2 passes (`G-ER-ALL`, `G-ER-C1-END`, `G-ER-COVERAGE`, `G-ER-DECISIONS`, `G-ER-DEFINITIONS`, `G-ER-DOCS`, `G-ER-FIELDS`, `G-ER-GOLDEN-LOCAL`, `G-ER-GOLDEN-ONLY`, `G-ER-LAYER-LOCAL`, `G-ER-NEW-GOLDENS`, `G-ER-PLACE`, `G-ER-REASONS`, `G-ER-RECORDS`, `G-ER-SAME`, `G-ER-STD-CHECK`, `G-ER-SURFACE`, `G-ER-TEST-FIRST`, and `G-ER-CI` with `ci.yml` push, `agents.yml` push and `ci.yml` `workflow_dispatch` successful on `eb1c726c`, which ran the standing goals of §5.1). The first run of this gate found the registry list of `api/local-not-listed` and `estimates/definitions-section` without `EST010`; the two outputs were folded into the red commit of D293 before the push.
- Changed-output lines by S item (989 in all): S1772 8, S1773 9, S1775 6, S1777 37, S1783 361, S1785 32, S1787 37, S1788 72, S1790 1, S1795 112, S1796 72, S1798 33, S1800 25, S1801 25, S1802 54, S1825 9, S1830 33, S1831 63.
- P4-5: the commit `9e35453d` (`Plan goals:`, tagged `er-end`) removes every `goal_G_ER_*` from `scripts/goals.sh`, leaves `scripts/plan-goals.txt` with its header only, drops the in-progress sentence of this plan from `.rulesync/rules/overview.md` and puts back "Every plan below has ended"; the agent files are generated. `grep -c '^goal_G_ER_' scripts/goals.sh` gives 0, `grep -c '^G-' scripts/plan-goals.txt` gives 0, `G-REPO-SETUP` passes, `grep -c 'Every plan below has ended' CLAUDE.md` gives 1, and `git tag -l er-end` prints `er-end`.
- Retired goals: 2026-12-09, 9e35453d (the 19 goals `G-ER-ALL`, `G-ER-C1-END`, `G-ER-CI`, `G-ER-COVERAGE`, `G-ER-DECISIONS`, `G-ER-DEFINITIONS`, `G-ER-DOCS`, `G-ER-FIELDS`, `G-ER-GOLDEN-LOCAL`, `G-ER-GOLDEN-ONLY`, `G-ER-LAYER-LOCAL`, `G-ER-NEW-GOLDENS`, `G-ER-PLACE`, `G-ER-REASONS`, `G-ER-RECORDS`, `G-ER-SAME`, `G-ER-STD-CHECK`, `G-ER-SURFACE`, `G-ER-TEST-FIRST`); to run one again, check out `9e35453d^`. Their lasting rules stay in the standing goals of §5.1 (`G-API-ESTIMATES-LAYER`, `G-STD-CHECK`, `G-CORE-LAYERS`, `G-CORE-ESTIMATES-SEPARATE`, `G-CORE-GOLDEN`, `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-REPO-RED-FIRST`, `G-REPO-SELFTESTS`).
