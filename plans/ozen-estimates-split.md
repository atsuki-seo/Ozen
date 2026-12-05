# Plan for moving the approximate models out of the language

- Created: 2026-12-05
- Source: none (no upstream code). The starting point is a review of the language at `60e52ad` (version 0.3.0), made on 2026-12-04 and 2026-12-05 outside this repository, which asked which rules of the language need a model of physical reality and which follow from definitions alone.
- Target: `/home/atsuki/Documents/Ozen`, `main`. The facts in §3 were read and run at `60e52ad`, with `build/core-gcc-release/ozen` (`ozen 0.3.0`). The commits up to `808a592` retire the goals of the earlier plans and change only `scripts/`, `plans/`, `ci/goals.txt`, `tests/lr/` and the agent rules, so the facts hold at `808a592`.
- Rules: `CLAUDE.md` (work on `main`, committed files in English, `G-REPO-NOREPLY` before every push, the pre-commit hook runs the lint goals, the goals of a plan are retired when it ends). Every earlier plan has ended; the lint goals of `scripts/lint.txt` and the standing goals of `scripts/goals.sh` are prerequisite goals of this plan (§5).

## 0. How to read this plan

- This plan follows the restructure plan and continues its numbers. Design decisions start at **D193** and spec items at **S1402** (the restructure plan ends at D192 and S1401).
- Every completion condition is a command whose result decides pass or fail. Checks by people are not tasks; they go to the hand-over list in §8.
- Completion conditions refer to the prerequisite goals of §5 and to the `G-ES-*` goals defined in §5. The code block in §5 holds the authoritative commands.
- Six decisions (D193–D198) were made by the user on 2026-12-05, before this plan was written, in one answer ("decide them all as recommended") to thirteen questions of the review. They are marked `[decided]`. The other seventeen (D199–D215) were decided on 2026-12-05, after the plan was written, by one answer of the user: "decide them all as recommended"; none of them was confirmed one by one.
- An independent audit of this plan (2026-12-05, before P0-1) gave 31 findings; how each was handled is at the end of §5.3.
- "Today" in §3 and in the examples means the behavior at `60e52ad`. Each example marked "today" was run with the built `ozen`.
- Each checkable claim in §4 has a spec item ID. The coverage table in §5.3 assigns each S item a test, a goal, or a hand-over in §8 with its reason.
- Words used in this plan:
  - **ledger**: what the language computes from what is written: amounts, durations and sizes in the program, values of the standard library, the effects that actions declare, and sums, ratios, unit conversions and comparisons of these. Its meaning is its definition.
  - **estimate**: a value or a judgment that needs a model of how food changes with time, size, temperature or power (heat reaching the center, softening, evaporation, whether a mixture flows). The form of the model is a choice, not a definition.
  - **the estimates**: the stage of `ozen` that computes estimates, together with its data package `estimates/`. It reads what the checking produced and changes none of it.
  - **leaf** and **composite**: as in the restructure plan (one ingredient inside a composite value; a mixture, an assembly or a choice).
  - **the diagnostics of the schedule**: `SCH003`, `SCH005`, `SCH006`, `SCH007`, `SCH008`, `SCH009`, `SCH010` and `SCH011`, which `schedule_dish` and `schedule_text` of `core/src/sema.c` report (§3, F16).

---

## 1. Purpose and scope

**Purpose**: Keep in the language only what a definition decides, and move the approximate models that the core holds today into a separate stage with its own version, data and diagnostics. After this plan, whether a program has an error does not depend on any model of cooking physics; the models still run, report warnings and estimate durations, and say which version and which data they used.

Today the core mixes the two. The values of the models sit in the standard library with provisional sources, but the forms of the models are fixed in `core/src/sema.c`:

| Model | Where today | What goes wrong |
| --- | --- | --- |
| Heating time: `heatUp × (thickness / at)² + soften` | `heating_model` (`sema.c:6165`), `until_time_of` (`:6193`), the built-in `heating()` (`:6317`, `:6395`) | `until:` without a time is an error (`TYP022`) for any ingredient without the data; the written cut size loses to a nominal size (§3, F5) |
| The order of adding hard and soft ingredients | `soft_before_hard` (`:4895`), `Hardness` | Only the values passed to one call are compared, not the leaves of a mixture; `medium` is never read; a step that does not heat is warned too (§3, F6, F22) |
| A mixture is liquid when any leaf is `Liquid` | `gather` (`:2214`), plating (`:7779`) | 10 ml of oil makes a stir-fry a liquid, and a flat plate is an error (§3, F7) |

After this plan:

```
// estimates/heating.ozen (the data package of the estimates)
extend ingredient Onion {
  estimates {
    hardness: medium
    heating {
      simmer {
        heatUp: 3..5 min @source(provisional)
        at: 10 mm
        soften: 5..10 min @source(provisional)
      }
    }
  }
}
```

```
$ ozen check soup.ozen                       # simmer(until: doneness >= done) without a time
info ASM010 estimatedDuration soup.ozen:6:13-6:52 args=["simmer", "480..900 s", "heating"]: estimated duration
estimates version=0.1.0 sources=provisional,unsourced
result ok errors=0 warnings=0 infos=1

$ ozen check --estimates off soup.ozen
warning SCH012 durationUnknown soup.ozen:6:13-6:52 args=["simmer"]: duration unknown
result ok errors=0 warnings=1 infos=0
```

### In scope

- The boundary: a new stage `core/src/estimate.c` that runs after the checking, a new diagnostic category `EST`, the invariant that turning the estimates off removes only their own output and what rests on it, and the lower level of the diagnostics of a schedule that rests on an estimated duration (D193, D201, D202, D214).
- The data package `estimates/` (embedded and loaded like `std`), the `estimates` section of an ingredient and `extend ingredient` (D195, D203, D206, D215).
- Moving the heating model, the estimate of `until:` and the built-in `heating()`; retiring `TYP022`; the written cut size (D196, D207, D210, D211).
- Moving the order of hard and soft ingredients, made leaf by leaf and for heating steps only; retiring `SCH004` (D208).
- Moving the liquid judgment of composites, made by volume; keeping `TYP014` for single liquid foods (D197, D209).
- The flag and the options field that turn the estimates off; the version and the sources in the outputs (D204, D205).
- Everything that carries these through: the renderers, the bindings' inputs, the test tools that pass flags, the checkers of the standard library, and the standing goals whose fixed lists the new files change (§3, F17–F19).
- The tests, the samples, the reference and the concept that describe these.

### Out of scope (reasons)

- **New estimates** (whether the written time reaches the declared `doneness`, evaporation, the heating up of the water, browning, cooling): they are the fifth plan of the review. This plan moves the models that exist and changes their results only where §4 says so. The field `direct` of a heating section stays in the data although nothing reads it after D210 (§10, R8).
- **Rewriting the vocabulary** (`shape` and `prep` split into new axes, effects for the actions that change no state, removing conversions, comparing value arguments in requirements): the second plan of the review. The silent pass of value arguments in requirements (found in the review) stays until then.
- **`extend action` on a name that is not an action** (accepted silently today, §3, F23) and the meaning of `local` before an `extend`: they belong to the vocabulary plan, which reworks definitions; `extend ingredient` follows whatever `extend action` does.
- **`dish` declarations**, which will let an author say that a dish is liquid: the fourth plan of the review. Between this plan and that one, a soup on a flat plate is a warning of the estimates, not an error (§10, R3).
- **The version number**: D198 raises it at the end of the third plan of the review; this plan leaves `VERSION` at `0.3.0`.
- **Publishing `v0.3.0`**: it belongs to the restructure plan, which has ended; the release waits for the user (`G-REPO-RELEASE-PUBLISHED`).
- **The vocabulary table under `spec/vocab/` and `tools/vocabcheck/`**: it describes the vocabulary as it was before the core existed, and has its own liquid and hardness rules; it is not the language. The keys of `spec/sources/search-log.yaml` that name the moved values are added beside the old ones, which the table still reads (S1428).
- **The scheduler's algorithm** (`core/src/sched.c`): only its inputs change (a duration that is not known, or estimated) and the level of the diagnostics of the schedule (D214).
- **Checks by people**: handed over in §8.

---

## 2. Design decisions

### D193. Which rules belong to the language [decided]

- **Decision:** As recommended: the language holds the ledger; whatever needs a model of change with time, size, temperature or power is an estimate. (2026-12-05, confirmed by the user)
- **Recommendation**: a rule belongs to the language when its meaning is decided by the program and the standard library alone, it gives one result for one input, and the fact it reads has one place to be written. Otherwise it is an estimate.
  - Reason: a model in the language makes the model's error a language error. The three defects of §3 (F5–F7) sit exactly where the core fixes a model's form.
- Alternative: keep the models in the language and widen their ranges. The ranges absorb uncertainty in values, not in the form of the model.

### D194. The severity of the estimates [decided]

- **Decision:** As recommended: at most a warning by default; `deny` can raise one to an error. (2026-12-05, confirmed by the user)
- **Recommendation**: an error of the language means "read as declared, it is certainly wrong". An estimate cannot say that.
- Alternative: three values with errors for "certainly wrong under the model".

### D195. Where the data of the estimates lives [decided]

- **Decision:** As recommended: in a package apart from `std`. (2026-12-05, confirmed by the user)
- **Recommendation**: the package has its own version, and the standard library holds no value that only a model reads.
- Alternative: a section inside `std`.

### D196. `until:` without a time [decided]

- **Decision:** As recommended: the schedule uses the estimate as an assumption (an `ASM` info); without the estimates the duration is not known (`SCH012`). (2026-12-05, confirmed by the user)
- **Recommendation**: the same rule as the record checks use today for a time that is not stated.
- Alternative: require a time with every `until:`.

### D197. Liquid composites in the language [decided]

- **Decision:** As recommended: the language does not judge whether a composite is liquid; a `dish` declaration (a later plan) will say so. (2026-12-05, confirmed by the user)
- **Recommendation**: whether a mixture flows depends on amounts, absorption and evaporation; a rule on the leaves alone is a model.
- Alternative: a ratio of the volumes of the leaves as the language's definition.

### D198. The version [decided]

- **Decision:** As recommended: this plan and the next two of the review make `0.4.0` together; the estimates start at `0.1.0` with a version of their own. (2026-12-05, confirmed by the user)
- **Recommendation**: the three plans change the language in one direction; one release keeps the published versions few.
- Alternative: release each plan.

### D199. Plan name, goal prefix and start tag [decided]

- **Decision:** As recommended: `plans/ozen-estimates-split.md`, the goal prefix `G-ES-`, the tag `es-start`, new goldens under `tests/golden/estimates/` (those that expect `SYN018` under `tests/golden/removed/`). (2026-12-05, confirmed by the user)
- **Recommendation**: the file `plans/ozen-estimates-split.md`, the goal prefix `G-ES-`, the start tag `es-start`, the range `ES=es-start..HEAD`, new goldens under `tests/golden/estimates/` (those that expect `SYN018` under `tests/golden/removed/`, which `G-CORE-CURRENT-SYNTAX` leaves out), new CLI tests `tests/cli/es-*.sh` and the records under `tests/es/`.
  - Reason: "estimates" is the name of the new stage (D201); `ES` is used by no plan.
- Alternative: `plans/ozen-layer-split.md`, `G-LS-`, `ls-start`. Names the boundary rather than what moves.

### D200. Where to work, when to start, and pushing [decided]

- **Decision:** As recommended: work on `main`; P0-2 starts on the user's word, on a clean tree that contains `808a592`; expected outputs are committed before the code; pushes go in batches, each asked of the user. (2026-12-05, confirmed by the user)
- **Recommendation**: work on `main`. P0-2 starts when the user says so, on a clean working tree that contains `808a592` (the commit after which every earlier plan has ended); it sets the tag `es-start`. Commits are per task or smaller; the expected outputs of a task are committed before the code that makes them pass, in commits of their own (the standing goals `G-REPO-RED-FIRST` and `G-REPO-SEPARATION`). Push in batches at the phase gates, and ask the user before each push; run `G-REPO-NOREPLY` before each push.
  - Reason: `CLAUDE.md` says work happens on `main`. The tag starts the range of `G-ES-SCOPE` and `G-ES-ACCOUNTED`, so no other work may sit between the tag and this plan's commits.
- Alternative: a branch merged into `main` at the end. Keeps `main` releasable during the work, but `CLAUDE.md` asks for `main`, and the standing goals read ranges on `main`.

### D201. The name of the stage and of its category [decided]

- **Decision:** As recommended: the stage is "the estimates", its category `EST`, its package `estimates/`, its reference `reference/estimates.md`. (2026-12-05, confirmed by the user)
- **Recommendation**: the stage is "the estimates"; its diagnostic category is `EST`; its data package is the folder `estimates/` with `package estimates`; its reference is `reference/estimates.md`.
  - Reason: "estimate" says what the stage gives (an approximate value or judgment), which is the line of D193.
- Alternative: "analysis" with the category `ANA`. Wider than what the stage does; every check is an analysis.

### D202. Where the code of the estimates lives [decided]

- **Decision:** As recommended: `core/src/estimate.c` and `core/src/estimate.h`; the check of the form of the data stays in the language. (2026-12-05, confirmed by the user)
- **Recommendation**: a new file `core/src/estimate.c` with `core/src/estimate.h`. It runs after the checking of each dish and before the schedule, reads the values, the IR and the plates, and writes only its diagnostics, the durations of `until:` steps (D196) and the `estimates` record of the output (D205). The code of `heating_model`, `until_time_of`, `eval_heating`, `cut_thickness`, `hardness_of`, `soft_before_hard`, `liquid_order` and the liquid part of plating moves there or is removed. The check of the form of the data (`core/src/defcheck.c`) stays in the language: a malformed value is an error of the program whether or not a model reads it.
  - Reason: a file of its own makes the boundary checkable with `grep` (S1402), and the restructure plan already allows moving code where a stage needs it.
- Alternative: a marked section of `sema.c`. Less moving, but nothing stops a later change from reading a model inside the checking.

### D203. How the estimates attach data to ingredients [decided]

- **Decision:** As recommended: the `estimates` section of an ingredient and `extend ingredient`; `props.heating` and `props.hardness` become `SYN018`. (2026-12-05, confirmed by the user)
- **Recommendation**: an `ingredient` may have a section `estimates { heating { ... } hardness: ... }`, whose fields take `@source` as the fields of `props` do. `extend ingredient NAME { estimates { ... } }` adds that section to an ingredient of another module, as `extend action` adds variants; a `NAME` that names no ingredient is `NAM001`. The package `estimates/` holds one `extend ingredient` for each ingredient of `std` that has data. `heating` and `hardness` inside `props` become `SYN018 removedSyntax`.
  - Reason: the data stays in the language's own syntax, so an author can give data for an own ingredient (the Taro example of the reference), and the form of the data is still checked; but the standard library holds none of it.
- Alternative: tables outside the language (for example a TSV file per model). No new syntax, but an author cannot give data for an own ingredient, and the form is checked only by the reader of the table.
- Alternative: keep the fields in `props` and let only the estimates read them. Smallest change, but it breaks D195.

### D204. Whether the estimates run by default [decided]

- **Decision:** As recommended: on by default; `--estimates off` and the options field `estimates: off` turn them off; the package is loaded either way. (2026-12-05, confirmed by the user)
- **Recommendation**: they run by default. `--estimates off` and the options field `estimates: off` turn them off; the flag replaces the field, as for the other fields. The package is loaded and checked either way; "off" skips only the stage.
  - Reason: the estimated durations of `until:` are what the samples and most authors use today; turning them off by default would leave most `until:` dishes without a schedule. Loading the package either way keeps the language's diagnostics the same in both modes (S1403).
- Alternative: off by default (opt in). The language's output is then the default output, but a sample such as `T2` loses its schedule.

### D205. How the version and the sources are shown [decided]

- **Decision:** As recommended: one `estimates` line before the result line when a diagnostic of theirs is reported, `unsourced` for a value without a source; the JSON field `estimates` and `schemaVersion` 3; the same object in SARIF. (2026-12-05, confirmed by the user)
- **Recommendation**: when the estimates are on and at least one diagnostic of theirs is reported (after `@allow` and the other levels), the text output has one line `estimates version=<v> sources=<names>` before the result line, in every command that prints a result line. `<names>` lists the `source` declarations of the package's values that were used; a used value without `@source` adds the name `unsourced`; values of `std` (densities, unit weights) are ledger values and are not listed. The result JSON always has a field `estimates` with `on`, `version` and `sources`; `schemaVersion` becomes 3. SARIF carries the same object in `runs[0].properties.estimates`.
  - Reason: a reader of a warning sees which version and which data said it, and a tool can tell an output with the estimates from one without. Listing `unsourced` keeps a value without a source visible instead of hiding it.
- Alternative: put the version into the arguments of each `EST` diagnostic. No schema change, but the arguments are for the message, and every diagnostic repeats it.

### D206. The version of the estimates [decided]

- **Decision:** As recommended: the version of `estimates/package.ozen`, starting at `0.1.0`. (2026-12-05, confirmed by the user)
- **Recommendation**: the `version` of `estimates/package.ozen`, starting at `0.1.0`, raised by hand when a model or a value changes. A goal checks that the version printed equals the file.
  - Reason: one place for the number (the same rule as `std`'s version and `VERSION`).
- Alternative: the version of `ozen`. Simpler, but a change of data then needs a release.

### D207. New and retired diagnostics [decided]

- **Decision:** As recommended: `ASM010`, `EST001` and `EST002` are appended; `SCH004` and `TYP022` are retired; `TYP014` stays for single liquid foods; the range of `ASM010` is in whole seconds rounded outward. (2026-12-05, confirmed by the user)
- **Recommendation**: append `ASM010 estimatedDuration` (info), `EST001 unevenAddition` (warning) and `EST002 liquidOnDryVessel` (warning) to the registry; retire `SCH004 softBeforeHard` and `TYP022 untilTime` (listed in `core/tests/diag-retired.txt`, never reported). `TYP014 vesselLiquid` stays for single liquid foods. The range argument of `ASM010` is in whole seconds, the lower end rounded down and the upper end rounded up; the duration of the step keeps its exact value.
  - Reason: the registry only grows (`G-CORE-DIAG-APPEND`) and names are unique, so a moved check needs a new code and a new name. An estimated duration is an assumption of the schedule, which is what `ASM` holds (D196). Whole seconds keep the message readable (today's estimate can print `4540/3..9440/3 s`, §3, F19).
- Alternative: keep `SCH004` and give it the category `EST`. Not possible without deleting a registry line.

### D208. The rule of the order of adding [decided]

- **Decision:** As recommended: steps that act on `doneness` only, leaf by leaf, `soft < medium < hard`, strictly lower, one report per step. (2026-12-05, confirmed by the user)
- **Recommendation**: in each step whose action has an effect on `doneness` and that combines values, compare the leaves: a leaf with `doneness` above `raw` and a strictly lower `hardness` than a leaf at `raw` gives `EST001`. The order is `soft < medium < hard`; a leaf without `hardness` or without the axis `doneness` is not compared. The pair reported is the first heated leaf in leaf order that has a harder raw leaf, with the first such raw leaf.
  - Reason: today a heated mixture added to a raw hard ingredient says nothing (§3, F6), `medium` (onion) is never read, and a step that only mixes is warned that its leaves "cook unevenly" (F22). The leaves are what the restructure plan made the unit of every check.
- Alternative: move today's rule unchanged (only the values passed to the call, only `soft` and `hard`, every step).

### D209. Liquid composites in the estimates [decided]

- **Decision:** As recommended: the volume rule: `L.lo ≥ R.hi` is a warning, an overlap is one step lower, an unknown volume says nothing. (2026-12-05, confirmed by the user)
- **Recommendation**: for a plated composite, compare the volume `L` of its `Liquid` leaves with the volume `R` of its other leaves, each computed from the amount and the density or the unit weight; an ingredient with `contains` is one leaf. If `L.lo ≥ R.hi` (every value of the ranges; this includes `L = R` and `R = 0`), the composite is liquid: on a vessel without `HoldsLiquid` it is `EST002`. If only `L.hi ≥ R.lo`, `EST002` is reported one step below its level (D214's rule). If a volume cannot be computed, nothing is said. The vessel checked is the one `TYP014` checks today for the same plate.
  - Reason: the volume of the free liquid against the rest is the smallest model that tells a soup from a stir-fry; it reads only amounts and densities that the ledger already has.
- Alternative: say nothing about composites until `dish` exists. No model, but a soup on a flat plate passes silently for two plans.
- Alternative: move today's rule (any `Liquid` leaf) as an estimate. Keeps the false warning of F7.

### D210. The built-in `heating()` [decided]

- **Decision:** As recommended: a call of `heating` is `SYN018` pointing to `until:`; `direct` stays in the data unread. (2026-12-05, confirmed by the user)
- **Recommendation**: a call of `heating` is `SYN018 removedSyntax` with the arguments `heating()` and `until:`; the duration that contains it is not known. The field `direct`, which only `heating()` reads (F21), stays in the data unread until a later estimate reads it.
  - Reason: the function evaluates the heating model inside the language (in `takes`); `until:` is the way to ask the estimates for a duration. No file outside the tests calls it (§3, F3).
- Alternative: `NAM001 undefined`. True, but it does not say what to write instead.

### D211. The cut size that the estimates use [decided]

- **Decision:** As recommended: the written size of the last cut, then the nominal size of its style, then the default; the flag is kept through `make`, `choose`, `split` and parts. (2026-12-05, confirmed by the user)
- **Recommendation**: the size of the last cut of the leaf, if it was written (positionally or as `size:`, even when it equals the default); otherwise the `nominalCutSize` of that cut's style, if the property has one; otherwise the parameter's default. Whether the size was written is kept with the state of the leaf through `make`, `choose`, `split` and parts, and not shown in its type. `nominalCutSize` moves to the estimates package.
  - Reason: a written value that loses to a nominal one is the defect of F5; `nominalCutSize` is read by nothing but the heating model.
- Alternative: always the size in the state, the default `3 mm` included. Simple, but a rough chop without a size is then estimated as 3 mm thick.

### D212. Changed outputs and standing goals [decided]

- **Decision:** As recommended: every changed output and test file is listed with a reason of the closed list; `scripts/check-golden-accounted.py` is restored with `--reasons`. (2026-12-05, confirmed by the user)
- **Recommendation**: every expected output of a golden of `es-start` that differs is one line of `tests/es/changed-outputs.txt` with one reason of a closed list (`estimates-line`, `estimated-duration`, `duration-unknown`, `retired-code`, `liquid-by-volume`, `uneven-addition`, `written-size`, `schema-version`, `removed-syntax`, `schedule-level`, `registry-list`, `options-field`, `input-changed`). Every other existing test file that changes (under `tests/cli/`, `core/tests/`, `tests/props/`, `renderers/test/`) is one line of `tests/es/changed-tests.txt` with a reason of the same list. The checker is `scripts/check-golden-accounted.py` and its self-test, restored from `4c39109^` (where the end of the restructure plan deleted them), with the fixed tuple of reasons replaced by an option `--reasons FILE`. A standing goal whose rule this plan changes is changed in the commit that changes the rule, and recorded in §9.
  - Reason: the tool caught mistakes in the restructure plan; restoring it costs less than writing another.
- Alternative: rewrite the expected outputs without accounting. Faster, but a regression hides among the intended changes.

### D213. Which goals outlive the plan [decided]

- **Decision:** As recommended: at P2-5 the lasting rules move to `G-API-ESTIMATES-LAYER`, `G-CORE-ESTIMATES-SEPARATE`, `G-EST-ORACLE` and the existing standing goals named above; the other `G-ES-*` goals and the records are removed. (2026-12-05, confirmed by the user)
- **Recommendation**: when the plan ends (P2-5), these lasting rules move to standing or lint goals and every other `G-ES-*` goal is removed:
  - `G-ES-LAYER` (S1403–S1405, S1407) becomes the standing goal `G-API-ESTIMATES-LAYER`, without the comparison with `tests/es/ir-at-start/`.
  - The first two checks of `G-ES-MOVED` (S1402, S1413) become the lint goal `G-CORE-ESTIMATES-SEPARATE`.
  - The embedding check of `G-ES-PACKAGE` (S1411) joins `G-CORE-STD-EMBED`; its provenance and sources checks (S1427, S1428) join `G-STD-PROVENANCE` and `G-STD-SOURCES`.
  - `G-ES-ORACLE` (S1434, S1436, S1437, S1448–S1452) becomes the standing goal `G-EST-ORACLE`.
  - The severity rule of `G-ES-DIAG` (S1406) joins `G-CORE-DIAG-REGISTRY`.
  - The checks of `G-ES-SCHEMA`, `G-ES-FORMATS`, `G-ES-REND`, `G-ES-API` and `G-ES-TOOLS` are covered by standing goals already (`G-API-SCHEMA`, `G-API-FORMATS`, `G-REND-TESTS`, `G-CORE-UNIT`, `G-REPO-SELFTESTS`).
  - `scripts/check-golden-accounted.py`, the records of `tests/es/` and `scripts/es-scope.txt` are deleted again.
  - Reason: `CLAUDE.md` asks for this at the end of every plan; these are the rules that stay true after the plan (the boundary, the invariant, the model's arithmetic), and the others compare with `es-start` or with this file.
- Alternative: decide the list at the end, as the restructure plan did. Less to decide now, but the end then needs a decision of its own.

### D214. Diagnostics of a schedule that rests on an estimated duration [decided]

- **Decision:** As recommended: each diagnostic of a schedule that uses a duration of `ASM010` is reported one step below its level. (2026-12-05, confirmed by the user)
- **Recommendation**: when the schedule of a dish or a menu uses a duration of `ASM010`, each diagnostic of that schedule is reported one step below its level: an error becomes a warning, a warning an info, and an info stays an info. The "may" result of `EST002` (D209) follows the same rule.
  - Reason: D194 and the direction of the review: no estimate decides whether a program has an error. Today the only error among them is `SCH005 capacityShortage` (the holding times of the fridge and the freezer overlap), which an estimated time can make or remove (§3, F16). One rule for every result that rests on an estimate keeps the levels simple.
- Alternative: lower errors only (`SCH005` becomes a warning; the warnings stay). `serveWithinMissed` stays a warning, but there are two rules.
- Alternative: keep the levels; S1403 then lists these codes as differences, and an estimate decides an error.

### D215. What kind of package the estimates package is [decided]

- **Decision:** As recommended: the package stands beside `std` (embedded, loaded always, its name reserved, recorded in a bundle's header, checked by `std-check`); a user's section for a covered ingredient replaces the package's with `NAM006`. (2026-12-05, confirmed by the user)
- **Recommendation**: it stands beside `std`: embedded in `ozen`, loaded for every program, the package name `estimates` reserved as `std` is, not copied into a bundle (whose header records its version beside that of `std`), and checked by `ozen debug std-check` together with `std`. A user's `estimates` section for an ingredient that the package covers replaces the package's for that ingredient, with `NAM006 localOverride` (info), as a local definition of a `std` name does today; two such sections outside the package are `NAM004`.
  - Reason: the estimates run by default (D204), so their data must be there without a declaration; replacing the data of one ingredient is how an author gives better values for their own kitchen.
- Alternative: an ordinary dependency that a project declares in its package. Explicit, but every project must declare it, and a bundle carries it.
- Alternative: no replacement: a user section for a covered ingredient is `NAM004`. Simpler, but the package's provisional values cannot be corrected per program.

---

## 3. Facts checked (2026-12-05, `60e52ad`; the code is the same at `808a592`)

### 3.1 The models in the core

- **F1** `std` holds heating data for six ingredients (`BeanSprouts`, `Cabbage`, `Carrot`, `Egg`, `Onion`, `Potato`) and `hardness` for five (`BeanSprouts` and `Cabbage` `soft`, `Onion` `medium`, `Carrot` and `Potato` `hard`); `enum Hardness { soft, medium, hard }` is at `stdlib/prelude.ozen:36` and `property nominalCutSize` at `:881`.
- **F2** The model is read only in `core/src/sema.c`: `cut_thickness` (`:6141`, the only reader of `nominalCutSize`), `heating_model` (`:6165`), `until_time_of` (`:6193`, exponent 2), `eval_heating` and the built-in `heating` (`:6317`, `:6395`, its type at `:12782`), `hardness_of` (`:4881`) and `soft_before_hard` (`:4895`). `core/src/resolve.c:903` lists `heating` among the built-in names, and `core/src/defcheck.c:727` checks the form of a `heating` section. `core/src/` uses no floating point.
- **F3** `heating(` appears in five tracked `.ozen` files, all goldens (`tests/golden/sched/heat-*.ozen`, `defs/name-builtins.ozen`, `argcheck/builtin-forms.ozen`). A `heating { }` section or a `hardness:` field appears in ten tracked `.ozen` files outside `stdlib/` (goldens under `actiondef`, `defs`, `silent`, `until`), among them `silent/heating-keys` (`NAM001` for an action name, `NAM023` for a stage key), `silent/props-dim` (`TYP001`) and `silent/props-enum` (`TYP013`).
- **F4** `until:` without a time is an error today in three cases, all outside the record checks (`apply_until`, `sema.c:5079-5096`, and the estimate at `:5128-5156`):
  - an ingredient without heating data:

    ```
    recipe plainUntil(servings: 1) {
      ingredients { tofu: 100 g }
      let warmTofu = simmer(tofu, until: doneness >= done)
    }
    ```
    gives `error TYP022 untilTime ... args=["simmer", "doneness >= done"]: until time`;
  - a vague value (`until: [any amount]`);
  - a cue (`until: fragrant`).

  With the record checks on, each is `SCH012`. `TYP022` is expected by six goldens (`cue/no-time`, `record/cue-added-off`, `record/time-unknown-off`, `record/until-no-time-off-record`, `record/until-vague-off`, `until/no-data`).
- **F5** The estimate takes, for each direct component of the step's input that is an ingredient with a heating section for the action, the value of the target stage if the section has one, and for the stage `done` only the formula; a component that is a composite has no section and is skipped, but none reaches the estimate, since the input's components are flattened first, so a mixture inside the input counts through its leaves (found by the audit of P2-3); an uncut component counts as `at` thick; the result is the hull of the components' ranges. The written size loses to `nominalCutSize`: an onion `cut(roughChop, 10 mm)` then `simmer([o, water], until: doneness >= done)` is estimated at `1920..3300 s` (30 mm: `(3..5 min) × 3² + (5..10 min)`), and `cut(dice, 10 mm)` at `480..900 s`.
- **F6** The order check compares only the values passed to one call:

  ```
  let carrots = carrot |> cut(rollCut, 20 mm)
  let leaves = cabbage |> cut(roughChop, 30 mm)
  let first = simmer(leaves, 5 min)
  let second = simmer([first, carrots, water], 10 min)
  ```
  gives `warning SCH004 softBeforeHard ... args=["Cabbage", "Carrot"]`; with `let first = simmer([leaves, water], 5 min)` and `let second = simmer([first, carrots], 10 min)` (the heated cabbage inside a mixture) it gives nothing. `SCH004` is expected by one golden (`sched/hardness-order-warn`).
- **F7** Any `Liquid` leaf makes a composite liquid:

  ```
  recipe stirFry(servings: 1) {
    ingredients { cabbage: 200 g
      oil: 10 ml }
    let pieces = cabbage |> wash |> cut(roughChop, 30 mm)
    let fried = fry([pieces, oil], 3 min)
    serve main { plate perPerson on FlatPlate { fried } }
  }
  ```
  gives `error TYP014 vesselLiquid ... args=["fried", "FlatPlate"]`. `TYP014` is expected by five goldens (`composite/assembly-traits`, `composite/convert-traits`, `composite/traits`, `vessels/liquid-vessel-order`, `vessels/soup-flat-plate`). `Cabbage` has `unitWeight` and no `density`.
- **F8** The only sample that uses `until:` is `samples/T2/oyakodon.ozen:15` (`simmer([simmered, beaten], until: doneness >= par)`), whose time comes from the heating data of `Egg`.

### 3.2 Registry, outputs and build

- **F9** The registry `core/src/diag_codes.def` ends with `ASM009 notEvaluated`; `core/tests/diag-retired.txt` lists seven codes; `G-CORE-DIAG-APPEND` fails on a deleted line; `scripts/check-diag-registry.sh:11` lists the categories `SYN NAM TYP LIN SAF KIT SCH MAC PKG ASM REC`, and the script counts as `unused` a registered code that no golden output shows (`:61-70`), so a code is registered in the task whose goldens first show it.
- **F10** Diagnostic messages are in `phrases/en.ftl` (for example `diag-soft-before-hard`, line 292) and `phrases/ja.ftl`; the settings form labels a field `x` with the phrase `field-x`; `reference/diagnostics.md` and `reference/ai-guide.md` are generated by `tools/refgen/refgen.py` (`G-DOCS-REFERENCE`).
- **F11** `schemas/result.schema.json` has `schemaVersion` `const: 2`, no field for the estimates, and an enum of record origins (`:1344-1352`) whose every value some output must show; `ozen debug record` gives an estimated `until:` step the origin `definition`.
- **F12** `std` is embedded by `core/gen/embed-std.cmake` (called from `core/CMakeLists.txt:32`) from the files that `scripts/concat-std.sh stdlib` prints; `G-CORE-STD-EMBED` compares `ozen debug embedded-std` with it. A bundle records the version of `std` in its header and keeps the user's `extend` declarations (`core/src/bundle.c:104-118`, `:475-479`); `std` is the only reserved package name (`core/src/resolve.c:219`, `:476`).
- **F13** `scripts/check-golden-accounted.py` was deleted in `4c39109` (F15).
- **F14** Standing and lint goals that read what this plan changes:
  - `G-CORE-CURRENT-SYNTAX`: no tracked `.ozen` file outside `tests/golden/removed/` and `tests/golden/silent/` gives `SYN018`.
  - `G-DOCS-REFERENCE`: every field that `ozen debug fields` prints is in `reference/language.md`; `tools/refgen/refgen.py --check`; one entry of `reference/diagnostics.md` per registry line.
  - `G-DOCS-EXAMPLES`: the examples of `reference/language.md` run.
  - `G-DOCS-STRUCTURE` (lint): the file names of `reference/` equal a fixed list.
  - `G-CORE-STD-EMBED`: compares the embedded `std` only.
  - `G-STD-PROVENANCE` and `G-STD-SOURCES`: `tools/stdcheck/provenance.py` and `sources.py` read the definitions of the modules `std.*` only and take no option.
  - `G-STD-CHECK`: `ozen debug std-check` gives `result ok errors=0 warnings=0 infos=0`.
  - `G-CORE-LANG-ITEMS` (lint): `scripts/check-lang-items.py --std stdlib` reads `stdlib/` only, and `core/src/lang_items.def` names `Hardness`, `soft`, `hard` and `nominalCutSize`.
  - `G-TYPE-SEVERITY-TABLE` (lint): `core/tests/severity-examples.txt` has rows `TYP:untilTime` and `SCH:softBeforeHard`.
  - `G-REPO-SPDX` and `G-REPO-README-LICENSE` (lint): every tracked file has an SPDX rule, and the license table of `README.md` names the folders.
  - `G-DOCS-ENGLISH`, `G-DOCS-LINKS`: read the documents of `$DOCS` (`scripts/goals.sh:42`), a fixed list.
  - `G-CLI-TESTS`: `tests/cli/lr-debug-fields.sh` wants 63 fields, each owner with at most one dot.
  - `G-REPO-RED-FIRST` and `G-REPO-SEPARATION`: a commit that adds expected outputs fails at that commit, and does not change the implementation.
  - `G-REPO-TEST-NAMES`: no one-letter binding in a test (the examples of §3 use longer names for this reason).
  - Outside the goals: `docs/concept.md` names `TYP022` (§4.4), `props { hardness/heating }` (lines 153-155) and `schemaVersion` 2 (line 1191).
- **F15** The end of the restructure plan (`3c8a654`, `4c39109`, `c07040b`, `808a592`) deleted `scripts/check-golden-accounted.py` and its self-test, and set no tag `lr-end`; `CLAUDE.md` says every plan has ended.
- **F16** The diagnostics of the schedule (§0) are reported by `schedule_dish` and `schedule_text` of `sema.c`; of them only `SCH005 capacityShortage` is an error (`:10906`, `:11465`). A menu with one dish whose duration is not known has no schedule (`tests/golden/record/schedule-menu`). `T2`'s `debug schedule` shows `SCH003`, `SCH006` and `SCH008`.
- **F17** The test tools pass only the flags they list: `scripts/run-golden.sh:79` passes `--kitchen`, `--options` and `--entry` to the JSON and SARIF runs; `scripts/check-format-same.py:14-19` (`VALUED`), `scripts/check-ir-invariant.py:19` (`PASSED_FLAGS`) and `tests/props/irprops.py:6` list the flags with values.
- **F18** Expectations and levels: `@expect(softBeforeHard)` that is not met gives `NAM018 expectUnfulfilled` (`core/src/levels.c:310`); a category in `@deny`, `--deny` or `deny:` is any three capitals that the registry has (`levels.c:75`).
- **F19** The renderers: `renderers/lib/names.mjs:133-176` (`ARG_KINDS`) lists the argument kinds of each code and names `untilTime`; `durationText` (`:97-108`) reads whole seconds, while today's `until:` estimate can print `4540/3..9440/3 s`; the settings form is built from `types.options` (`renderers/lib/settings.mjs:54`); `renderers/lib/schedule.mjs:7` (`NOTE_DIAGS`) decides which diagnostics the schedule view shows as notes. The bindings pass an options text to `recipe_build` (`bindings/`), and `bindings/inputs.txt` lists the inputs every bridge runs.
- **F20** Provenance: `G-STD-PROVENANCE` passes, so every value it counts has a source; the `hardness` values and the fields `at` have no `@source`. `spec/sources/search-log.yaml` names the heating values by keys such as `ingredients.Onion.props.heating.simmer.heatUp` (27 lines).
- **F21** The field `direct` of a heating section is read only by `heating()` (`sema.c:6238`).
- **F22** `SCH004` is reported for a step that does not heat too: `mix([cookedCabbage, carrot])` with a raw carrot gives it.
- **F23** `extend action Onion {}` (a name that is not an action) gives no diagnostic; `extend action nosuchAction {}` gives `NAM001` (`tests/golden/actiondef/extend-undefined`).

---

## 4. Behaviour spec

Each checkable claim has one item ID. "Today" is the behavior at `60e52ad`. A diagnostic is written `CODE name`; unless an item says "info" or "warning", it is an error. "Estimates on" is the default (D204).

### 4.1 The boundary (D193, D194, D201, D202, D214)

- **S1402** `core/src/sema.c` contains none of the words `heating`, `hardness`, `Hardness` and `nominalCutSize`, and `core/src/estimate.c` contains each of them.
- **S1403** For every golden input and every sample run, the text output with `--estimates off` equals the output with the estimates on after these changes to the latter: every `EST` diagnostic and every `ASM010` is removed; the `estimates` line is removed; each step that had an `ASM010` gets one `SCH012` (warning) on the same span; the diagnostics of the schedule and the schedule of each dish or menu whose schedule used such a step are removed; and the result line is counted again from what is left.
- **S1404** `ozen debug ir` of every golden input and sample run is the same with the estimates on and off, except the time of the steps that have an `ASM010`.
- **S1405** For every golden input and sample run, the number of errors and the exit status are the same with the estimates on and off.
- **S1406** Every registry line of the category `EST` has the default severity `WARNING` or `INFO`.
- **S1407** With the estimates off, no `EST` diagnostic and no `ASM010` is reported.
- **S1408** With the estimates off, an `@expect` of an `EST` code or of `ASM010` gives no `NAM018`.
- **S1409** When the schedule of a dish or a menu uses a duration of `ASM010`, each diagnostic of that schedule is reported one step below its level: `SCH005` is a warning, `SCH010` an info.
- **S1410** A diagnostic of a schedule that uses no duration of `ASM010` keeps its level.

### 4.2 The estimates package (D195, D203, D206, D215)

- **S1411** The folder `estimates/` holds `package.ozen` (`package estimates { version: "0.1.0" }`), the data files and `README.md`; `ozen debug embedded-estimates` prints what `scripts/concat-std.sh estimates` prints.
- **S1412** The package is loaded and checked with the estimates on and off; its definitions are visible in every module, as those of `std` are.
- **S1413** `stdlib/` contains no `heating` section, no `hardness` field, no `enum Hardness` and no `nominalCutSize`.
- **S1414** The package holds the values that `std` held at `es-start`, each with the same range and the same annotations (a value without `@source` stays without one): the `heating` sections of the six ingredients of F1 (with `direct`), the `hardness` of the five, `enum Hardness { soft, medium, hard }` and `property nominalCutSize`.
- **S1415** An `ingredient` accepts a section `estimates` with the fields `heating` (the form of today's `props.heating`) and `hardness` (a value of `Hardness`); a field of another name in it is `NAM023 unknownField`.
- **S1416** Inside the `heating` of an `estimates` section, a key that is not an action is `NAM001` and a key of a stage or a field that is not known is `NAM023`, as inside `props` today.
- **S1417** Inside an `estimates` section, a value of the wrong dimension is `TYP001` and a `hardness` outside `Hardness` is `TYP013`.
- **S1418** `@source` on a field of an `estimates` section is accepted (no `NAM022`).
- **S1419** `extend ingredient NAME { estimates { ... } }` gives the ingredient `NAME` of another module that section.
- **S1420** A field other than `estimates` in the body of an `extend ingredient` is `NAM023 unknownField`.
- **S1421** `extend ingredient NAME` where no ingredient is named `NAME` is `NAM001`.
- **S1422** A second `estimates` section for one ingredient outside the package (inline and by `extend`, or by two `extend`) is `NAM004 duplicateDefinition` at the one gathered second: inline sections are gathered first, then the `extend` declarations in module order.
- **S1423** An `estimates` section outside the package for an ingredient that the package covers replaces the package's section for that ingredient, with `NAM006 localOverride` (info).
- **S1424** `heating` inside `props` is `SYN018 removedSyntax` with the arguments `props.heating` and `estimates`; `hardness` inside `props` is the same with `props.hardness`.
- **S1425** `ozen debug fields` prints the lines `ingredient estimates Section`, `ingredient.estimates heating Section` and `ingredient.estimates hardness Hardness`, still prints the four fields of `ingredient.heating` (`heatUp`, `at`, `soften`, `direct`), and prints no field `heating` or `hardness` under `ingredient.props`.
- **S1426** `ozen debug definitions` lists the `estimates` section of each ingredient that has one, with each value and its source, under the module that wrote the section.
- **S1427** `tools/stdcheck/provenance.py --module estimates` counts as many values as it counted for the moved values in `std` at `es-start`, and finds 0 without source.
- **S1428** `tools/stdcheck/sources.py --module estimates` finds every provisional value of the package in `spec/sources/search-log.yaml`, whose keys name the new place (`ingredients.Onion.estimates.heating.simmer.heatUp`); each search keeps the old keys too, which the vocabulary table under `spec/vocab/` still reads (`G-VOCAB-SOURCES`).
- **S1429** `ozen debug std-check` checks `std` and the package together and gives `result ok errors=0 warnings=0 infos=0`.
- **S1430** The package name `estimates` is reserved as `std` is: a project package of that name is the error that a package named `std` gives today.
- **S1431** A bundle does not copy the package, records its version in the header beside that of `std`, and keeps the user's `extend ingredient`; unbundling and checking gives the same output as checking the sources.
- **S1432** `scripts/check-lang-items.py` reads `stdlib/` and `estimates/`, and `G-CORE-LANG-ITEMS` passes with `Hardness` and `nominalCutSize` declared in the package; the language items `soft` and `hard` are removed, since the order of `Hardness` is the order of its declaration (S1470).

### 4.3 `until:` (D196, D207)

- **S1433** A step with `until:` and a written time keeps its time, its IR and its diagnostics.
- **S1434** A step with `until:` and no time gets with the estimates on the time of today's model (F5): for each component of its input (S1435) that is an ingredient with a heating section for the action, the value of the target stage if the section has one, even when the section also has the fields of the formula, or for the stage `done` `heatUp × (thickness ÷ at)² + soften` with an uncut component counted as `at` thick; over the components, the smallest lower end and the largest upper end.
- **S1435** A mixture inside the input of the step counts through its leaves in S1434, as today: the input's components are flattened (`gather`) before the estimate, so no composite reaches it.
- **S1436** That step also gets the info `ASM010 estimatedDuration` with the arguments: the action, the range in whole seconds (`480..900 s`), `heating`.
- **S1437** A range that is not whole seconds is rounded outward in the argument, and the step keeps the exact value: an onion `cut(dice, 7 mm)` simmered until `done` gives `388..747 s` (`388.2..747 s`).
- **S1438** With the estimates off, that step has no time: `SCH012 durationUnknown` (warning) on the step, and its dish has no schedule.
- **S1439** A step with `until:` and no time whose components have no heating data is `SCH012` (warning) with the estimates on or off, and its dish has no schedule.
- **S1440** A step with `until:` on a vague value and no time is `SCH012` (warning) with the estimates on or off.
- **S1441** A step with `until:` on a cue and no time is `SCH012` (warning) with the estimates on or off.
- **S1442** `TYP022 untilTime` is never reported, and `core/tests/diag-retired.txt` lists it.
- **S1443** With the record checks on, `until:` without a time is `SCH012` and no `ASM010` is reported. This is as today for a step without data, with a vague value or with a cue; a step whose ingredient has heating data, which `es-start` estimated with the record checks on, gets `SCH012` too (§9, P0-2).
- **S1444** `TYP023 untilTarget` is reported where it is today.
- **S1445** `ozen debug record` gives the duration of a step timed by `ASM010` the origin `estimate`, and `schemas/result.schema.json` lists `estimate` among the origins.

### 4.4 The built-in `heating()` (D210)

- **S1446** A call of `heating`, wherever it is written (a call in `takes`, a call in a recipe, a call or a bare name after `|>`), is `SYN018 removedSyntax` with the arguments `heating()` and `until:`. The file is not evaluated after it, as after any error of syntax.
- **S1447** The other built-ins (`ceil`, `floor`, `min`, `max`, `len`, `volume`, `split`) behave as today.

### 4.5 The cut size of the estimate (D211)

- **S1448** The heating estimate uses the size written in the last cut: onion `cut(roughChop, 10 mm)` then `simmer(until: doneness >= done)` is `480..900 s`.
- **S1449** A written size equal to the default counts as written: `cut(roughChop, 3 mm)` is estimated as 3 mm, not 30 mm.
- **S1450** A size written as the named argument `size:` counts as written.
- **S1451** When the size is not written, the estimate uses the `nominalCutSize` of the style if the property has one (`cut(roughChop)` is estimated as 30 mm), and the parameter's default otherwise.
- **S1452** A second cut without a size after a cut with a size uses the nominal size of the second cut's style, or the default.
- **S1453** Whether the size was written is kept through `make` and `split`, and a part that is cut has the flag of its own cut. A `Choice` cannot be the input of a step (`TYP015`), so `choose` carries no size to an estimate.
- **S1454** The type, the IR and the rendered text of a cut are as today: `cut(rollCut)` is shown as `cut(rollCut, 3 mm)`.

### 4.6 Version and sources in the outputs (D205, D206)

- **S1455** With the estimates on and at least one `EST` diagnostic or `ASM010` reported after the levels, the text output of every command that prints a result line (`check`, `build`) has exactly one line `estimates version=<v> sources=<names>` just before the result line; `<v>` is the version of `estimates/package.ozen`.
- **S1456** `<names>` is the names of the `source` declarations of the values of the estimates used, the package's or a project's `estimates` section, sorted and joined with `,`; a used value without `@source` adds `unsourced`; values of `std` are not listed. An output with only `EST001` says `sources=unsourced`, and one with only `EST002` says `sources=`.
- **S1457** Without such a diagnostic (none, or all of them allowed away), or with the estimates off, the text output has no `estimates` line.
- **S1458** The result JSON has the field `estimates` with `on` (a boolean), `version` (a string) and `sources` (an array of names, empty when nothing was used), with the estimates on and off.
- **S1459** The result JSON has `schemaVersion` 3, and `schemas/result.schema.json` has `const: 3` and defines `estimates` as required.
- **S1460** The SARIF output has the same object in `runs[0].properties.estimates`.

### 4.7 Turning the estimates off (D204)

- **S1461** The estimates are on when neither the flag nor the options field is given.
- **S1462** `--estimates off` turns them off and `--estimates on` turns them on, for `check`, `build`, `bundle`, `render` and every `debug` command that evaluates.
- **S1463** The options field `estimates: off` turns them off; the flag replaces the field.
- **S1464** `type Options` of `std` has the field `estimates` of the enum `EstimatesMode { on, off }` with the default `on`.
- **S1465** Another value of the flag, or the flag without a value, is a usage error with exit status 2.
- **S1466** `ozen debug options --estimates off` prints `estimates: off`.
- **S1467** The usage text of `ozen` and `cli/README.md` list `--estimates on|off`.
- **S1468** `scripts/run-golden.sh` passes `--estimates` to the JSON and SARIF runs, and `scripts/check-format-same.py`, `scripts/check-ir-invariant.py` and `tests/props/irprops.py` know it as a flag with a value.

### 4.8 The order of adding (D207, D208)

- **S1469** A step whose action has an effect on `doneness` and that combines values, where a leaf with `doneness` above `raw` has a lower `hardness` than a leaf with `doneness` `raw`, is `EST001 unevenAddition` (warning) with the arguments: the type of the heated leaf and the type of the unheated leaf.
- **S1470** The order of `hardness` is `soft < medium < hard`, the order of the declaration of `enum Hardness`.
- **S1471** Leaves of equal `hardness` are not reported.
- **S1472** A leaf without `hardness`, or without the axis `doneness`, is compared with nothing.
- **S1473** A step whose action has no effect on `doneness` (`mix`) gets no `EST001`.
- **S1474** A step gets at most one `EST001`, for the first heated leaf in leaf order that has a harder raw leaf, with the first such raw leaf; a heated leaf without a harder raw leaf is passed over. Only the first 64 leaves of a step are compared.
- **S1475** The leaves of a composite passed to the step count, as the values passed directly do: §3 F6's second form gives `EST001 ["Cabbage", "Carrot"]`.
- **S1476** `@deny(unevenAddition)`, `deny: [unevenAddition]` in the options and `--deny unevenAddition` make `EST001` an error; `@allow(unevenAddition)` removes it.
- **S1477** `--deny EST` makes `EST001` an error, and `--deny EST` with the estimates off gives no `NAM017`.
- **S1478** `SCH004 softBeforeHard` is never reported, and `core/tests/diag-retired.txt` lists it.

### 4.9 Liquid composites (D197, D207, D209)

- **S1479** `TYP014 vesselLiquid` is reported only for a plated value that is a single food with the trait `Liquid`, on a vessel without `HoldsLiquid` or through a `vesselOrder` property as today; a composite never gets `TYP014`.
- **S1480** For a plated composite, `L` is the sum of the volumes of its `Liquid` leaves and `R` the sum of the volumes of its other leaves, each from the amount and the density (a mass) or the unit weight and the density (a count); an ingredient with `contains` is one leaf.
- **S1481** A composite with `L.lo ≥ R.hi`, plated on a vessel without `HoldsLiquid`, is `EST002 liquidOnDryVessel` (warning) with the arguments of today's `TYP014` (the item and the vessel); this includes `L = R` as single values and `R = 0`.
- **S1482** Through a `vesselOrder` property, the vessels it names are checked as in S1481, and `dryOnly: true` counts as a vessel without `HoldsLiquid`.
- **S1483** A composite with `L.hi ≥ R.lo` but `L.lo < R.hi` gives `EST002` one step below its level: an info, or a warning under `deny`.
- **S1484** When the volume of a leaf cannot be computed, the composite gets no `EST002`: §3 F7's stir-fry has no diagnostic.
- **S1508** When every value of `L` is below every value of `R`, the composite gets no `EST002`: onions fried in a little oil, and 99 ml of water with 70 g of onion (100..140 ml), on a flat plate have no diagnostic.
- **S1485** The vessels checked are those that `TYP014` checks at `es-start` for the same plate: each vessel written with `or`, so one that `KIT004` puts in place is checked too.
- **S1486** No sample run gets `EST002`.

### 4.10 The registry and the phrases (D207)

- **S1487** The registry gains these three lines after `ASM009`, in this order, and loses none: `OZNI_DIAG(ASM010, ASM, estimatedDuration, INFO)`, `OZNI_DIAG(EST001, EST, unevenAddition, WARNING)`, `OZNI_DIAG(EST002, EST, liquidOnDryVessel, WARNING)`.
- **S1488** `scripts/check-diag-registry.sh` accepts the category `EST`.
- **S1489** No golden output shows `SCH004` or `TYP022`, except the registry listing of `tests/golden/api/local-not-listed`.
- **S1490** `phrases/en.ftl` and `phrases/ja.ftl` have a message for each new code; the English messages are: `ASM010` "The time of { $arg1 } is estimated as { $arg2 } by { $arg3 }", `EST001` "{ $arg2 } is added raw after { $arg1 } is heated, so they cook unevenly", `EST002` "{ $arg1 } holds much liquid and may spill from { $arg2 }".
- **S1491** The English and the Japanese message of each new code use the same set of arguments.
- **S1492** `core/tests/severity-examples.txt` names no retired code: its row of an unknown `until:` time names `SCH:durationUnknown` `warning`, and its row of the order of adding names `EST:unevenAddition` `warning`.

### 4.11 Renderers and platforms

- **S1493** `renderers/lib/names.mjs` lists the argument kinds of `ASM010`, `EST001` and `EST002`, and no longer names `untilTime`.
- **S1494** The settings form shows the field `estimates`, labelled by the phrase `field-estimates` in `phrases/en.ftl` and `phrases/ja.ftl`.
- **S1495** The schedule view shows `ASM010` as a note, in its section of notes.
- **S1496** The Japanese HTML of `T2` shows no raw identifier and no fallback text (`G-REND-PHRASES-RENDER`).
- **S1497** `recipe_build` with the options text `estimates: off` gives no `ASM010` and gives `SCH012` for an estimated step (a unit test `api_estimates_off` in `core/tests/unit/test_api.c`).
- **S1498** `bindings/inputs.txt` lists `tests/golden/estimates/until-estimated.ozen` and `tests/golden/estimates/options-off.ozen`.

### 4.12 Documents and fixed lists

- **S1499** `reference/estimates.md` describes the stage, the three diagnostics, the flag and the field, the package, each model with its formula and its data fields, and the lower levels of D214.
- **S1500** `reference/language.md` describes the `estimates` section and `extend ingredient`; none of its examples writes `heating` or `hardness` outside an `estimates` section or calls `heating()`; its Taro example writes its data in an `estimates` section.
- **S1501** The section "Removed syntax" of `reference/language.md` names `props.heating`, `props.hardness` and `heating()`.
- **S1502** `docs/concept.md` and `docs/record-requirements.md` name neither `TYP022` nor `SCH004`, link `reference/estimates.md`, and `docs/concept.md` gives `schemaVersion` 3.
- **S1503** `estimates/README.md` says what the package holds, its version rule (D206) and where its values come from.
- **S1504** The license table of `README.md` names `estimates/` in the row of `stdlib/`, and `G-REPO-SPDX` covers `estimates/*.ozen`.
- **S1505** `$DOCS` of `scripts/goals.sh` lists `estimates/README.md`.
- **S1506** The fixed list of `G-DOCS-STRUCTURE` holds `estimates.md`.
- **S1507** `tests/cli/lr-debug-fields.sh` wants 64 fields (63 + 3 − 2).

### 4.13 Files that change

`core/src/estimate.c`, `core/src/estimate.h`, `core/src/sema.c`, `core/src/resolve.c`, `core/src/defcheck.c`, `core/src/levels.c` (lower levels), `core/src/bundle.c`, `core/src/lang_items.def`, `core/src/fields.def`, `core/src/annotations.def`, `core/src/diag_codes.def`, `core/src/rules.def`, `core/src/parse.c` and `core/grammar.ebnf` (`extend ingredient`), `core/CMakeLists.txt`, `core/gen/embed-std.cmake`, `core/tests/` (unit tests, `diag-retired.txt`, `severity-examples.txt`), `cli/src/` (the flag), `stdlib/prelude.ozen`, `estimates/`, `phrases/en.ftl`, `phrases/ja.ftl`, `schemas/result.schema.json`, `renderers/lib/`, `renderers/test/`, `bindings/inputs.txt`, `tools/refgen/`, `tools/stdcheck/`, `spec/sources/search-log.yaml` (keys only), `reference/`, `docs/concept.md`, `docs/record-requirements.md`, `cli/README.md`, `core/README.md`, `README.md` (the folder and license tables), `CONTRIBUTING.md` (where things are), `tests/golden/`, `tests/cli/`, `tests/props/irprops.py`, `tests/es/`, `samples/*/expect.yaml`, `scripts/` (the new checkers, `goals.sh`, `lint.txt`, `selftests.txt`, `red-first-exceptions.txt`, `check-diag-registry.sh`, `check-lang-items.py`, `run-golden.sh`, `check-format-same.py`, `check-ir-invariant.py`, `concat-std.sh` if needed, `check-golden-accounted.py`), `ci/goals.txt` (the goals that D213 keeps), `.rulesync/rules/overview.md` and the agent files generated from it (`CLAUDE.md`, `AGENTS.md`, `.cursor/rules/overview.mdc`, `.github/copilot-instructions.md`), and `plans/ozen-estimates-split.md`.

---

## 5. Machine-checked goals

**Prerequisite goals** (implied in every completion condition): the lint goals of `scripts/lint.txt` and the standing goals of `scripts/goals.sh` at `es-start`, as far as they run on this machine; P0-2 records which pass there. `G-REPO-RED-FIRST` and `G-REPO-SEPARATION` decide the order of the commits of every task: the expected outputs first, in commits of their own, failing; then the code. A test that passes when it is added (it pins behavior that must not change) gets a line in `scripts/red-first-exceptions.txt` naming its S item.

When a goal fails, report which goal and which check failed. A failing test is not loosened; its cause is found, and a difference from the spec is reported to the user.

- `ES=es-start..HEAD`, `PLAN_ES=plans/ozen-estimates-split.md`, `OZ=build/core-gcc-release/ozen`.
- `tests/es/` holds what P0-2 records at `es-start`: `ir-at-start/` (the `debug ir` output of every golden input and sample run), `until-at-start.txt` (each `until:` step without a time, keyed by file and span, with its estimated range), `data-at-start.txt` (each moved value with its range and annotations, and the provenance count) and `counts-at-start.txt` (the numbers of golden inputs, sample runs and estimated steps).
- P0-3 turns the code block below into `goal_G_ES_*` functions in `scripts/goals.sh`.

### 5.1 Goals

| ID | What it decides | Pass condition |
| --- | --- | --- |
| `G-ES-DECISIONS` | D193–D215 decided | decided 23, open 0, decision lines 23 |
| `G-ES-COVERAGE` | every S item has a row; every §8 item has a reason | empty diff, then 0 |
| `G-ES-PLAN-TESTS` | test names exist; one mutation record per row | `plan-tests: <n> names, 0 missing`; `mutations: <m> rows, <m> recorded` |
| `G-ES-GOLDEN` | the goldens of this plan pass | `golden: <n> passed, 0 failed, 0 timed out` for `tests/golden/estimates`, n at least the number of its names in §5.2 |
| `G-ES-LAYER` | S1403–S1405, S1407 | `layer: <n> inputs, 0 differ`, n at least the golden inputs and sample runs of `counts-at-start.txt`, and the samples alone give the sample runs of `counts-at-start.txt`; self-test ends with `0 failed` |
| `G-ES-MOVED` | S1402, S1413 | 0 matches in `core/src/sema.c`; 0 files in `stdlib/`; `core/src/estimate.c` has each of the 4 words |
| `G-ES-PACKAGE` | S1411, S1414, S1427–S1429 | embedded equals the folder; `same: <n> values, 0 differ`, n the lines of `data-at-start.txt`; provenance count equals the recorded one with 0 without source; sources 0 problems; std-check clean; the version printed equals the file |
| `G-ES-ORACLE` | S1434, S1436, S1437, S1448–S1452 | `oracle: <n> cases, 0 differ`, n at least 36; self-test ends with `0 failed` |
| `G-ES-UNTIL-SAME` | S1434 against `es-start` | `until-same: <n> same, 0 differ, <w> written-size, <c> changed inputs, <r> record checks`, n + w + c + r the steps of `until-at-start.txt` |
| `G-ES-DIAG` | S1406, S1442, S1478, S1487–S1489, S1492 | the three lines after `ASM009`; `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY` and `G-TYPE-SEVERITY-TABLE` pass; 9 retired codes; 0 golden outputs with `SCH004` or `TYP022` outside the registry listing; 0 retired names in the severity table |
| `G-ES-PHRASES` | S1490, S1491, S1494 | each new code and `field-estimates` in both phrase files; the English lines equal the spec; the same arguments in both languages |
| `G-ES-SCHEMA` | S1445, S1458, S1459, S1460 | `G-API-SCHEMA` and `G-API-SARIF` pass; `const: 3`; `estimates` required; `estimate` an origin |
| `G-ES-FORMATS` | the formats agree | `G-API-FORMATS` and `G-API-IR-INVARIANT` pass |
| `G-ES-TOOLS` | S1468 | each of the four tools and each of their three self-tests names `--estimates`; `G-REPO-SELFTESTS` passes |
| `G-ES-CLI` | the CLI cases of §5.2 | as many `tests/cli/es-*.sh` as `cli/es-` names in §5.2; `G-CLI-TESTS` passes |
| `G-ES-API` | S1497, S1498 | `api_estimates_off` in `core/tests/unit/tests.def`; `G-CORE-UNIT` passes; 2 lines in `bindings/inputs.txt` |
| `G-ES-REND` | S1493–S1496 | `G-REND-TESTS` and `G-REND-PHRASES-RENDER` pass; the names of the three codes in `names.mjs`, `untilTime` not |
| `G-ES-ACCOUNTED` | D212 | `accounted: <n> changed outputs, <n> listed`; every changed test file listed; every reason in the list; self-test ends with `0 failed` |
| `G-ES-SAMPLES` | S1486, the samples | `G-SAMPLE-CHECK` passes; every line removed from an `expect.yaml` since `es-start` is in `tests/es/changed-expect.txt`; 0 `EST002` in the samples' expectations; each sample run of an `expect.yaml` run with `ozen` prints 0 lines of `EST002` (P2-3) |
| `G-ES-FIELDS` | S1425, S1507 | the three lines printed, the four fields stay, the two gone; the count 64 in `lr-debug-fields.sh` |
| `G-ES-LANG-ITEMS` | S1432 | `G-CORE-LANG-ITEMS` passes; `check-lang-items.py` reads `estimates/` |
| `G-ES-DOCS` | S1499–S1506 | the documentation goals pass; the words of S1499; 0 old forms in examples; 3 names in "Removed syntax"; 0 retired codes in the documents; the links; the license row; `$DOCS` |
| `G-ES-SCOPE` | only the files of §4.13 change | 0 files outside `scripts/es-scope.txt` in the commits of `ES`; every line of the file starts with a path that §4.13 names |
| `G-ES-VERSION` | D198 | `VERSION` equals its content at `es-start`; `G-REPO-VERSION` passes |
| `G-ES-SELFTESTS` | new checkers have self-tests | the four checkers of this plan in `scripts/selftests.txt`; `G-REPO-SELFTESTS` passes |
| `G-ES-AUDIT` | P2-3 | at least 1 audit record in §9 |

```bash
# G-ES-DECISIONS (23, 0, 23)
grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_ES
grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_ES
grep -c '^- \*\*Decision:' $PLAN_ES

# G-ES-COVERAGE (empty, then 0)
diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_ES | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_ES | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' $PLAN_ES | grep '^- ' | grep -vc 'Reason a command cannot decide:'

# G-ES-PLAN-TESTS
scripts/check-plan-tests.sh $PLAN_ES | tail -n 1                  # plan-tests: <n> names, 0 missing
scripts/check-plan-tests.sh --mutations $PLAN_ES | tail -n 1      # mutations: <m> rows, <m> recorded

# G-ES-GOLDEN (m >= n)
n=$(sed -n '/^### 5\.2/,/^### 5\.3/p' $PLAN_ES | grep -c '^| `cgolden/estimates/')
scripts/run-golden.sh $OZ tests/golden/estimates | tail -n 1      # golden: <m> passed, 0 failed, 0 timed out

# G-ES-LAYER (n >= inputs + runs of counts-at-start.txt)
python3 -B scripts/check-estimates-layer.py --ozen $OZ tests/golden samples | tail -n 1      # layer: <n> inputs, 0 differ
python3 -B scripts/check-estimates-layer.py --ozen $OZ samples | tail -n 1      # layer: <sample runs of counts-at-start.txt> inputs, 0 differ
python3 -B scripts/check-estimates-layer.py --ozen $OZ --ir-base tests/es/ir-at-start tests/golden samples | tail -n 1   # ir-base: <n> same, 0 differ, <c> changed inputs
scripts/test-check-estimates-layer.sh | tail -n 1                  # ... 0 failed

# G-ES-MOVED (0, 0, then 4)
grep -cwE 'heating|hardness|Hardness|nominalCutSize' core/src/sema.c
git grep -lE '^\s*(heating \{|hardness:)|enum Hardness|nominalCutSize' -- stdlib | wc -l
for w in heating hardness Hardness nominalCutSize; do grep -qw "$w" core/src/estimate.c && echo "$w"; done | wc -l

# G-ES-PACKAGE
cmp <($OZ debug embedded-estimates) <(scripts/concat-std.sh estimates)
python3 -B scripts/check-estimates-data.py --base tests/es/data-at-start.txt estimates | tail -n 1   # same: <n> values, 0 differ
$OZ debug definitions > build/es-definitions.json
python3 -B tools/stdcheck/provenance.py --module estimates build/es-definitions.json | tail -n 1   # provenance: <recorded> values, 0 without source
python3 -B tools/stdcheck/sources.py --module estimates build/es-definitions.json | tail -n 1      # ... 0 problems, as for std
$OZ debug std-check | tail -n 1                                    # result ok errors=0 warnings=0 infos=0
diff <(sed -nE 's/^ *version: *"([^"]+)".*/\1/p' estimates/package.ozen) \
     <($OZ check --format json tests/golden/estimates/json-unused.ozen | python3 -c 'import json,sys; print(json.load(sys.stdin)["estimates"]["version"])')

# G-ES-ORACLE
python3 -B scripts/es-oracle.py --ozen $OZ estimates | tail -n 1   # oracle: <n> cases, 0 differ, n >= 36
scripts/test-es-oracle.sh | tail -n 1

# G-ES-UNTIL-SAME
python3 -B scripts/check-estimates-layer.py --ozen $OZ --until-base tests/es/until-at-start.txt tests/golden samples | tail -n 1   # until-same: <n> same, 0 differ, <w> written-size, <c> changed inputs, <r> record checks

# G-ES-DIAG
diff <(sed -n '/^OZNI_DIAG(ASM009,/,$p' core/src/diag_codes.def | tail -n +2) \
     <(printf '%s\n' 'OZNI_DIAG(ASM010, ASM, estimatedDuration, INFO)' 'OZNI_DIAG(EST001, EST, unevenAddition, WARNING)' 'OZNI_DIAG(EST002, EST, liquidOnDryVessel, WARNING)')
grep -E '^OZNI_DIAG\([A-Z0-9]+, EST,' core/src/diag_codes.def | grep -cvE ', (WARNING|INFO)\)$'   # 0
scripts/goals.sh G-CORE-DIAG-APPEND G-CORE-DIAG-REGISTRY G-TYPE-SEVERITY-TABLE
grep -cvE '^\s*(#|$)' core/tests/diag-retired.txt                  # 9
git grep -hE '\b(SCH004|TYP022)\b' -- 'tests/golden/*.out' | grep -cvE '^\{"code":"(SCH004|TYP022)","name":"(softBeforeHard|untilTime)"\},?$'   # 0
grep -cE 'untilTime|softBeforeHard' core/tests/severity-examples.txt   # 0

# G-ES-PHRASES (4, 4, empty, then 0)
grep -cE '^(diag-(estimated-duration|uneven-addition|liquid-on-dry-vessel)|field-estimates) =' phrases/en.ftl
grep -cE '^(diag-(estimated-duration|uneven-addition|liquid-on-dry-vessel)|field-estimates) =' phrases/ja.ftl
diff <(grep -E '^diag-(estimated-duration|uneven-addition|liquid-on-dry-vessel) =' phrases/en.ftl) tests/es/phrases-en.txt
for k in estimated-duration uneven-addition liquid-on-dry-vessel; do
  diff <(grep "^diag-$k =" phrases/en.ftl | grep -oE '\$arg[0-9]+' | sort -u) \
       <(grep "^diag-$k =" phrases/ja.ftl | grep -oE '\$arg[0-9]+' | sort -u) >/dev/null || echo "$k"
done | wc -l

# G-ES-SCHEMA
scripts/goals.sh G-API-SCHEMA G-API-SARIF
python3 -c 'import json; s=json.load(open("schemas/result.schema.json")); print(s["properties"]["schemaVersion"]["const"], "estimates" in s["required"])'   # 3 True
grep -c '"estimate"' schemas/result.schema.json                    # >= 1

# G-ES-FORMATS
scripts/goals.sh G-API-FORMATS G-API-IR-INVARIANT

# G-ES-TOOLS (7 files, then pass)
for f in scripts/run-golden.sh scripts/check-format-same.py scripts/check-ir-invariant.py tests/props/irprops.py \
         scripts/test-run-golden.sh scripts/test-check-format-same.sh scripts/test-check-ir-invariant.sh; do
  grep -qF -- '--estimates' "$f" && echo "$f"; done | wc -l
scripts/goals.sh G-REPO-SELFTESTS

# G-ES-CLI (equal counts, then pass)
sed -n '/^### 5\.2/,/^### 5\.3/p' $PLAN_ES | grep -c '^| `cli/es-'; ls tests/cli/es-*.sh | wc -l
scripts/goals.sh G-CLI-TESTS

# G-ES-API (1, pass, 2)
grep -cx 'OZN_TEST(api_estimates_off)' core/tests/unit/tests.def
scripts/goals.sh G-CORE-UNIT
grep -cxE 'tests/golden/estimates/(until-estimated|options-off)\.ozen' bindings/inputs.txt

# G-ES-REND (pass, 3, 0)
scripts/goals.sh G-REND-TESTS G-REND-PHRASES-RENDER
for c in estimatedDuration unevenAddition liquidOnDryVessel; do grep -qw "$c" renderers/lib/names.mjs && echo "$c"; done | wc -l
grep -cw 'untilTime' renderers/lib/names.mjs

# G-ES-ACCOUNTED
python3 -B scripts/check-golden-accounted.py --base es-start --list tests/es/changed-outputs.txt --reasons tests/es/reasons.txt tests/golden | tail -n 1
git diff --name-only --diff-filter=M es-start -- tests/cli core/tests tests/props renderers/test | grep -vxFf <(cut -f1 tests/es/changed-tests.txt) | wc -l   # 0
cut -f2 tests/es/changed-tests.txt | grep -vxFf tests/es/reasons.txt | wc -l   # 0
scripts/test-check-golden-accounted.sh | tail -n 1

# G-ES-SAMPLES (pass, 0, 0, then <runs> runs, 0 EST002)
scripts/goals.sh G-SAMPLE-CHECK
test -f tests/es/changed-expect.txt && git diff es-start -- 'samples/*/expect.yaml' | grep -E '^-[^-]' | sed 's/^-//' | grep -vxFf tests/es/changed-expect.txt | wc -l
git grep -l 'EST002' -- 'samples/*/expect.yaml' | wc -l
# each run of samples/*/expect.yaml (sample_inputs of scripts/check-format-same.py) run with $OZ; count the lines with " EST002 "

# G-ES-FIELDS (3, 4, 0, then 1)
$OZ debug fields | grep -cxE 'ingredient estimates Section|ingredient\.estimates (heating Section|hardness Hardness)'
$OZ debug fields | grep -cE '^ingredient\.heating (heatUp|at|soften|direct) '
$OZ debug fields | grep -cE '^ingredient\.props (heating|hardness) '
grep -c '64 "number of fields"' tests/cli/lr-debug-fields.sh

# G-ES-LANG-ITEMS
scripts/goals.sh G-CORE-LANG-ITEMS
sed -n '/^goal_G_CORE_LANG_ITEMS()/,/^}/p' scripts/goals.sh | grep -c 'estimates'   # >= 1

# G-ES-DOCS
scripts/goals.sh G-DOCS-REFERENCE G-DOCS-EXAMPLES G-DOCS-STRUCTURE G-DOCS-ENGLISH G-DOCS-LINKS G-REPO-SPDX G-REPO-README-LICENSE
for w in ASM010 EST001 EST002 '--estimates' 'estimates:' 'extend ingredient' heatUp hardness nominalCutSize liquid 'one step below'; do
  grep -qF -- "$w" reference/estimates.md && echo "$w"; done | wc -l                               # 11
awk 'FNR==1{b=0} /^```/{if(b){if(t ~ /heating \{|hardness:|heating\(/ && t !~ /estimates \{/) n++; b=0} else {b=1; t=""}; next} b{t=t $0 "\n"} END{print n+0}' reference/language.md docs/concept.md   # 0
sed -n '/^## Removed syntax/,/^## [^R]/p' reference/language.md | grep -oE 'props\.heating|props\.hardness|heating\(\)' | sort -u | wc -l   # 3
cat docs/concept.md docs/record-requirements.md | grep -cwE 'TYP022|SCH004'                          # 0
for f in docs/concept.md docs/record-requirements.md; do grep -qF 'reference/estimates.md' "$f" && echo "$f"; done | wc -l   # 2
grep -cE 'schemaVersion[^0-9]{0,4}2\b' docs/concept.md                                               # 0
grep -cF 'version' estimates/README.md                                                               # >= 1
grep -E '^\|.*`stdlib/`' README.md | grep -cF '`estimates/`'                                         # 1
sed -nE 's/^DOCS="(.*)"/\1/p' scripts/goals.sh | tr ' ' '\n' | grep -cx 'estimates/README.md'         # 1

# G-ES-SCOPE (0, then 0)
git diff --name-only es-start..HEAD | grep -vEf <(sed -E 's/^/^/' scripts/es-scope.txt) | wc -l
grep -vE '^(core/|cli/|stdlib/|estimates/|phrases/|schemas/|renderers/(lib|test)/|bindings/inputs\.txt|tools/(refgen|stdcheck)/|spec/sources/search-log\.yaml|reference/|docs/(concept|record-requirements)\.md|README\.md|CONTRIBUTING\.md|tests/|samples/|scripts/|ci/goals\.txt|\.rulesync/rules/overview\.md|CLAUDE\.md|AGENTS\.md|\.cursor/rules/overview\.mdc|\.github/copilot-instructions\.md|plans/ozen-estimates-split\.md)' scripts/es-scope.txt | wc -l

# G-ES-VERSION
diff <(git show es-start:VERSION) VERSION
scripts/goals.sh G-REPO-VERSION

# G-ES-SELFTESTS (4, then pass)
grep -cE 'test-check-estimates-layer|test-es-oracle|test-check-estimates-data|test-check-golden-accounted' scripts/selftests.txt
scripts/goals.sh G-REPO-SELFTESTS

# G-ES-AUDIT (>= 1)
sed -n '/^## 9\./,/^## 10\./p' $PLAN_ES | grep -c '^- Coverage audit:'
```

### 5.2 Tests

New goldens live in `tests/golden/estimates/`, except the three that expect `SYN018`, which live in `tests/golden/removed/` (`G-CORE-CURRENT-SYNTAX`). Each `.ozen` has an `.out` with the expected output, as in the other golden folders; a golden that compares the estimates on and off has two runs. CLI tests live in `tests/cli/es-*.sh`, renderer tests in `renderers/test/`. Names in the tests have more than one letter (`G-REPO-TEST-NAMES`).

| Test | What it decides | Main task |
| --- | --- | --- |
| `cgolden/estimates/section-inline` | S1415 (an own ingredient with `estimates { heating, hardness }` gets an estimate) | P1-1 |
| `cgolden/estimates/section-unknown-field` | S1415 (`estimates { color: red }`: `NAM023`) | P1-1 |
| `cgolden/estimates/section-heating-keys` | S1416 (an unknown action key: `NAM001`; an unknown stage key: `NAM023`; on and off) | P1-1 |
| `cgolden/estimates/section-dims` | S1417 (`heatUp: 10 mm`: `TYP001`) | P1-1 |
| `cgolden/estimates/section-hardness-value` | S1417 (`hardness: crunchy`: `TYP013`) | P1-1 |
| `cgolden/estimates/section-source` | S1418 (`@source` on `heatUp` and on `hardness`: no `NAM022`) | P1-1 |
| `cgolden/estimates/extend-ingredient` | S1419 (data for a user ingredient of another module) | P1-1 |
| `cgolden/estimates/extend-other-field` | S1420 (`extend ingredient Onion { props { ... } }`: `NAM023`) | P1-1 |
| `cgolden/estimates/extend-undefined` | S1421 (`extend ingredient Nothing`: `NAM001`) | P1-1 |
| `cgolden/estimates/extend-twice` | S1422 (two user `extend` with `estimates`: `NAM004` at the second) | P1-1 |
| `cgolden/estimates/inline-and-extend` | S1422 (inline and `extend`: `NAM004`) | P1-1 |
| `cgolden/estimates/extend-override` | S1423 (user data for `Onion`: `NAM006` info; the user's `heatUp` is used) | P1-1 |
| `cgolden/estimates/extend-replace-whole` | S1423 (a section with only `hardness` for `Onion`: the package's `heating` is not used, `SCH012`) | P2-3 |
| `cgolden/removed/props-heating` | S1424 (`props { heating { } }`: `SYN018 ["props.heating", "estimates"]`) | P1-1 |
| `cgolden/removed/props-hardness` | S1424 (`props { hardness: soft }`: `SYN018 ["props.hardness", "estimates"]`) | P1-1 |
| `cgolden/estimates/package-name-reserved` | S1430 (a project `package estimates`: the error of a package named `std`) | P1-1 |
| `cgolden/estimates/bundle-extend` | S1431 (a bundle with an `extend ingredient`: header and round trip) | P1-1 |
| `cgolden/estimates/definitions-section` | S1426 (`debug definitions` of an `extend ingredient` with sources, and of an inline section) | P1-1 |
| `cli/es-embedded` | S1411 (`debug embedded-estimates`) | P1-1 |
| `cli/lr-debug-fields` | S1507 (64 fields; existing test, changed) | P1-1 |
| `cgolden/estimates/package-visible` | S1412 (`Hardness` resolves in a user file with the estimates off) | P1-2 |
| `cgolden/estimates/json-off` | S1458 (`on: false`, `sources: []`) | P1-2 |
| `cgolden/estimates/json-syntax-error` | S1458 (a syntax error: the field with `version`, on and off) | P2-3 |
| `cgolden/estimates/json-unused` | S1457, S1458 (on, nothing used: no text line, `sources: []`) | P1-2 |
| `cgolden/estimates/sarif` | S1460 | P1-2 |
| `cgolden/estimates/options-off` | S1463 (`options today { estimates: off }`) | P1-2 |
| `cgolden/estimates/options-flag-wins` | S1463 (the field `off`, the flag `on`: on) | P1-2 |
| `cgolden/estimates/options-field-type` | S1464 (`estimates: maybe`: the error of a wrong enum value) | P1-2 |
| `cli/es-flag-values` | S1461, S1465 (no flag, `on`, `off`, `perhaps` and no value with exit 2) | P1-2 |
| `cli/es-flag-commands` | S1462 (`check`, `build`, `bundle`, `render`, `debug ir`, `schedule`, `steps`, `requires` and `record` each honour `off`; the `debug` commands on a dish with `until:`) | P1-2 |
| `cli/es-debug-options` | S1466 | P1-2 |
| `cli/es-usage` | S1467 (the usage text names `--estimates`) | P1-2 |
| `rtest/settings-form-estimates` | S1494 (the field and its label in both languages) | P1-2 |
| `cgolden/estimates/until-estimated` | S1434, S1436, S1455 (onion `dice, 10 mm`: `ASM010 ["simmer", "480..900 s", "heating"]`, the `estimates` line) | P1-3 |
| `cgolden/estimates/until-off` | S1438, S1457 (`--estimates off`) | P1-3 |
| `cgolden/estimates/until-no-data` | S1439 (tofu: `SCH012` on and off) | P1-3 |
| `cgolden/estimates/until-vague-no-time` | S1440 (on and off) | P1-3 |
| `cgolden/estimates/until-cue-no-time` | S1441 (on and off) | P1-3 |
| `cgolden/estimates/until-timed` | S1433 (a written time: no `ASM010`) | P1-3 |
| `cgolden/estimates/until-record` | S1443 (`--record`: `SCH012`, no `ASM010`) | P1-3 |
| `cgolden/estimates/until-target` | S1444 (`TYP023` as today) | P1-3 |
| `cgolden/estimates/until-mixture-hull` | S1434 (two components with data: the hull) | P1-3 |
| `cgolden/estimates/until-stage-value` | S1434 (Egg `simmer` `par`: the stage value; Onion `par`: no value, `SCH012`) | P1-3 |
| `cgolden/estimates/until-stage-first` | S1434 (`done: 10 min` beside the fields of the formula: `600 s`) | P2-3 |
| `cgolden/estimates/until-uncut` | S1434 (an uncut onion: `heatUp + soften`) | P1-3 |
| `cgolden/estimates/until-nested` | S1435 (a mixture inside the input counts through its leaves: `180..1080 s`) | P1-3 |
| `cgolden/estimates/until-fraction` | S1437 (`dice, 7 mm`: `388..747 s`; `debug ir` keeps the exact value) | P1-3 |
| `cgolden/estimates/until-record-origin` | S1445 (`debug record`: origin `estimate`) | P1-3 |
| `cgolden/estimates/schedule-lowered` | S1409 (a fridge shortage on an estimated schedule: `SCH005` warning; `SCH010` info) | P1-3 |
| `cgolden/estimates/schedule-kept` | S1410 (the same with written times: `SCH005` error) | P1-3 |
| `cgolden/estimates/schedule-per-dish` | S1409, S1410 (two dishes, one estimated: only its `SCH010` is an info; with the estimates off its schedule goes) | P2-3 |
| `cgolden/estimates/expect-off` | S1408 (`@expect(estimatedDuration)` with the estimates off: no `NAM018`) | P1-3 |
| `cgolden/estimates/json-on` | S1456, S1458 (`on: true`, the version and `["provisional"]`) | P1-3 |
| `cgolden/estimates/line-allowed` | S1457 (`@allow(estimatedDuration)`: no line) | P1-3 |
| `cli/es-line-build` | S1455 (`ozen build` prints the line) | P1-3 |
| `cgolden/estimates/cut-written` | S1448 (`roughChop, 10 mm`: `480..900 s`) | P1-3 |
| `cgolden/estimates/cut-explicit-default` | S1449 (`roughChop, 3 mm`: estimated as 3 mm) | P1-3 |
| `cgolden/estimates/cut-named-size` | S1450 (`size: 10 mm`) | P1-3 |
| `cgolden/estimates/cut-nominal` | S1451 (`cut(roughChop)`: `1920..3300 s`) | P1-3 |
| `cgolden/estimates/cut-default` | S1451 (a style without a nominal size and no size: the default 3 mm) | P1-3 |
| `cgolden/estimates/cut-recut` | S1452 (`cut(rollCut, 10 mm)` then `cut(biteSize)`: 25 mm) | P1-3 |
| `cgolden/estimates/cut-through-make` | S1453 (a written size kept through `make`, `split` and a part) | P1-3 |
| `cgolden/estimates/cut-type-same` | S1454 (`debug ir` shows `cut(rollCut, 3 mm)`) | P1-3 |
| `cgolden/removed/heating-builtin` | S1446 (`takes heating(x, simmer, 2)`: `SYN018 ["heating()", "until:"]`) | P1-3 |
| `cgolden/removed/heating-forms` | S1446 (`x |> heating(simmer, 2)`, a call in a recipe and a bare name after `|>`: `SYN018` each) | P2-3 |
| `cgolden/estimates/builtins-other` | S1447 (`ceil`, `floor`, `min`, `max`, `len`, `volume`, `split` as today) | P1-3 |
| `rtest/schedule-estimated-note` | S1495 (`ASM010` as a note of its step) | P1-3 |
| `cgolden/estimates/order-direct` | S1469 (§3 F6 first form: `EST001 ["Cabbage", "Carrot"]`) | P1-4 |
| `cgolden/estimates/order-leaves` | S1475 (§3 F6 second form: `EST001`) | P1-4 |
| `cgolden/estimates/order-medium` | S1470 (heated onion, raw carrot: `EST001`; heated carrot, raw onion: none) | P1-4 |
| `cgolden/estimates/order-soft-medium` | S1470 (heated cabbage, raw onion: `EST001`) | P2-3 |
| `cgolden/estimates/order-equal` | S1471 (heated carrot, raw potato: none) | P1-4 |
| `cgolden/estimates/order-no-hardness` | S1472 (heated tofu, raw carrot: none) | P1-4 |
| `cgolden/estimates/order-no-doneness` | S1472 (heated cabbage, a hard ingredient without `doneness`: none) | P2-3 |
| `cgolden/estimates/order-no-heat` | S1473 (`mix([cookedCabbage, carrot])`: none) | P1-4 |
| `cgolden/estimates/order-once` | S1474 (two pairs in one step: one `EST001`, the first pair) | P1-4 |
| `cgolden/estimates/order-second` | S1474 (heated carrot, heated cabbage, raw potato: `EST001 ["Cabbage", "Potato"]`) | P2-3 |
| `cgolden/estimates/order-deny` | S1476 (`@deny`: an error; `@allow`: none) | P1-4 |
| `cgolden/estimates/order-deny-options` | S1476 (`deny: [unevenAddition]`: an error) | P1-4 |
| `cgolden/estimates/order-deny-flag` | S1476 (`--deny unevenAddition`: an error) | P1-4 |
| `cgolden/estimates/order-deny-category` | S1477 (`--deny EST`: an error; with `--estimates off`: no `NAM017`) | P1-4 |
| `cgolden/estimates/order-off` | S1407 (§3 F6 with `--estimates off`: none) | P1-4 |
| `cgolden/estimates/line-unsourced` | S1456 (only `EST001`: `sources=unsourced`) | P1-4 |
| `cgolden/estimates/line-sorted` | S1456 (a project's sources used as `zebraNotes`, `appleNotes`: `sources=appleNotes,zebraNotes`) | P2-3 |
| `cgolden/estimates/liquid-single` | S1479 (water on `FlatPlate`: `TYP014`, on and off) | P1-5 |
| `cgolden/estimates/liquid-single-order` | S1479 (milk through `smallBowl` with `dryOnly: true`: `TYP014`) | P1-5 |
| `cgolden/estimates/liquid-soup` | S1480, S1481 (dashi 600 ml and onion on `FlatPlate`: `EST002` warning) | P1-5 |
| `cgolden/estimates/liquid-soup-bowl` | S1481 (the same on `SoupBowl`: none) | P1-5 |
| `cgolden/estimates/liquid-equal` | S1481 (`L = R` as single values: warning) | P1-5 |
| `cgolden/estimates/liquid-all-liquid` | S1481 (`R = 0`: warning) | P1-5 |
| `cgolden/estimates/liquid-order` | S1482 (a `vesselOrder` with a dry vessel and with `dryOnly`: `EST002`) | P1-5 |
| `cgolden/estimates/liquid-maybe` | S1483 (`L.hi = R.lo`: info) | P1-5 |
| `cgolden/estimates/liquid-maybe-deny` | S1483 (the same with `@deny(liquidOnDryVessel)`: warning) | P1-5 |
| `cgolden/estimates/liquid-unknown` | S1484 (§3 F7: no diagnostic) | P1-5 |
| `cgolden/estimates/liquid-dry` | S1508 (fried onions with oil, and 99 ml of water with 70 g of onion: no diagnostic) | P2-3 |
| `cgolden/estimates/liquid-assembly` | S1479, S1481 (an assembly with a liquid layer: `EST002`, no `TYP014`) | P1-5 |
| `cgolden/estimates/liquid-contains` | S1480 (an ingredient with `contains` counts as one leaf) | P1-5 |
| `cgolden/estimates/liquid-substituted` | S1485 (a plate whose vessel `KIT004` replaces) | P1-5 |
| `cgolden/estimates/liquid-off` | S1407, S1479 (the soup with `--estimates off`: no diagnostic) | P1-5 |
| `rtest/names-estimates-args` | S1493 (the argument kinds of the three codes) | P1-5 |
| `cli/es-sample-t2` | S1434, S1438 (`samples/T2` schedules with the estimates on; `oyakodon` has `SCH012` and no schedule with them off) | P2-1 |

### 5.3 Coverage table

| S item | Perspective | Test or goal | How to break it | Main task |
| --- | --- | --- | --- | --- |
| S1402 | Layer separation | `G-ES-MOVED` | leave `hardness_of` in `sema.c` | P1-4 |
| S1403 | Layer invariant | `G-ES-LAYER` | let `--estimates off` also drop `TYP014` | P1-2 |
| S1403 | Real path (samples) | `G-ES-LAYER` over `samples`, `cli/es-sample-t2` | skip the samples in the checker's input list | P2-1 |
| S1404 | Side effects | `G-ES-LAYER` | let the estimates write the cut size into the state shown | P1-3 |
| S1405 | Layer invariant | `G-ES-LAYER` | keep `SCH005` an error on an estimated schedule | P1-3 |
| S1406 | Data completeness | `G-ES-DIAG` | register `EST001` as `ERROR` | P1-4 |
| S1407 | No-effect condition | `cgolden/estimates/order-off`, `cgolden/estimates/liquid-off`, `G-ES-LAYER` | run the order check when off | P1-4 |
| S1408 | No-effect condition | `cgolden/estimates/expect-off` | check expectations of `EST` codes when off | P1-3 |
| S1409 | Normal | `cgolden/estimates/schedule-lowered` | lower only `SCH005` | P1-3 |
| S1410 | No-effect condition | `cgolden/estimates/schedule-kept`, `cgolden/estimates/schedule-per-dish` | lower every schedule diagnostic; lower every dish when one is estimated | P1-3 |
| S1411 | Data completeness | `cli/es-embedded`, `G-ES-PACKAGE` | leave a file of `estimates/` out of the embedding | P1-1 |
| S1412 | No-effect condition | `cgolden/estimates/package-visible` | load the package only when on | P1-2 |
| S1413 | Layer separation | `G-ES-MOVED` | keep `enum Hardness` in `stdlib/prelude.ozen` | P1-1 |
| S1414 | Data completeness | `G-ES-PACKAGE` (`check-estimates-data.py`) | change `Onion`'s `soften` to `5..11 min`; drop `direct` of `Cabbage` | P1-1 |
| S1415 | Normal | `cgolden/estimates/section-inline` | ignore an inline section | P1-1 |
| S1415 | No-effect condition | `cgolden/estimates/section-unknown-field` | accept any field in the section | P1-1 |
| S1416 | Data completeness | `cgolden/estimates/section-heating-keys` | skip the key check inside the section | P1-1 |
| S1417 | Data completeness | `cgolden/estimates/section-dims`, `cgolden/estimates/section-hardness-value` | skip the field types inside the section | P1-1 |
| S1418 | Normal | `cgolden/estimates/section-source` | leave the section's fields out of the targets of `@source` | P1-1 |
| S1419 | Normal | `cgolden/estimates/extend-ingredient` | apply `extend ingredient` only in the package | P1-1 |
| S1420 | No-effect condition | `cgolden/estimates/extend-other-field` | accept `props` in `extend ingredient` | P1-1 |
| S1421 | Boundary | `cgolden/estimates/extend-undefined` | accept an unknown target silently | P1-1 |
| S1422 | Boundary | `cgolden/estimates/extend-twice`, `cgolden/estimates/inline-and-extend` | let the later section win | P1-1 |
| S1423 | Normal | `cgolden/estimates/extend-override`, `cgolden/estimates/extend-replace-whole` | keep the package's section | P1-1 |
| S1424 | Normal | `cgolden/removed/props-heating`, `cgolden/removed/props-hardness` | accept the fields in `props` silently | P1-1 |
| S1425 | Data completeness | `G-ES-FIELDS` | keep `heating` in `fields.def` under `ingredient.props` | P1-1 |
| S1426 | Data completeness | `cgolden/estimates/definitions-section` | leave the sections out of `debug definitions` | P1-1 |
| S1427 | Data completeness | `G-ES-PACKAGE` (provenance) | drop the `@source` of one `heatUp` | P1-1 |
| S1428 | Data completeness | `G-ES-PACKAGE` (sources) | keep the old keys in the search log | P1-1 |
| S1429 | Data completeness | `G-ES-PACKAGE` (std-check) | put `hardness: crunchy` in the package | P1-1 |
| S1430 | Boundary | `cgolden/estimates/package-name-reserved` | reserve only `std` | P1-1 |
| S1431 | Persistence | `cgolden/estimates/bundle-extend` | drop the user's `extend ingredient` from the bundle | P1-1 |
| S1432 | Data completeness | `G-ES-LANG-ITEMS` | read only `stdlib/` in `check-lang-items.py` | P1-1 |
| S1433 | No-effect condition | `cgolden/estimates/until-timed` | estimate even with a written time | P1-3 |
| S1434 | Normal | `cgolden/estimates/until-estimated`, `G-ES-ORACLE`, `G-ES-UNTIL-SAME` | use the exponent 1 | P1-3 |
| S1434 | Boundary | `cgolden/estimates/until-mixture-hull`, `cgolden/estimates/until-stage-value`, `cgolden/estimates/until-uncut`, `cgolden/estimates/until-stage-first` | take the first component instead of the hull; use the formula for `par`; use the formula before the stage value for `done` | P1-3 |
| S1434 | Real path (samples) | `cli/es-sample-t2` | skip the estimate inside `make` | P2-1 |
| S1435 | Boundary | `cgolden/estimates/until-nested` | keep a nested mixture as one component in `gather` | P1-3 |
| S1436 | Normal | `cgolden/estimates/until-estimated` | report the range in minutes | P1-3 |
| S1437 | Boundary | `cgolden/estimates/until-fraction`, `G-ES-ORACLE` | round both ends down | P1-3 |
| S1438 | No-effect condition | `cgolden/estimates/until-off`, `cli/es-sample-t2` | estimate when off | P1-3 |
| S1439 | Boundary | `cgolden/estimates/until-no-data` | report `TYP022` again | P1-3 |
| S1440 | Boundary | `cgolden/estimates/until-vague-no-time` | keep the error for a vague value | P1-3 |
| S1441 | Boundary | `cgolden/estimates/until-cue-no-time` | keep the error for a cue | P1-3 |
| S1442 | Data completeness | `G-ES-DIAG` | leave `TYP022` out of the retired list | P1-3 |
| S1443 | No-effect condition | `cgolden/estimates/until-record` | estimate in record mode | P1-3 |
| S1444 | Fixed premise | `cgolden/estimates/until-target` | drop the target check with the move | P1-3 |
| S1445 | Persistence | `cgolden/estimates/until-record-origin`, `G-ES-SCHEMA` | keep the origin `definition` | P1-3 |
| S1446 | Normal | `cgolden/removed/heating-builtin`, `cgolden/removed/heating-forms` | keep `heating` in the built-in table; check only calls | P1-3 |
| S1447 | Fixed premise | `cgolden/estimates/builtins-other` | remove the table entry after `heating` (`split`) too | P1-3 |
| S1448 | Normal | `cgolden/estimates/cut-written`, `G-ES-ORACLE` | read `nominalCutSize` first, as today | P1-3 |
| S1449 | Boundary | `cgolden/estimates/cut-explicit-default` | treat a size equal to the default as not written | P1-3 |
| S1450 | Normal | `cgolden/estimates/cut-named-size` | mark only positional sizes as written | P1-3 |
| S1451 | Boundary | `cgolden/estimates/cut-nominal`, `cgolden/estimates/cut-default` | set the written flag always | P1-3 |
| S1452 | Time and order | `cgolden/estimates/cut-recut` | keep the flag of the first cut | P1-3 |
| S1453 | Persistence | `cgolden/estimates/cut-through-make` | lose the flag when a value is made | P1-3 |
| S1454 | Side effects | `cgolden/estimates/cut-type-same` | show the nominal size in the type | P1-3 |
| S1455 | Normal | `cgolden/estimates/until-estimated`, `cli/es-line-build` | print the line only in `check` | P1-3 |
| S1456 | Normal | `cgolden/estimates/json-on`, `cgolden/estimates/line-unsourced`, `cgolden/estimates/line-sorted` | list the sources of `std` densities; leave the names unsorted | P1-4 |
| S1457 | No-effect condition | `cgolden/estimates/json-unused`, `cgolden/estimates/until-off`, `cgolden/estimates/line-allowed` | print the line always | P1-3 |
| S1458 | Normal | `cgolden/estimates/json-on`, `cgolden/estimates/json-off`, `cgolden/estimates/json-syntax-error`, `G-ES-SCHEMA` | omit the field when off; read the version only without syntax errors | P1-2 |
| S1459 | Data completeness | `G-ES-SCHEMA` | keep `const: 2` | P1-2 |
| S1460 | Output format | `cgolden/estimates/sarif` | write the object only into JSON | P1-2 |
| S1461 | Normal | `cli/es-flag-values` | default to off | P1-2 |
| S1462 | Real path | `cli/es-flag-commands` | honour the flag only in `check`; ignore it in `debug` | P1-2 |
| S1463 | Time and order | `cgolden/estimates/options-off`, `cgolden/estimates/options-flag-wins` | let the field win over the flag | P1-2 |
| S1464 | Data completeness | `cgolden/estimates/options-field-type` | type the field as a string | P1-2 |
| S1465 | Boundary | `cli/es-flag-values` | accept any value as on | P1-2 |
| S1466 | Real path | `cli/es-debug-options` | leave the field out of `debug options` | P1-2 |
| S1467 | Docs match | `cli/es-usage`, `G-DOCS-EXAMPLES` | leave the flag out of the usage text | P1-2 |
| S1468 | Real path (tools) | `G-ES-TOOLS` | leave `--estimates` out of `VALUED` | P1-2 |
| S1469 | Normal | `cgolden/estimates/order-direct` | swap the arguments | P1-4 |
| S1470 | Boundary | `cgolden/estimates/order-medium`, `cgolden/estimates/order-soft-medium` | compare only `soft` and `hard`; report only a raw `hard` leaf | P1-4 |
| S1471 | Boundary | `cgolden/estimates/order-equal` | compare with `<=` | P1-4 |
| S1472 | No-effect condition | `cgolden/estimates/order-no-hardness`, `cgolden/estimates/order-no-doneness` | treat a missing hardness as `soft`; compare a leaf without `doneness` | P1-4 |
| S1473 | No-effect condition | `cgolden/estimates/order-no-heat` | check every combining step | P1-4 |
| S1474 | Boundary | `cgolden/estimates/order-once`, `cgolden/estimates/order-second` | report every pair; report the last pair; look only at the first heated leaf | P1-4 |
| S1475 | Real path | `cgolden/estimates/order-leaves` | compare only the values passed | P1-4 |
| S1476 | Normal | `cgolden/estimates/order-deny`, `cgolden/estimates/order-deny-options`, `cgolden/estimates/order-deny-flag` | make the severity of `EST` codes fixed | P1-4 |
| S1477 | Boundary | `cgolden/estimates/order-deny-category` | leave `EST` out of the known categories when off | P1-4 |
| S1478 | Data completeness | `G-ES-DIAG` | leave `SCH004` out of the retired list | P1-4 |
| S1479 | Normal | `cgolden/estimates/liquid-single`, `cgolden/estimates/liquid-single-order` | drop `TYP014` for single foods | P1-5 |
| S1479 | No-effect condition | `cgolden/estimates/liquid-assembly`, `G-ES-LAYER` | keep `TYP014` for composites | P1-5 |
| S1480 | Normal | `cgolden/estimates/liquid-soup`, `cgolden/estimates/liquid-contains` | count only the first `Liquid` leaf; split a `contains` ingredient | P1-5 |
| S1481 | Normal | `cgolden/estimates/liquid-soup`, `cgolden/estimates/liquid-soup-bowl` | report on a `HoldsLiquid` vessel too | P1-5 |
| S1481 | Boundary | `cgolden/estimates/liquid-equal`, `cgolden/estimates/liquid-all-liquid` | compare with `>`; skip a composite with `R = 0` | P1-5 |
| S1482 | Real path | `cgolden/estimates/liquid-order` | ignore `dryOnly` | P1-5 |
| S1483 | Boundary | `cgolden/estimates/liquid-maybe`, `cgolden/estimates/liquid-maybe-deny` | report "may" as a warning; keep it an info under `deny` | P1-5 |
| S1484 | No-effect condition | `cgolden/estimates/liquid-unknown` | take an unknown volume as 0 | P1-5 |
| S1508 | No-effect condition | `cgolden/estimates/liquid-dry` | report a composite with any `Liquid` leaf | P2-3 |
| S1485 | Real path | `cgolden/estimates/liquid-substituted` | check only the vessel written first | P1-5 |
| S1486 | Real path (samples) | `G-ES-SAMPLES` | let a sample plate a mixture of known volumes on a flat plate | P2-1 |
| S1487 | Data completeness | `G-ES-DIAG` | append the lines in another order | P1-5 |
| S1488 | Data completeness | `G-ES-DIAG` (`G-CORE-DIAG-REGISTRY`) | leave `EST` out of the categories | P1-4 |
| S1489 | Data completeness | `G-ES-DIAG` | leave one golden expecting `SCH004` | P1-4 |
| S1490 | Docs match | `G-ES-PHRASES` | leave the Japanese line out | P1-5 |
| S1491 | Data completeness | `G-ES-PHRASES` | drop `$arg2` from the Japanese line | P1-5 |
| S1492 | Data completeness | `G-ES-DIAG` (`G-TYPE-SEVERITY-TABLE`) | keep the row `TYP:untilTime` | P1-4 |
| S1493 | Real path (renderers) | `rtest/names-estimates-args`, `G-ES-REND` | leave `EST002` out of `ARG_KINDS` | P1-5 |
| S1494 | Real path (renderers) | `rtest/settings-form-estimates`, `G-ES-PHRASES` | leave `field-estimates` out of `ja.ftl` | P1-2 |
| S1495 | Real path (renderers) | `rtest/schedule-estimated-note` | leave `ASM010` out of `NOTE_DIAGS` | P1-3 |
| S1496 | Docs match | `G-ES-REND` (`G-REND-PHRASES-RENDER`) | leave `diag-estimated-duration` out of `ja.ftl` | P1-3 |
| S1497 | Platform path | `G-ES-API` | read the flag only in the CLI, not in the options text | P1-2 |
| S1498 | Platform path | `G-ES-API`, `G-PLAT-LINUX` (the bridges run the inputs) | leave `options-off` out of `bindings/inputs.txt` | P1-2 |
| S1499 | Docs match | `G-ES-DOCS`, `G-DOCS-EXAMPLES` (the examples of the reference run) | leave `EST002` out of the reference | P2-2 |
| S1500 | Docs match | `G-ES-DOCS`, `G-DOCS-EXAMPLES` (the examples run) | keep the Taro example's `props.heating` | P2-2 |
| S1501 | Docs match | `G-ES-DOCS` | leave `heating()` out of "Removed syntax" | P2-2 |
| S1502 | Docs match | `G-ES-DOCS` | leave `TYP022` in `docs/concept.md` §4.4 | P2-2 |
| S1503 | Docs match | `G-ES-DOCS` | omit the version rule | P1-1 |
| S1504 | Data completeness | `G-ES-DOCS` (`G-REPO-README-LICENSE`, `G-REPO-SPDX`) | leave `estimates/` out of the license table | P1-1 |
| S1505 | Data completeness | `G-ES-DOCS` (`G-DOCS-ENGLISH`) | leave `estimates/README.md` out of `$DOCS` | P1-1 |
| S1506 | Data completeness | `G-ES-DOCS` (`G-DOCS-STRUCTURE`) | leave `estimates.md` out of the fixed list | P2-2 |
| S1507 | Data completeness | `cli/lr-debug-fields`, `G-ES-FIELDS` | keep the count 63 | P1-1 |

Coverage check (run after P0 and in P2-3; empty output, then 0): the two commands of `G-ES-COVERAGE`.

**Audit of the plan (2026-12-05, before P0-1).** An independent subagent read §1, §4, §8 and the lists of §4, with the sources, and gave 31 findings. Each was taken (the S items named) or not taken (the reason):

1. `until:` on a vague value or a cue without a time was a third and fourth case of `TYP022` without a spec: taken (S1440, S1441, F4).
2. Turning the estimates off also removes the schedule and its diagnostics, and an estimate could make an error (`SCH005`): taken (D214, S1403, S1405, S1409, S1410, F16).
3. `@expect` of an `EST` code when off, and the other paths of the levels: taken (S1408, S1476, S1477, F18).
4. The column of §5.3 must be named "How to break it" for `check-plan-tests.sh --mutations`: taken.
5. The test tools do not pass `--estimates`: taken (S1468, `G-ES-TOOLS`, F17).
6. A code registered before any golden shows it fails `G-CORE-DIAG-REGISTRY`, and the tasks' order did not match the tests: taken (F9; Phase 1 reordered: the package first, then the stage, then each model with its code; `json-on` moved to P1-3; the layer checker built in P1-2).
7. Fixed lists of lint and standing goals (`G-DOCS-STRUCTURE`, `G-CORE-LANG-ITEMS`, `lr-debug-fields.sh`): taken (S1432, S1506, S1507, F14).
8. `provenance.py` has no `--module`, `extend` data may not appear in `debug definitions`, and some moved values have no source: taken (S1414, S1426–S1428, F20; P1-1 adds the option).
9. The form checks of the data inside the new section were not tested: taken (S1416, S1417).
10. The package passing `std-check` and `@source` on its fields: taken (S1418, S1429).
11. Whether the package is like `std` or a dependency: taken (D215, S1423, S1430, S1431).
12. The record origin of an estimated duration: taken (S1445, F11).
13. The renderers (argument kinds, durations, the settings form, the schedule notes): taken (S1493–S1496, D207's whole seconds, F19).
14. The bindings: taken (S1497, S1498).
15. S1402 was stronger than the code allows (`defcheck.c`, `resolve.c` keep the words): taken (S1402 narrowed to `sema.c` and `estimate.c`; D202 says the form check stays).
16. The bounds of the `until:` estimate (stages, uncut, components, fractions, `direct`): taken (S1434–S1437, F5, F21), except removing `direct`: not taken, because a later estimate of the review reads the time of direct heat, and dropping the values now would lose their sources (§10, R8).
17. The bounds of `EST001` (steps that do not heat, equal hardness, the pair chosen): taken (D208, S1471–S1474, F22).
18. The bounds of the written size: taken (D211, S1449, S1450, S1452, S1453).
19. The bounds of `EST002` (`L = R`, `R = 0`, "may" under `deny`, `KIT004`, `contains`): taken (D209, S1480, S1481, S1483, S1485).
20. The `estimates` line and the sources (no source, `std` values, allowed diagnostics, which commands): taken (D205, S1455–S1457).
21. The CLI (`build`, `debug options`, usage, a missing value): taken (S1462, S1465–S1467).
22. `G-ES-DOCS` passed already and clashed with R4: taken (S1500–S1502 and the commands of `G-ES-DOCS` rewritten).
23. Record files without a task, and goals without lower bounds: taken (P0-2, P0-3, P2-1 write them; `test -f` and the bounds in the code block).
24. Copying the CLI tests to a temporary folder breaks their root: taken (`G-ES-CLI` runs `G-CLI-TESTS` in place).
25. The comparison with `es-start` cannot hold for changed inputs: taken (`G-ES-UNTIL-SAME` keys by file and span and counts changed inputs apart; `tests/es/` contents).
26. Reasons missing from D212 and test files outside `tests/golden/`: taken (D212, `G-ES-ACCOUNTED`).
27. One-letter names, tests that pass when added, the severity table: taken (S1492, §5's note on `red-first-exceptions.txt`, §5.2's note on names, F6 renamed).
28. `estimates/README.md` and the license: taken (S1503–S1505).
29. The grammar of `extend ingredient` and its bounds: taken for an unknown target (S1421, F23); not taken for `local extend` and for a target that is not an ingredient beyond `NAM001`, because `extend action` defines neither today and the vocabulary plan reworks definitions (§1).
30. Part of the check of the Japanese messages can be a command: taken (S1491, S1496; §8 keeps only whether the wording reads naturally).
31. Part of the check of the volume rule can be a command: taken (S1486 and the goldens of S1481–S1484; §8 keeps only dishes the tests do not cover).

---

## 6. Phases and tasks

Status is reported per phase and per kind of check. Example: "Phase 1: goldens pass locally (gcc release); `G-ES-LAYER` passes. CI: not pushed."

Each task of Phase 1 rewrites the existing goldens and tests that its change makes wrong, each listed with its reason (D212), so that `G-CORE-GOLDEN` and the other prerequisite goals pass after every task. Its expected outputs are committed before its code (§5).

### Phase 0 — Decisions and preparation (no change to features)

- **P0-1** Decide D199–D215 with the user and write the decisions into this file. Done when: `G-ES-DECISIONS` gives 23, 0, 23.
- **P0-2** Start. Precondition: the user asked to start; `git status --short` is empty; `git merge-base --is-ancestor 808a592 HEAD` exits 0. Set the tag `es-start`; build `build/core-gcc-release`; record in `tests/es/` the four records of §5; record in §9 the goals that pass at `es-start` and the counts. Done when: `git tag -l es-start` prints `es-start`; `ls tests/es/ir-at-start | wc -l` is at least 1000 and the other three records are non-empty and committed; §9 has the record.
- **P0-3** Goals. Turn the §5 code block into `goal_G_ES_*`; write `scripts/es-scope.txt`, `tests/es/reasons.txt` (the reasons of D212), `tests/es/phrases-en.txt` (the English lines of S1490), and empty `tests/es/changed-outputs.txt`, `tests/es/changed-tests.txt` and `tests/es/changed-expect.txt`; restore `scripts/check-golden-accounted.py` and `scripts/test-check-golden-accounted.sh` from `4c39109^`, replace the fixed reasons by `--reasons FILE` and add a case of it to the self-test; add this plan to the list of plans in `.rulesync/rules/overview.md` and generate the agent files. Done when: `scripts/goals.sh --list` lists every `G-ES-*` of §5.1; `G-ES-DECISIONS`, `G-ES-COVERAGE`, `G-ES-SCOPE` and `G-ES-VERSION` pass; `scripts/test-check-golden-accounted.sh` ends with `0 failed`; `grep -c 'ozen-estimates-split' CLAUDE.md` gives 1 or more; `G-REPO-RULESYNC` passes.

### Phase 1 — The package, the stage and the moves

- **P1-1** The package: `estimates/` with `package.ozen`, `README.md` and the data of S1414; its embedding and `ozen debug embedded-estimates`; the `estimates` section and `extend ingredient` (grammar, parser, rules, fields, `annotations.def`, `defcheck.c`); `SYN018` for `props.heating` and `props.hardness`; D215's standing (loading, the reserved name, `std-check`, the bundle header, the override); `debug definitions`; `--module` for `tools/stdcheck/provenance.py` and `sources.py`; the keys of `spec/sources/search-log.yaml`; `check-lang-items.py` reading the package; the SPDX rule, the license table and `$DOCS`; remove the data from `stdlib/` and let the readers of `sema.c` read the new place, so that no output changes except those of the rewritten inputs. Done when: the tests of P1-1 in §5.2 pass; `G-ES-PACKAGE`, `G-ES-FIELDS` and `G-ES-LANG-ITEMS` pass; `G-ES-MOVED`'s second check gives 0; `G-CORE-GOLDEN`, `G-CORE-CURRENT-SYNTAX`, `G-STD-CHECK` and the lint goals pass; the mutation of each row of P1-1 fails its test and is recorded in §9.
- **P1-2** The stage and its outputs: `core/src/estimate.c` and `.h` called after the checking of each dish; the flag and the options field (CLI, `debug options`, usage, `cli/README.md`); the `estimates` line, the JSON field with `schemaVersion` 3, the SARIF property; the settings field and its phrases; `api_estimates_off` and the bindings' inputs; the test tools of S1468; `scripts/check-estimates-layer.py` and its self-test. No code is registered yet. Done when: the tests of P1-2 pass; `G-ES-LAYER`, `G-ES-SCHEMA`, `G-ES-FORMATS`, `G-ES-TOOLS` and `G-ES-API` pass; `scripts/test-check-estimates-layer.sh` ends with `0 failed`; mutations recorded.
- **P1-3** Heating: move the model, the estimate of `until:` and the cut size of D211 to `estimate.c`; register `ASM010` with its phrases and its argument kinds; `SCH012` without an estimate; retire `TYP022` (with its row of the severity table); the lower levels of D214 (`core/src/levels.c`); the origin `estimate`; `SYN018` for `heating()`; `scripts/es-oracle.py` and its self-test. Done when: the tests of P1-3 pass; `G-ES-ORACLE`, `G-ES-UNTIL-SAME`, `G-ES-LAYER` and `G-ES-REND` pass; `scripts/test-es-oracle.sh` ends with `0 failed`; mutations recorded.
- **P1-4** The order of adding: register `EST001` and the category `EST`; the rule of D208 leaf by leaf; retire `SCH004` (with its row of the severity table); remove `hardness_of` and `soft_before_hard` from `sema.c`. Done when: the tests of P1-4 pass; `G-ES-MOVED` gives 0, 0, 4; `G-ES-LAYER` passes; `G-ES-DIAG`'s checks other than the three lines pass; mutations recorded.
- **P1-5** Liquid composites: register `EST002`; the rule of D209; `TYP014` only for single foods; remove the liquid flag of composites from `sema.c`. Done when: the tests of P1-5 pass; `G-ES-DIAG`, `G-ES-PHRASES`, `G-ES-LAYER` and `G-ES-SELFTESTS` pass (the four checkers of this plan exist from here on); mutations recorded.
- **P1-6** Gate: run every goal of §5 and every prerequisite goal; record the result in §9. Done when: `G-ES-GOLDEN` passes; the `G-ES-*` other than `G-ES-ACCOUNTED`, `G-ES-SAMPLES`, `G-ES-DOCS`, `G-ES-AUDIT` and `G-ES-CLI`'s P2-1 case pass; and every prerequisite goal that passed at `es-start` passes.

### Phase 2 — Samples, documents and the end

- **P2-1** Samples and accounting: rewrite the sample expectations that changed, listing in `tests/es/changed-expect.txt` each line removed from an `expect.yaml`; add `cli/es-sample-t2`; complete `tests/es/changed-outputs.txt` and `tests/es/changed-tests.txt`. Done when: `G-CORE-GOLDEN`, `G-ES-ACCOUNTED`, `G-ES-SAMPLES` and `G-ES-CLI` pass.
- **P2-2** Documents: `reference/estimates.md`, `reference/language.md`, the generated references, `docs/concept.md` (with its table of §6.1), `docs/record-requirements.md`, `estimates/README.md`, `cli/README.md`, `core/README.md`, the folder table of `README.md`, `CONTRIBUTING.md`, and the fixed list of `G-DOCS-STRUCTURE`. Done when: `G-ES-DOCS` passes; the lint goals pass.
- **P2-3** Coverage audit: compare §9's facts with the S items and the lists; judge each §8 item again; ask an independent subagent the audit question of the verifiable-plan method with the sources of the tests; add tests or write the reason. Done when: `G-ES-COVERAGE` gives empty and 0; `G-ES-PLAN-TESTS` passes; `G-ES-AUDIT` passes.
- **P2-4** Final gate and hand-over: run every goal; record the result in §9; present §8 to the user; ask before the push. Done when: every `G-ES-*` passes, every prerequisite goal that passed at `es-start` passes, and §9 has the record.
- **P2-5** End of the plan (D213, `CLAUDE.md`): move the lasting rules of D213 to their goals (the lint goal into `scripts/lint.txt`, the goals that need a build into `ci/goals.txt` where the other standing goals of their kind are), remove every `goal_G_ES_*` and the files that D213 names, record the change in §9, say in `.rulesync/rules/overview.md` that this plan has ended and generate the agent files. Done when: `grep -c '^goal_G_ES_' scripts/goals.sh` gives 0; `scripts/goals.sh G-API-ESTIMATES-LAYER G-CORE-ESTIMATES-SEPARATE G-EST-ORACLE G-CORE-STD-EMBED G-STD-PROVENANCE G-STD-SOURCES G-CORE-DIAG-REGISTRY` exits 0; `grep -cx 'G-CORE-ESTIMATES-SEPARATE' scripts/lint.txt` gives 1; `grep -c '^- Retired goals' plans/ozen-estimates-split.md` gives 1; `G-REPO-RULESYNC` passes and `scripts/goals.sh --lint` exits 0.

---

## 7. Dependencies between tasks

- P0-1 → P0-2 → P0-3 → Phase 1.
- P1-1 comes first in Phase 1: every model reads its data from the package, and its rewritten inputs must exist before the stage changes outputs.
- P1-2 comes next: the stage, the flag and the outputs are what P1-3 to P1-5 report through, and its layer checker is a completion condition of each of them.
- P1-3, P1-4 and P1-5 each register the code they first report, in this order, so that the registry lines come in the order of S1487. They touch different functions of `sema.c` and `estimate.c` but the same files, so they run one after another.
- P2-1 needs Phase 1; P2-2 can start after P1-5; P2-3, P2-4 and P2-5 come last, in this order.

---

## 8. Checks handed to the user

- Whether the Japanese messages of `ASM010`, `EST001` and `EST002` read naturally to a cook (their arguments and their rendering are checked by S1491 and S1496) — Reason a command cannot decide: whether wording is natural is a judgment of a reader.
- Whether the volume rule of D209 matches what a cook calls a soup for dishes that the goldens of S1481–S1484 do not cover — Reason a command cannot decide: the rule is a model; a command checks that it is applied, not that it is right about food that no test states.
- Each push — Reason a command cannot decide: a push publishes, which the user decides (D200). On 2026-12-05 the user allowed the pushes of this work without asking each time.

---

## 9. Facts to record during the work

- P0-2: the commit of `es-start`; the goals that pass and fail there; the counts of `tests/es/counts-at-start.txt`.
- P0-3 and later: each standing goal that this plan changes: `| goal | change | commit | reason |`.
- Each task: mutation checks, one line each: `- Mutation check: <test> — <S item>, <way to break>: <how it failed>. Restored: pass`.
- Each task: tests that pass when added, with their line in `scripts/red-first-exceptions.txt`.
- P2-1: the number of changed outputs per reason.
- P2-3: `- Coverage audit: <k> findings, <m> taken`, and each finding not taken with its reason.
- P1-6 and P2-4: the gate results.
- P2-5: `- Retired goals: <date>, <commit>`, then each goal of D213 with its successor, and the goals removed without one.
- To confirm in P1-1: whether `extend` declarations are resolved before the definitions they extend are checked (the order `extend action` uses). If an `extend ingredient` needs a stage of its own, the change is described to the user first.
- To confirm in P1-2: that the list of the diagnostics of the schedule (§0) is complete; a code outside it that differs between on and off fails `G-ES-LAYER` and is reported to the user before the list grows.
- To confirm in P1-3: that every `until:` estimate of `tests/es/until-at-start.txt` is reproduced except the `written-size` ones and those of changed inputs; each other difference is reported to the user before a golden is rewritten.
- To confirm in P1-4: that every action of `std` that heats has an effect on `doneness`, so that S1473 leaves out only steps that do not heat; an action that heats without one is reported to the user.

### Records

- P0-2 (2026-12-05): `es-start` is `9c2ec78`. `ozen` was built by hand (`build/manual-build.sh`, gcc release; this machine has no CMake), and the goals that read CI read the run that covers `9c2ec78`.
  - Goals that pass at `es-start` (81): every goal of `scripts/goals.sh --list` except the ten below.
  - Goals that fail at `es-start` (10): `G-CORE-DETERMINISM`, `G-PLAT-ANDROID`, `G-PLAT-CI`, `G-PLAT-IOS`, `G-PLAT-WASM`, `G-REND-BROWSER-SAFE` and `G-REPO-TOOLS-CI` (no successful CI run of their jobs covers `9c2ec78`); `G-CORE-FUZZ` (needs the fuzz build); `G-REPO-RELEASE-PUBLISHED` (`v0.3.0` is not published); `G-VOCAB-TESTS` (`Ran = fx + py`: got 122, want 17, as at the end of the restructure).
  - `tests/es/counts-at-start.txt`: 1156 golden inputs, 26 sample runs, 19 estimated steps. `tests/es/ir-at-start/` holds 1182 files; `tests/es/data-at-start.txt` holds 27 values, 16 of which `tools/stdcheck/provenance.py` counts.
  - `until-at-start.txt` was made with a copy of `core/src/sema.c` that reported each estimated range on its step (the copy is not committed). 3 of the 19 steps run with `--record` (`record/origin-argument`, `record/origin-duration`, `record/schedule-estimate`): at `es-start` the record checks use the estimate when the ingredient has heating data, and report `SCH012` only without data or for a vague value or a cue. S1443 makes all of them `SCH012`; its "as today" holds only for the cases of F4. These 3 steps are the differences of the record checks that P1-3 reports (reported to the user on 2026-12-05, before any golden was rewritten).
- P0-3 (2026-12-05): the goals of §5 are `goal_G_ES_*` in `scripts/goals.sh`. Two outputs that §5 left unnamed are fixed: the second command of `G-ES-LAYER` prints `ir-base: <n> same, 0 differ, <c> changed inputs` (it compares the IR with the estimates on, the times of the `until:` steps without a written time left out, since `G-ES-UNTIL-SAME` compares those), and `G-ES-UNTIL-SAME` counts the steps run with `--record` apart as `<r> record checks` (the 3 steps of P0-2, which S1443 leaves without an estimate). `scripts/check-golden-accounted.py` and its self-test are restored from `4c39109^` with `--reasons FILE` in place of the fixed reasons.
- P1-1 (2026-12-05): commits `5269f06` (the tests, red) to `1d2132b`.
  - The question of P1-1: `extend ingredient` is resolved like `extend action`, by `bind_extended` while the bodies are resolved; its section joins the project in `collect_sections` (`core/src/resolve.c`), after the bodies are resolved and before the definition stage checks them, so neither needed a stage of its own. Inline sections are collected first, then the `extend` declarations in module order.
  - Reasons that D212 does not name: the line `estimates: "0.1.0"` that S1431 adds to the bundle header changes the 12 outputs of `tests/golden/bundle/`; they are listed with `estimates-line`, the reason of the other line that shows the version of the estimates. `api/local-not-listed.out` (the moved definitions of `std` and the entries of the package) is listed with `registry-list`. `tests/props/bundle_roundtrip.py` also reads the bundle goldens of `tests/golden/estimates/` (the round trip of S1431): `input-changed`. `tests/cli/lr-debug-fields.sh` and `core/tests/unit/stdcheck/stdcheck_test.c` change with `removed-syntax`; the unit test now defines an empty estimates table too, since the linker otherwise takes the real package, whose `extend` declarations name ingredients that the test's `std` lacks.
  - Waiting for P1-2: the run of `cgolden/estimates/section-heating-keys` with the estimates off (the flag does not exist yet), and the last check of `G-ES-PACKAGE` (the version printed needs the JSON field and `json-unused`); its other five checks pass.
  - Goals: `G-ES-FIELDS`, `G-ES-LANG-ITEMS`, `G-ES-ACCOUNTED` (18 changed outputs, 18 listed) and `G-ES-SCOPE` pass; `G-ES-MOVED`'s second check gives 0. `G-CORE-CURRENT-SYNTAX`, `G-STD-CHECK`, `G-STD-PROVENANCE`, `G-STD-SOURCES`, `G-CORE-STD-EMBED`, `G-CORE-GRAMMAR`, `G-CORE-PROPS`, `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES`, `G-REPO-SELFTESTS`, `G-REPO-SEPARATION` and the lint goals pass. `G-CORE-GOLDEN --local`: 1173 passed for `core-gcc-release`; the other three configurations need CMake, which this machine lacks, so a hand build with gcc and `-fsanitize=address,undefined` and one with clang `-O2` ran the 1173 goldens instead, all passed. `G-CLI-TESTS --local`: 49 cases, 1 failed, `init-rebuild`, which runs CMake. The unit tests, built by hand: 25 pass, and `std_check_other_std` passes when linked against a static library.
  - Standing goals changed:

    | goal | change | commit | reason |
    | --- | --- | --- | --- |
    | `G-CORE-LANG-ITEMS` | `check-lang-items.py` reads `--std stdlib --std estimates` | `7fbfd3b` | S1432: names that the core reads are declared in the package |
    | `G-REPO-SPDX` | `scripts/check-spdx.sh` gives `estimates/*.ozen` the code license | `e90c9bd` | S1504 |
    | `G-DOCS-STRUCTURE`, `G-DOCS-LINKS`, `G-DOCS-ENGLISH` | `$DOCS` lists `estimates/README.md` | `1d2132b` | S1505 |

  - Tests that pass when added: none.
  - Mutation check: `cli/es-embedded`, `G-ES-PACKAGE` — S1411, `estimates/ingredients.ozen` left out of the embedding: the CLI test failed (the embedded package differs from `estimates/`) and `G-ES-PACKAGE` failed its embedding check. Restored: pass
  - Mutation check: `G-ES-MOVED` — S1413, `enum Hardness` kept in `stdlib/prelude.ozen`: the check `model data in stdlib/` failed. Restored: pass
  - Mutation check: `G-ES-PACKAGE` (`check-estimates-data.py`) — S1414, `Onion`'s `soften` changed to `5..11 min` and `direct` of `Cabbage`'s `simmer` dropped: `same: 27 values, 2 differ`. Restored: pass
  - Mutation check: `cgolden/estimates/section-inline` — S1415, inline sections not collected: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/section-unknown-field` — S1415, any field accepted in the section: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/section-heating-keys` — S1416, the keys of `heating` not checked inside the section: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/section-dims`, `cgolden/estimates/section-hardness-value` — S1417, the field types not checked inside the section: each golden: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/section-source` — S1418, only `props` taken as a target of `@source`: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/extend-ingredient` — S1419, `extend ingredient` applied only in the package: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/extend-other-field` — S1420, `props` accepted in `extend ingredient`: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/extend-undefined` — S1421, an unknown target of `extend ingredient` accepted silently: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/extend-twice`, `cgolden/estimates/inline-and-extend` — S1422, the later section of the same side kept without `NAM004`: each golden: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/extend-override` — S1423, the package's section kept over the user's: golden: 0 passed, 1 failed (a first mutation that only skipped the replacement left the golden passing, since the user's section is collected first; the record is of the mutation that keeps the package's section in either order). Restored: pass
  - Mutation check: `cgolden/removed/props-heating`, `cgolden/removed/props-hardness` — S1424, `SYN018` not reported and the fields skipped: each golden: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `G-ES-FIELDS` — S1425, `heating` kept in `fields.def` under `ingredient.props`: the check `props fields gone` failed. Restored: pass
  - Mutation check: `cgolden/estimates/definitions-section` — S1426, `extend ingredient` left out of `debug definitions`: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `G-ES-PACKAGE` (provenance) — S1427, the `@source` of `Onion`'s `simmer` `heatUp` dropped: the check `provenance` failed. Restored: pass
  - Mutation check: `G-ES-PACKAGE` (sources) — S1428, the old keys `ingredients.*.props.heating.*` kept in the search log: the check `sources` failed. Restored: pass
  - Mutation check: `G-ES-PACKAGE` (std-check) — S1429, `hardness: crunchy` put in the package: the check `std-check` failed. Restored: pass
  - Mutation check: `cgolden/estimates/package-name-reserved` — S1430, only `std` reserved: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `cgolden/estimates/bundle-extend` — S1431, the user's `extend ingredient` dropped from the bundle: golden: 0 passed, 1 failed. Restored: pass
  - Mutation check: `G-ES-LANG-ITEMS` — S1432, `check-lang-items.py` given only `--std stdlib`: both checks failed (four names not declared). Restored: pass
  - Mutation check: `G-ES-DOCS` — S1503, the section `Version` removed from `estimates/README.md`: the check `version in estimates/README.md` failed. Restored: pass
  - Mutation check: `G-ES-DOCS` — S1504, `estimates/` left out of the license table: the check `license row` failed. Restored: pass
  - Mutation check: `G-ES-DOCS` — S1505, `estimates/README.md` left out of `$DOCS`: the check `DOCS` failed. Restored: pass
  - Mutation check: `cli/lr-debug-fields`, `G-ES-FIELDS` — S1507, the count 63 kept: the CLI test failed (`number of fields: got '64', want '63'`) and `G-ES-FIELDS` failed its check `field count`. Restored: pass

- P1-2 (2026-12-05): commits `d0e2203` to `9b1c109`; the tests, red, are `50d63e1`.
  - The question of P1-2: no code is registered to the stage yet, so every golden and sample run gives the same output with the estimates on and off (`layer: 1206 inputs, 0 differ`), and no diagnostic outside the list of §0 can differ yet. The list is confirmed again in P1-3, when `ASM010` moves into the stage; a code outside it that differs then is reported to the user before the list grows.
  - Choices that the plan leaves open: the flag goes into the settings, as `--strict` does, so it replaces the field without raising the level, and `ozen debug options` prints it in the block of the condition flags. The version of the package is read right after parsing, before a syntax error stops the load, so the JSON field always carries it. `scripts/run-golden.sh` runs each leading `// args:` line of a golden (each line of a folder's `args`), so that one golden compares the estimates on and off; the JSON and SARIF runs use the first line. `scripts/check-estimates-layer.py` removes every diagnostic of the schedule from a run that reports an `ASM010`, and takes the exit status with the estimates off from the output it expects (an `EST` diagnostic raised to an error by `--deny` no longer counts, S1405). The hook of the stage after each dish is left to P1-3, where it first does something.
  - Reasons that D212 does not name: the SARIF outputs are listed with `schema-version`, since the run property follows the schema; `api/types-json.out` and `bounds/types-json-exclusive.out` with `options-field`. `tests/props/irprops.py`, `core/tests/unit/test_api.c` and `core/tests/unit/tests.def` are listed in `tests/es/changed-tests.txt` with `options-field`. The fixture of `scripts/test-check-record-origins.sh` moves to schema version 3 with the field `estimates`, as `1787fc6` did for version 2.
  - Waiting for P1-3: `G-ES-SCHEMA`'s check of the origin `estimate`; `G-ES-API`'s second input of `bindings/inputs.txt` (`until-estimated.ozen`, 1 of 2 listed) and the part of `api_estimates_off` that expects `SCH012` and no `ASM010` (P1-2 checks `on` in the JSON with and without the options text); `G-ES-GOLDEN`'s count of the goldens of §5.2 and `G-ES-PHRASES`' three phrases of the codes.
  - Goals: `G-ES-LAYER` (`layer: 1206 inputs, 0 differ`, `ir-base: 1160 same, 0 differ, 46 changed inputs`, the self-test 22 cases, 0 failed), `G-ES-FORMATS`, `G-ES-TOOLS`, `G-ES-ACCOUNTED` (63 changed outputs, 63 listed), `G-ES-SCOPE`, `G-API-SCHEMA`, `G-API-SARIF`, `G-API-FORMATS`, `G-REND-TESTS` (89 tests), `G-CORE-LANG-ITEMS`, `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES`, `G-REPO-SELFTESTS` and the lint goals pass; `G-ES-PACKAGE` now passes all six checks. `G-CORE-GOLDEN --local`: 1180 passed for `core-gcc-release`. `G-CLI-TESTS --local`: 53 cases, 1 failed, `init-rebuild`, which runs CMake. The unit tests, built by hand (CMake and ctest are missing): 26 pass, and with `-fsanitize=address,undefined` all pass but `arena_poison_detects`, which CMake marks `WILL_FAIL` under the sanitizers.
  - Standing goals changed:

    | goal | change | commit | reason |
    | --- | --- | --- | --- |
    | `G-CORE-GOLDEN` | `run-golden.sh` runs each args line of a golden and prints each run's exit status | `d0e2203` | goldens that compare the estimates on and off; a golden with one args line gives the same output |
    | `G-API-FORMATS`, `G-API-IR-INVARIANT`, `G-CORE-PROPS` | `check-format-same.py`, `check-ir-invariant.py` and `irprops.py` know `--estimates` as a flag with a value | `4eae418` | S1468 |
    | `G-REPO-SELFTESTS` | `selftests.txt` lists `check-estimates-layer.py`; the fixture of `test-check-record-origins.sh` is at schema version 3 | `8a7efb7`, `dbbc7c1` | S1403, S1459 |

  - Tests that pass when added: none. Each added golden, CLI test and renderer test failed against the code of `50d63e1`, built by hand (`check-red-first.sh` builds with CMake).
  - `scripts/check-red-first.sh` runs a CLI test with `scripts/run-cli-tests.sh OZEN DIR --only NAME`, but the runner takes only two arguments and exits 2 with its usage, so `G-REPO-RED-FIRST` counts every CLI test as red. The four CLI tests of P1-2 were run directly against a build of `50d63e1`: each failed. The defect is older than this plan and is reported to the user, not fixed here.
  - Mutation check: `G-ES-LAYER` — S1403, `TYP014` dropped in `ozni_diag_add` when the estimates are off: `layer: 1206 inputs, 5 differ`, each `missing with the estimates off: error TYP014`. Restored: pass
  - Mutation check: `cgolden/estimates/package-visible` — S1412, the package embedded only when on: golden: 0 passed, 1 failed (`NAM001 undefined ["Hardness"]` with the estimates off). Restored: pass
  - Mutation check: `cgolden/estimates/json-off`, `G-ES-SCHEMA` — S1458, the field written only when on: the golden failed (no field `estimates`) and `G-ES-SCHEMA` failed its check `schema goals`. Restored: pass
  - Mutation check: `G-ES-SCHEMA` — S1459, `const: 2` kept in the schema: the checks `schema goals` and `schema version and required estimates` failed. Restored: pass
  - Mutation check: `cgolden/estimates/sarif` — S1460, the object written only into JSON: golden: 0 passed, 1 failed (no `properties` in the run). Restored: pass
  - Mutation check: `cli/es-flag-values` — S1461, on only when the flag says `on`: `no flag: got 'false', want 'true'`. Restored: pass
  - Mutation check: `cli/es-flag-commands` — S1462, the flag honoured only in `check`: `build: got 'true', want 'false'`. Restored: pass
  - Mutation check: `cgolden/estimates/options-flag-wins` — S1463, the field read over the flag: golden: 0 passed, 1 failed (each run followed the field instead of the flag). Restored: pass
  - Mutation check: `cgolden/estimates/options-field-type` — S1464, the field typed `DiagnosticName?`, which takes any name (`std` has no string type): golden: 0 passed, 1 failed (`TYP015 type` in place of `TYP013 axisValue ["EstimatesMode", "maybe"]`). Restored: pass
  - Mutation check: `cli/es-flag-values` — S1465, any value of the flag taken as on: `status of --estimates perhaps: got '0', want '2'`. Restored: pass
  - Mutation check: `cli/es-debug-options` — S1466, the field left out of `debug options`: the block was printed without `estimates: off`. Restored: pass
  - Mutation check: `cli/es-usage` — S1467, the flag left out of the usage text: `usage lacks --estimates on|off`. Restored: pass
  - Mutation check: `G-ES-TOOLS` — S1468, `--estimates` left out of `VALUED`: `G-REPO-SELFTESTS` failed (`test-check-format-same.sh`, 13 cases, 1 failed, and `test-check-estimates-layer.sh`). Restored: pass
  - Mutation check: `rtest/settings-form-estimates` — S1494, `field-estimates` left out of `ja.ftl`: the renderer test failed (`# fail 1`). Restored: pass
  - Mutation check: `G-ES-API` (`api_estimates_off`) — S1497, the options field not read: `CHECK failed: off != nullptr && strstr(off, "\"estimates\":{\"on\":false,") != nullptr`. Restored: pass
  - Mutation check: `G-ES-API` — S1498, `options-off` left out of `bindings/inputs.txt`: the check `bindings inputs` counted 0 (1 is listed until P1-3 adds `until-estimated`). Restored: pass
- P1-3 (2026-12-05): commits `cbc277c` (the tests, red) to `6e5d809`.
  - The question of P1-3: every `until:` estimate of `tests/es/until-at-start.txt` is reproduced (`until-same: 14 same, 0 differ, 0 written-size, 2 changed inputs, 3 record checks`); no difference was left to report. The list of the diagnostics of the schedule (§0), which P1-2 left to confirm again: with `ASM010` in the stage, `G-ES-LAYER` finds no code outside the list, `SCH012` and the stage's own codes that differs between on and off (`layer: 1235 inputs, 0 differ`).
  - Choices that the plan leaves open: which steps are estimated is kept in a table of IR indexes of the checking, not in `ozni_ir_node`, whose size `core/tests/unit/test_ir.c` fixes at 88 bytes. `schedule_dish` marks each schedule diagnostic of a dish that has an estimated step, and `core/src/levels.c` lowers a marked diagnostic one step after the levels are applied (an error to a warning, a warning to an info). An `@expect` whose selector names a code of the stage gives no `NAM018` when the estimates are off. `SYN018` for `heating` is reported by the parser, for a call written directly or after `|>`. The note of `ASM010` in the schedule view is in the section of notes (`NOTE_DIAGS`), and its argument kinds are `action`, `duration` and `model`.
  - An input of §5.2 that changed: `cgolden/estimates/cut-recut` cuts `cut(rollCut, 10 mm)` then `cut(biteSize)` (25 mm), since `cut(dice, 10 mm)` then `cut(roughChop)` is `TYP007` (a coarser cut after a finer one).
  - Goals changed in §5 (`bc4c46d`): `G-ES-REND` counts the names of the three codes in `renderers/lib/names.mjs`, since its argument kinds are keyed by name, not by code; `G-ES-DIAG` leaves out of its count of `SCH004` and `TYP022` the lines of a registry listing (`estimates/definitions-section.out` lists every code, retired ones included).
  - The layer checker (`scripts/check-estimates-layer.py`): `--until-base` and the rows of `G-ES-UNTIL-SAME` (`60396ef`); in `--ir-base`, a step that `es-start` reported as `TYP022` may show the time `?` now; a step whose `ASM010` is hidden by `@allow` or `@expect` may lose its time with the estimates off, with one `SCH012` for each such step (`60396ef`); and the error counts and exit statuses of `check` and of `debug schedule` are compared, since `check` computes no schedule and the comparison never saw `SCH005` (`6b18a9b`, found by the mutation of S1405 below).
  - S1435 cannot be broken: the components of the input of a step are flattened (`gather`), so a mixture inside the input reaches the estimate as its leaves, as at `es-start` (`until-nested` gives `180..1080 s`, the hull of the onion, the carrot and the egg). The mutation that reads the first leaf of a nested component changes no output.
  - Waiting for P1-4 and P1-5: `G-ES-REND`'s names (1 of 3), `G-ES-PHRASES` (2 of 4 in each language), `G-ES-DIAG`'s lines after `ASM009`, its count of retired codes (8 of 9), the two golden lines with `SCH004` (`estimates/section-inline`, `hardness-order-warn`) and the row of `softBeforeHard`; `G-ES-MOVED`'s words `hardness` and `Hardness` (3 in `sema.c`, 2 of 4 in `estimate.c`). Waiting for P1-6: `G-ES-GOLDEN`'s count of the goldens of §5.2. Waiting for P2-1: `cli/es-sample-t2` (`G-ES-CLI`, 6 of 7).
  - Goals: `G-ES-ORACLE` (`oracle: 49 cases, 0 differ`, the self-test 8 cases, 0 failed), `G-ES-UNTIL-SAME`, `G-ES-LAYER` (`layer: 1235 inputs, 0 differ`, `ir-base: 1156 same, 0 differ, 79 changed inputs`, the self-test 43 cases, 0 failed), `G-ES-SCHEMA`, `G-ES-ACCOUNTED` (88 changed outputs, 88 listed), `G-ES-TOOLS`, `G-ES-FORMATS`, `G-ES-PACKAGE`, `G-ES-SCOPE`, `G-ES-COVERAGE`, `G-API-SCHEMA`, `G-API-SARIF`, `G-API-FORMATS`, `G-API-IR-INVARIANT`, `G-CORE-PROPS`, `G-REND-TESTS` (90 tests), `G-REND-PHRASES-RENDER`, `G-REPO-SELFTESTS` (62 scripts), `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES`, `G-CORE-LANG-ITEMS`, `G-CORE-CURRENT-SYNTAX`, `G-STD-CHECK`, `G-SAMPLE-CHECK` and the lint goals pass. `G-CORE-GOLDEN --local`: 1209 passed for `core-gcc-release`. `G-CLI-TESTS --local`: 54 cases, 1 failed, `init-rebuild`, which runs CMake. The unit tests, built by hand: 26 pass (`span_nesting` given the golden inputs, as CMake gives them).
  - Standing goals changed:

    | goal | change | commit | reason |
    | --- | --- | --- | --- |
    | `G-API-SCHEMA` | `check-record-origins.py` runs each input with and without `--record`, and reads the origins seen from the run without | `876f6d3` | S1445: the origin `estimate` is given only with the record checks off |
    | `G-REPO-SELFTESTS` | `selftests.txt` lists `es-oracle.py` with `test-es-oracle.sh` | `90e1858` | S1434, S1437 |

  - Tests that pass when added: the goldens of `95248a4` (`estimates/until-timed`, `until-target`, `schedule-kept`, `builtins-other`) pin S1433, S1444, S1410 and S1447, which hold before the move; their line is in `scripts/red-first-exceptions.txt` (`8596c7f`). Each other added golden, `cli/es-line-build` and `rtest/schedule-estimated-note` failed against the code of `185966b`, built by hand; the CLI test was run directly, as in P1-2.
  - Mutation check: `G-ES-LAYER` — S1404, the cut of each output of an estimated step shown as `cut(estimated)` when the estimates are on: `layer: 1235 inputs, 21 differ`, each `debug ir differs` (`until/model-done`, `samples/T2` and the goldens of `estimates/`). Restored: pass
  - Mutation check: `G-ES-LAYER` — S1405, `SCH005` left out of the lower levels: at first `layer: 1235 inputs, 0 differ`, since `check` computes no schedule and the checker took the errors with the estimates off from the output with them on; with the comparison of `6b18a9b`: `tests/golden/estimates/schedule-lowered.ozen: debug schedule has 1 errors with the estimates on and 0 off`, `1 differ`. Restored: pass
  - Mutation check: `cgolden/estimates/expect-off` — S1408, an `@expect` of an estimates code checked when off: golden: 0 passed, 1 failed (`NAM018 expectUnfulfilled ["estimatedDuration"]` with the estimates off). Restored: pass
  - Mutation check: `cgolden/estimates/schedule-lowered` — S1409, only `SCH005` lowered: golden: 0 passed, 1 failed (`SCH010` a warning). Restored: pass
  - Mutation check: `cgolden/estimates/schedule-kept` — S1410, every schedule diagnostic lowered: golden: 0 passed, 1 failed (`SCH005` a warning, `SCH010` an info, exit 0). Restored: pass
  - Mutation check: `cgolden/estimates/until-timed` — S1433, the estimate made even with a written time: golden: 0 passed, 1 failed (`ASM010 ["simmer", "480..900 s", "heating"]` and the `estimates` line). Restored: pass
  - Mutation check: `cgolden/estimates/until-estimated`, `G-ES-ORACLE`, `G-ES-UNTIL-SAME` — S1434, the exponent 1: the golden passes (its cut, 10 mm, is the onion's `at`, where both exponents agree); `oracle: 49 cases, 35 differ`; `until-same: 13 same, 1 differ` (`until/model-done`: `660..1200 s`, `1020..1800 s at es-start`). Restored: pass
  - Mutation check: `cgolden/estimates/until-mixture-hull`, `cgolden/estimates/until-stage-value`, `cgolden/estimates/until-uncut` — S1434, the first component taken instead of the hull: `until-mixture-hull` failed (`480..900 s` for `480..1080 s`); the formula used for `par`: `until-stage-value` failed (the onion's `par` estimated as `480..900 s` instead of `SCH012`); an uncut component given no estimate: `until-uncut` failed (`SCH012`). Restored: pass
  - Mutation check: `cgolden/estimates/until-nested` — S1435, the first leaf of a nested component read: the golden passes, and so does every golden (`golden: 1209 passed, 0 failed`), since the components are flattened before the estimate (above): an equivalent mutation. Restored: pass
  - Mutation check: `cgolden/estimates/until-estimated` — S1436, the range in minutes: golden: 0 passed, 1 failed (`8..15 min`). Restored: pass
  - Mutation check: `cgolden/estimates/until-fraction`, `G-ES-ORACLE` — S1437, both ends rounded down: the golden passes (`747` is whole); `oracle: 49 cases, 19 differ` (for example `855..1282 s` for `855..1283 s`). Restored: pass
  - Mutation check: `cgolden/estimates/until-off` — S1438, the estimate made when off: golden: 0 passed, 1 failed (a schedule and `SCH009` with the estimates off, no `SCH012`). Restored: pass
  - Mutation check: `cgolden/estimates/until-no-data` — S1439, `TYP022` reported again without data: golden: 0 passed, 1 failed (`error TYP022 untilTime`, exit 1). Restored: pass
  - Mutation check: `cgolden/estimates/until-vague-no-time` — S1440, the error kept for a vague value: golden: 0 passed, 1 failed (`error TYP022`, exit 1). Restored: pass
  - Mutation check: `cgolden/estimates/until-cue-no-time` — S1441, the error kept for a cue: golden: 0 passed, 1 failed (`error TYP022`, exit 1). Restored: pass
  - Mutation check: `G-ES-DIAG` — S1442, `TYP022` left out of the retired list: the checks `registry goals` (`G-CORE-DIAG-REGISTRY`) and `retired codes` (7) failed. Restored: pass (the checks that wait for P1-4 fail as before)
  - Mutation check: `cgolden/estimates/until-record` — S1443, the estimate made in record mode: golden: 0 passed, 1 failed (`ASM010` in place of `SCH012`). Restored: pass
  - Mutation check: `cgolden/estimates/until-target` — S1444, the target check dropped: golden: 0 passed, 1 failed (no `TYP023`, exit 0). Restored: pass
  - Mutation check: `cgolden/estimates/until-record-origin` — S1445, the origin `definition` kept: golden: 0 passed, 1 failed (`duration %4 definition`). Restored: pass
  - Mutation check: `cgolden/removed/heating-builtin` — S1446, `heating` kept in the built-in table and no `SYN018` from the parser: golden: 0 passed, 1 failed (`TYP001 dimension` in place of `SYN018`). Restored: pass
  - Mutation check: `cgolden/estimates/builtins-other` — S1447, `split` removed from the built-in table too: golden: 0 passed, 1 failed (the IR of `split` and the steps after it). Restored: pass
  - Mutation check: `cgolden/estimates/cut-written`, `G-ES-ORACLE` — S1448, `nominalCutSize` read before the written size: the golden failed (`1920..3300 s`); `oracle: 49 cases, 8 differ`. Restored: pass
  - Mutation check: `cgolden/estimates/cut-explicit-default` — S1449, a written size of 3 mm taken as not written: golden: 0 passed, 1 failed (`1920..3300 s`). Restored: pass
  - Mutation check: `cgolden/estimates/cut-named-size` — S1450, only positional sizes marked as written: golden: 0 passed, 1 failed (`1920..3300 s`). Restored: pass
  - Mutation check: `cgolden/estimates/cut-nominal`, `cgolden/estimates/cut-default` — S1451, the flag set always: `cut-nominal` failed (`316..627 s`); `cut-default` passes, since its style has no nominal size. Restored: pass
  - Mutation check: `cgolden/estimates/cut-recut` — S1452, the flag of the first cut kept: golden: 0 passed, 1 failed (`316..627 s`). Restored: pass
  - Mutation check: `cgolden/estimates/cut-through-make` — S1453, the flag lost when `make` returns a value: golden: 0 passed, 1 failed (each of the three steps after `make`). Restored: pass
  - Mutation check: `cgolden/estimates/cut-type-same` — S1454, the nominal size shown in the type of a cut without a size: golden: 0 passed, 1 failed (`cut(rollCut, 25 mm)`). Restored: pass
  - Mutation check: `cli/es-line-build` — S1455, the line left out of the text that `ozen build` writes: `FAIL: estimates lines: got '0', want '1'`. Restored: pass
  - Mutation check: `cgolden/estimates/json-unused`, `cgolden/estimates/until-off`, `cgolden/estimates/line-allowed` — S1457, the line printed always: each golden failed (`estimates version=0.1.0 sources=` and, with `@allow`, `sources=provisional,unsourced`). Restored: pass
  - Mutation check: `rtest/schedule-estimated-note` — S1495, `estimatedDuration` left out of `NOTE_DIAGS`: the renderer test failed (`# fail 1`). Restored: pass
  - Mutation check: `G-ES-REND` (`G-REND-PHRASES-RENDER`) — S1496, `diag-estimated-duration` left out of `ja.ftl`: `render-phrases: 26 samples × 2 languages, 6 fallbacks, 0 fluent errors, 0 unresolved, 42 identifiers`. Restored: pass
- P1-4 (2026-12-05): commits `bafd918` (the tests, red) to `5816061`.
  - The question of P1-4: three actions of `std` heat without an effect on `doneness`: `cookRice` (`RiceCooking`, output `CookedRice`), `dissolve` (`HeatSource<stovetop>`, output `x`) and `warm` (`HeatSource<microwave>` and its other variants, output `x`). S1473 leaves their steps out of `EST001`; this is reported to the user, and no action is changed by this plan.
  - Choices that the plan leaves open: the check runs where the values of a step are combined, as `SCH004` did, and only when the output type of the action sets the ordered axis `doneness`. The order of the values of `Hardness` is the order of the enum's declaration, so the core names no value of it; the language items `soft` and `hard` are removed, and `Hardness` says how its order is read. The sources of `estimates/` that a check reads are kept in one type for `until:` and the order (`ozni_est_sources`), and `ozni_estimates_note` adds them to the `estimates` line when a diagnostic is reported. `scripts/check-diag-registry.sh` accepts the category `EST` (`46b3c69`). The example of `core/tests/severity-examples.txt` keeps its words from the concept and names `EST:unevenAddition`.
  - Goals: `G-ES-MOVED` (0, 0, 4), `G-ES-LAYER` (`layer: 1248 inputs, 0 differ`, `ir-base: 1156 same, 0 differ, 92 changed inputs`), `G-ES-UNTIL-SAME`, `G-ES-ORACLE`, `G-ES-ACCOUNTED` (89 changed outputs, 89 listed), `G-SAMPLE-CHECK` (no sample changes), `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND`, `G-TYPE-SEVERITY-TABLE`, `G-CORE-LANG-ITEMS`, `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES`, `G-REPO-SELFTESTS`, `G-REND-TESTS`, `G-REND-PHRASES-RENDER`, `G-API-SCHEMA`, `G-API-SARIF`, `G-API-FORMATS`, `G-API-IR-INVARIANT`, `G-CORE-PROPS`, `G-ES-PACKAGE`, `G-ES-TOOLS`, `G-STD-CHECK`, `G-CORE-CURRENT-SYNTAX` and the lint goals pass; `G-ES-DIAG` passes all its checks but the line of `EST002`. The goldens: 1222 passed. The unit tests, built by hand: 26 pass.
  - Waiting for P1-5: `G-ES-DIAG`'s line of `EST002`, `G-ES-PHRASES` (3 of 4 in each language) and `G-ES-REND`'s names (2 of 3).
  - Standing goals changed:

    | goal | change | commit | reason |
    | --- | --- | --- | --- |
    | `G-CORE-DIAG-REGISTRY` | `check-diag-registry.sh` accepts the category `EST` | `46b3c69` | S1488 |

  - Tests that pass when added: `estimates/order-equal` and `estimates/order-no-hardness` (`79cea81`) pin S1471 and S1472, which hold before the move; their line is in `scripts/red-first-exceptions.txt` (`5816061`). The other eleven goldens of `bafd918` failed against the code of `666d106`.
  - Mutation check: `G-ES-MOVED` — S1402, `hardness_of` left in `sema.c`: `model words in sema.c: got '1', want '0'`. Restored: pass
  - Mutation check: `G-ES-DIAG` — S1406, `EST001` registered as `ERROR`: the checks `EST codes that are errors` (1), `registry goals` and the lines after `ASM009` failed. Restored: pass (the line of `EST002` fails as before)
  - Mutation check: `cgolden/estimates/order-off`, `G-ES-LAYER` — S1407, the order checked when off: the golden failed (`EST001 ["Cabbage", "Carrot"]` with the estimates off); `layer: 1248 inputs, 12 differ` (for example `estimates/order-once`, `section-inline` and `sched/hardness-order-warn`, each reported with the estimates off). `liquid-off` is P1-5's. Restored: pass
  - Mutation check: `cgolden/estimates/json-on`, `cgolden/estimates/line-unsourced` — S1456, the source of the density of the leaf noted with its hardness: `json-on` passes (it reports no order); `line-unsourced` failed (`sources=provisional,unsourced`). Restored: pass
  - Mutation check: `cgolden/estimates/order-direct` — S1469, the arguments swapped: golden: 0 passed, 1 failed (`["Carrot", "Cabbage"]`). Restored: pass
  - Mutation check: `cgolden/estimates/order-medium` — S1470, only the softest and the hardest compared: golden: 0 passed, 1 failed (no `EST001` for the onion and the carrot). Restored: pass
  - Mutation check: `cgolden/estimates/order-equal` — S1471, `>=` in place of `>`: golden: 0 passed, 1 failed (`EST001 ["Carrot", "Potato"]`). Restored: pass
  - Mutation check: `cgolden/estimates/order-no-hardness` — S1472, a missing hardness read as the softest: golden: 0 passed, 1 failed (`EST001 ["Tofu", "Carrot"]`). Restored: pass
  - Mutation check: `cgolden/estimates/order-no-heat` — S1473, every combining step checked: golden: 0 passed, 1 failed (`EST001` on a step whose output sets no `doneness`). Restored: pass
  - Mutation check: `cgolden/estimates/order-once` — S1474, every pair reported (the raw leaf marked heated and the order asked again): golden: 0 passed, 1 failed (a second `EST001 ["Cabbage", "Potato"]`); the last pair reported (the search not stopped at the first): golden: 0 passed, 1 failed (`["Onion", "Potato"]` and `sources=` with no source). Restored: pass
  - Mutation check: `cgolden/estimates/order-leaves` — S1475, only the values passed compared, not their leaves: golden: 0 passed, 1 failed (no `EST001`). Restored: pass
  - Mutation check: `cgolden/estimates/order-deny`, `cgolden/estimates/order-deny-options`, `cgolden/estimates/order-deny-flag` — S1476, the severity of `EST` codes fixed at their base: each golden failed (`warning EST001` in place of `error`, exit 0). Restored: pass
  - Mutation check: `cgolden/estimates/order-deny-category` — S1477, `EST` left out of the known categories when off: golden: 0 passed, 1 failed (`NAM017 unknownDiagnostic ["EST"]`, exit 1). Restored: pass
  - Mutation check: `G-ES-DIAG` — S1478, `SCH004` left out of the retired list: the checks `registry goals` and `retired codes` (8) failed. Restored: pass (the line of `EST002` fails as before)
  - Mutation check: `G-ES-DIAG` (`G-CORE-DIAG-REGISTRY`) — S1488, `EST` left out of the categories of `check-diag-registry.sh`: the check `registry goals` failed. Restored: pass (the line of `EST002` fails as before)
  - Mutation check: `G-ES-DIAG` — S1489, `sched/hardness-order-warn.out` left expecting `SCH004`: the checks `golden output lines with SCH004 or TYP022 outside a registry listing` (1) and `registry goals` failed. Restored: pass (the line of `EST002` fails as before)
  - Mutation check: `G-ES-DIAG` (`G-TYPE-SEVERITY-TABLE`) — S1492, the row `TYP:untilTime` kept: the check `retired names in the severity table` (1) failed. Restored: pass (the line of `EST002` fails as before)
- P1-5 (2026-12-05): commits `0f1e0ff` (the tests, red) to `1ece680`.
  - Choices that the plan leaves open: the comparison of the volumes is in `estimate.c` (`ozni_estimate_flow`), which takes, for each leaf, its volume, whether the volume is known and whether the leaf is `Liquid`; `sema.c` computes each volume with `to_volume`, the conversion the language already has (the amount, the mass over `density`, or the count through `unitWeight`), and checks the vessels with the loop of `TYP014`, `vesselOrder` and `dryOnly` included. A composite with no `Liquid` leaf gets nothing. An overlap marks the diagnostic `lowered`, as the schedule does for D214, so `levels.c` lowers it after the levels. `EST002` reads only values of `std` (densities and unit weights), so an output with only `EST002` says `sources=` with no name (S1456). The renderers read the arguments of `EST002` as a name and a vessel (`vessel-*`).
  - The inputs of §5.2: `liquid-maybe` has water 100 ml against onion 70 g (100..140 ml); `liquid-contains` has `Syrup : Sauce` with `contains: { Sugar: 10..20 % }` (100 ml), water 20 ml and sugar 110 ml; `liquid-substituted` is a menu of three people with two `SoupBowl` and four `FlatPlate`, where `KIT004` puts one `FlatPlate` in place.
  - Changed outputs (`a820bf5`, reason `liquid-by-volume`): `composite/assembly-traits`, `composite/traits` and `vessels/soup-flat-plate` lose `TYP014`; each of their composites has a leaf whose volume is unknown (`CookedRice`, `Cabbage` and `Miso` have no density), so `EST002` says nothing. `composite/convert-traits` and `vessels/liquid-vessel-order` keep `TYP014`: what they plate is a single food. The registry listings gain `EST002`.
  - Goals: `G-ES-DIAG`, `G-ES-PHRASES`, `G-ES-REND`, `G-ES-LAYER` (`layer: 1262 inputs, 0 differ`, `ir-base: 1156 same, 0 differ, 106 changed inputs`, the self-test 43 cases, 0 failed), `G-ES-SELFTESTS` (the four checkers), `G-ES-MOVED`, `G-ES-ACCOUNTED` (92 changed outputs, 92 listed), `G-ES-UNTIL-SAME`, `G-ES-ORACLE`, `G-ES-GOLDEN`, `G-ES-SAMPLES`, `G-ES-FIELDS`, `G-ES-LANG-ITEMS`, `G-ES-DECISIONS`, `G-ES-PACKAGE`, `G-ES-TOOLS`, `G-ES-SCHEMA`, `G-ES-FORMATS`, `G-ES-SCOPE`, `G-ES-COVERAGE`, `G-SAMPLE-CHECK` (no sample changes, S1486), `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND`, `G-TYPE-SEVERITY-TABLE`, `G-CORE-LANG-ITEMS`, `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES`, `G-REPO-SELFTESTS` (62 scripts), `G-REPO-SEPARATION`, `G-REPO-RED-FIRST`, `G-REND-TESTS`, `G-REND-PHRASES-RENDER` (0 fallbacks), `G-API-SCHEMA`, `G-API-SARIF`, `G-API-FORMATS`, `G-API-IR-INVARIANT`, `G-CORE-PROPS`, `G-STD-CHECK`, `G-CORE-CURRENT-SYNTAX` and the lint goals pass. The goldens: 1236 passed. The unit tests, built by hand: 26 pass.
  - Waiting for P1-6: `G-CLI-TESTS` and `G-CORE-UNIT` (inside `G-ES-CLI` and `G-ES-API`), which read the CI run after the push. Waiting for P2-1: `cli/es-sample-t2` (`G-ES-CLI` and `G-ES-PLAN-TESTS`). Waiting for Phase 2: `G-ES-DOCS`, `G-ES-VERSION`, `G-ES-AUDIT` and the mutations of the rows of Phase 2.
  - Tests that pass when added: `estimates/liquid-single`, `liquid-single-order` and `liquid-soup-bowl` (`5c724e5`) pin S1479 and S1481, which hold before the move; their line is in `scripts/red-first-exceptions.txt` (`85c8418`). The other eleven goldens and `rtest/names-estimates-args` of `0f1e0ff` failed against the code of `89dd275` (the test, at the line of `EST002`).
  - S1407 for `cgolden/estimates/liquid-off` (its row is recorded in P1-4): the volume rule run when off: the golden failed (`EST002` with the estimates off); `layer: 1262 inputs, 10 differ`, each `reported with the estimates off`.
  - Mutation check: `cgolden/estimates/liquid-single`, `cgolden/estimates/liquid-single-order` — S1479, `TYP014` dropped for single foods: each golden failed (no `TYP014`, exit 0, with the estimates on and off). Restored: pass
  - Mutation check: `cgolden/estimates/liquid-assembly`, `G-ES-LAYER` — S1479, `TYP014` kept for composites (any `Liquid` leaf, as at `es-start`): the golden failed (`error TYP014 ["layered", "FlatPlate"]` in place of `EST002`, exit 1); `layer: 1262 inputs, 0 differ`, since `TYP014` is reported both ways. Restored: pass
  - Mutation check: `cgolden/estimates/liquid-soup`, `cgolden/estimates/liquid-contains` — S1480, only the first `Liquid` leaf counted: `liquid-soup` passes (one `Liquid` leaf); `liquid-contains` failed (no `EST002`: 100 ml against 110 ml). An ingredient with `contains` read as its contents (`Syrup` not `Liquid`): `liquid-soup` passes; `liquid-contains` failed (no `EST002`). Restored: pass
  - Mutation check: `cgolden/estimates/liquid-soup`, `cgolden/estimates/liquid-soup-bowl` — S1481, reported on a vessel with `HoldsLiquid` too: `liquid-soup` passes; `liquid-soup-bowl` failed (`EST002 ["soup", "SoupBowl"]`). Restored: pass
  - Mutation check: `cgolden/estimates/liquid-equal`, `cgolden/estimates/liquid-all-liquid` — S1481, `>` in place of `>=`: `liquid-equal` failed (`info EST002`); `liquid-all-liquid` passes (400 ml against 0). A composite with `R = 0` skipped: `liquid-equal` passes; `liquid-all-liquid` failed (no `EST002`). Restored: pass
  - Mutation check: `cgolden/estimates/liquid-order` — S1482, `dryOnly` ignored: golden: 0 passed, 1 failed (`["soup", "SmallPlate"]` in place of `smallBowl`). Restored: pass
  - Mutation check: `cgolden/estimates/liquid-maybe`, `cgolden/estimates/liquid-maybe-deny` — S1483, an overlap reported at its level: each golden failed (`warning` in place of `info`; `error`, exit 1, under `deny`); an overlap kept an info under `deny`: `liquid-maybe` passes; `liquid-maybe-deny` failed (`info EST002`). Restored: pass
  - Mutation check: `cgolden/estimates/liquid-unknown` — S1484, an unknown volume taken as 0: golden: 0 passed, 1 failed (`EST002 ["fried", "FlatPlate"]`: 10 ml of oil against nothing). Restored: pass
  - Mutation check: `cgolden/estimates/liquid-substituted` — S1485, only the vessel written first checked: golden: 0 passed, 1 failed (no `EST002` for `FlatPlate`). Restored: pass
  - Mutation check: `G-ES-DIAG` — S1487, `EST002` registered before `EST001`: the check `lines after ASM009` failed. Restored: pass
  - Mutation check: `G-ES-PHRASES` — S1490, the Japanese line left out: the checks `ja` (3) and `arguments differ between the languages` (1) failed. Restored: pass
  - Mutation check: `G-ES-PHRASES` — S1491, `$arg2` dropped from the Japanese line: the check `arguments differ between the languages` (1) failed. Restored: pass
  - Mutation check: `rtest/names-estimates-args`, `G-ES-REND` — S1493, `liquidOnDryVessel` left out of `ARG_KINDS`: the test failed (`FlatPlate` in place of `平皿`); `G-ES-REND`'s `renderer goals` and its names (2) failed. Restored: pass
- P1-6 (2026-12-05): the gate, at `bf32172` and then `c7783fb`. Every goal of `scripts/goals.sh --list` (117) was run with `--summary`: 91 passed and 26 failed.
  - Failing as at `es-start` (10): `G-CORE-DETERMINISM`, `G-PLAT-ANDROID`, `G-PLAT-CI`, `G-PLAT-IOS`, `G-PLAT-WASM`, `G-REND-BROWSER-SAFE` and `G-REPO-TOOLS-CI` (their jobs run only on `workflow_dispatch` and tags), `G-CORE-FUZZ` (`fuzz-core: configure failed`, no fuzz build here), `G-REPO-RELEASE-PUBLISHED` (`v0.3.0` is not published) and `G-VOCAB-TESTS` (`Ran = fx + py`: got 122, want 17).
  - Failing because no CI run covered `HEAD` before the push (10): `G-API-EXPORTS`, `G-CLI-TESTS`, `G-CORE-BUILD`, `G-CORE-FLAGS`, `G-CORE-GOLDEN`, `G-CORE-NOGLOBAL`, `G-CORE-OOM`, `G-CORE-UNIT`, `G-PLAT-LINUX` and `G-REPO-TOOLS`, the goals of the job `linux` (`ci/goals.txt`). The user approved the push of the 46 commits from `es-start` to `c7783fb`. The CI run of `c7783fb` (`47460544474`) passed every goal of the job but `G-CLI-TESTS` (`cli: 54 cases, 1 failed`): `cli/init-rebuild` builds from a copy of the sources that lacked `estimates/` (P2-1). With the test fixed in `18ff995`, the run of `18ff995` (`47461629029`) passes all ten (`cli: 55 cases, 0 failed`). So `G-CLI-TESTS`, which passed at `es-start`, failed at the gate and passes after P2-1.
  - Two goals that passed at `es-start` failed at the gate, and are fixed:
    - `G-REPO-VERSION`: seven JSON outputs written for the estimates since `50d63e1` (P1-2) named the version `0.3.0` instead of `{{STD_VERSION}}` (`api/local-not-listed`, `until/json-until`, `estimates/json-on`, `json-off`, `json-unused`, `options-flag-wins`, `options-off`). `bf32172` writes the placeholder; with it `G-ES-VERSION`, which the record of P1-5 counted as waiting for Phase 2, passes too.
    - `G-VOCAB-SOURCES`: P1-1 (`7fbfd3b`) renamed the keys that the two searches of the heating times cover, from `props.heating` to `estimates.heating`, but the vocabulary table under `spec/vocab/` still holds those values at their old paths (§2), so `tools/vocabcheck/sources.py` found 11 provisional values without a search. `c7783fb` lists both paths in each search; `G-VOCAB-SOURCES`, `G-STD-SOURCES`, `G-ES-PACKAGE` and `G-VOCAB-CHECK` pass.
  - `G-ES-*`: every goal passes except `G-ES-DOCS` (P2-2), `G-ES-AUDIT` (P2-3), `G-ES-CLI` (its P2-1 case, `cli/es-sample-t2`; and `G-CLI-TESTS`) and `G-ES-PLAN-TESTS`; `G-ES-API` passes with the CI run of `c7783fb`. `G-ES-PLAN-TESTS` is not among the exceptions that P1-6 names, but what it lacks is Phase 2's: the test `cli/es-sample-t2` (the case of `G-ES-CLI` that P1-6 leaves to P2-1) and the mutations of the eight rows of P2-1 and P2-2 (S1403, S1434 and S1486 for the samples; S1499–S1502 and S1506); every row of Phase 1 is recorded (`mutations: 112 rows, 104 recorded`).
  - `G-ES-GOLDEN` passes; the goldens: 1236 passed.
- P2-1 (2026-12-05): commits `0fbe005` to `18ff995`.
  - No expectation of a sample changed: `tests/es/changed-expect.txt` stays empty, and no sample run gets `EST002` (S1486).
  - Changed outputs per reason (92, `G-ES-ACCOUNTED`: 92 changed outputs, 92 listed): `schema-version` 43, `estimates-line` 12, `estimated-duration` 12, `input-changed` 9, `retired-code` 6, `liquid-by-volume` 3, `duration-unknown` 3, `options-field` 2, `uneven-addition` 1, `registry-list` 1. Changed test files (10): `options-field` 3, `retired-code` 2, `removed-syntax` 2, `input-changed` 2, `estimated-duration` 1.
  - `tests/cli/init-rebuild.sh` copies `estimates/` too (`18ff995`). It builds `ozen` with CMake from a copy of `core/`, `cli/`, `stdlib/` and `bindings/`, and `core/CMakeLists.txt` embeds `estimates/` since `7fbfd3b` (P1-1), so the CI run of `c7783fb` failed it (`G-CLI-TESTS`: `cli: 54 cases, 1 failed`; this machine has no CMake, so the goals of P1-1 to P1-5 did not run it). This is R6 in a test. It is listed in `tests/es/changed-tests.txt` with `input-changed`, a reason that D212 does not name for it: what changed is the tree that the test builds from.
  - Goal changed: `G-ES-LAYER` also runs the checker on `samples` alone and wants the sample runs of `counts-at-start.txt` (`layer: 26 inputs, 0 differ`; `51c2601`, §5.1 and §5). Its floor counts the goldens and the samples together (1182), and the goldens alone give 1236, so the floor could not catch the samples skipped (S1403).
  - Tests that pass when added: `cli/es-sample-t2` (`0fbe005`) pins S1434 and S1438 on `samples/T2`, which Phase 1 made; its line is in `scripts/red-first-exceptions.txt` (`8e28cf2`).
  - Goals: `G-ES-ACCOUNTED`, `G-ES-SAMPLES`, `G-ES-LAYER` (`layer: 1262 inputs, 0 differ`, the samples `26 inputs, 0 differ`), `G-ES-SCOPE`, `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` and the lint goals pass; `cli: 55 cases, 1 failed` here, the one `init-rebuild` (no CMake). `G-CORE-GOLDEN`, `G-CLI-TESTS`, `G-CORE-UNIT` and `G-ES-CLI` pass with the CI run of `18ff995`.
  - The user allowed the pushes of this work to be made without asking each time (2026-12-05); `18ff995` was pushed so, after `G-REPO-NOREPLY`.
  - Mutation check: `G-ES-LAYER`, `cli/es-sample-t2` — S1403, the samples skipped in the checker's input list: the check `sample runs` failed (`layer: 0 inputs, 0 differ`) while the floor held (`layer: 1236 inputs, 0 differ`, at least 1182); `cli/es-sample-t2` passes, since it runs `ozen` and not the checker. Restored: pass
  - Mutation check: `cli/es-sample-t2` — S1434, the estimate skipped inside `make`: the test failed (`schedule with the estimates on: got '0', want '1'`). Restored: pass
  - Mutation check: `G-ES-SAMPLES` — S1486, `samples/T2` plating its soup `on FlatPlate`: `G-SAMPLE-CHECK` failed (`T2/family: errors: 1`), but by `KIT003 vesselShortage ["FlatPlate", "4", "0"]` and not by `EST002`: `Tofu`, `Wakame` and `Miso` have no `density`, so the volume of the miso soup is unknown and the estimates say nothing (S1484); without the kitchen the change passes. Restored: pass
- P2-2 (2026-12-05): commits `72ab015` to `aa97ca6`.
  - `reference/estimates.md` describes the stage, the three diagnostics, `--estimates` and the field `estimates`, the `estimates` line of the output, the lower levels of D214, the package and its fields, and each model with its formula, and names the retired codes. `cli/README.md` and the folder and license tables of `README.md` already named the flag and the package (P1-2 and P1-1), so they did not change here.
  - Standing goals changed:

    | goal | change | commit | reason |
    | --- | --- | --- | --- |
    | `G-DOCS-STRUCTURE` | its fixed list of the files of `reference/` holds `estimates.md` | `72ab015` | S1506 |

  - Goals: `G-ES-DOCS`, `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES`, `G-DOCS-STRUCTURE`, `G-DOCS-ENGLISH`, `G-DOCS-LINKS`, `G-REPO-SPDX`, `G-REPO-README-LICENSE` and the lint goals pass.
  - Mutation check: `G-ES-DOCS` — S1499, every line that names `EST002` dropped from `reference/estimates.md`: the check `words of the estimates reference` failed (10 of 11). Restored: pass
  - Mutation check: `G-ES-DOCS`, `G-DOCS-EXAMPLES` — S1500, the Taro example's `hardness` and `heating` kept in `props`: the checks `old forms in examples` (1) and `documentation goals` failed, and `G-DOCS-EXAMPLES` failed (`reference/language.md: readme: 19 examples, 1 mismatches`). Restored: pass
  - Mutation check: `G-ES-DOCS` — S1501, the row of `heating()` dropped from "Removed syntax": the check `names in Removed syntax` failed (2 of 3). Restored: pass
  - Mutation check: `G-ES-DOCS` — S1502, `docs/concept.md` §4.4 left saying `TYP022 untilTime`: the check `retired codes in the documents` failed (1). Restored: pass
  - Mutation check: `G-ES-DOCS` (`G-DOCS-STRUCTURE`) — S1506, `estimates.md` left out of the fixed list: `G-DOCS-STRUCTURE`'s `reference names` and `G-ES-DOCS`'s `documentation goals` failed. Restored: pass

- P2-3 (2026-12-05): commits `45022d7` to `4caca6e`.
  - §9 against the S items: the facts of P0-2 to P2-2 that the S items did not state are written into S1422, S1428, S1432, S1443, S1453, S1456, S1470, S1474, S1495, F5 and R3 (`4caca6e`). §8 again: the Japanese wording and the volume rule against a cook's idea of a soup stay checks of a reader; the line of the pushes says that the user allowed them without asking each time.
  - Taken:
    - Tests added (`45022d7`, `b97f0ea`): `estimates/schedule-per-dish` (S1409, S1410: the schedule of a dish is lowered only when that dish has an estimated step), `liquid-dry` (the new S1508: every value of `L` below every value of `R`), `order-soft-medium` (S1470: `soft` before `medium`), `order-second` (S1474: a heated leaf without a harder raw leaf is passed over), `order-no-doneness` (S1472: a leaf without `doneness`), `line-sorted` (S1456: the names sorted), `extend-replace-whole` (S1423: a project's section replaces the package's whole), `until-stage-first` (S1434: the stage value before the formula), `json-syntax-error` (S1458: the field after a syntax error), `removed/heating-forms` (S1446: a call after `|>`, a call in a recipe and a bare name after `|>`), and an inline section in `definitions-section` (S1426). Each of them passed when added; their line is in `scripts/red-first-exceptions.txt` (`9952e50`).
    - `cli/es-flag-commands` runs `debug ir`, `schedule`, `steps`, `requires` and `record` on a dish with `until:` and wants `ASM010` on and `SCH012` off (`8010cd1`); before, it compared the outputs of a dish without an estimate, which a flag ignored by `debug` passes too.
    - `G-ES-SAMPLES` runs every sample run and counts the lines of `EST002` (`52634c6`, §5.1 and §5); before, it read only the text of the expectations, and the mutation of P2-1 failed by `KIT003`, not by `EST002`.
    - S1435 says what the code does: a mixture inside the input counts through its leaves, since the input is flattened before the estimate; its way to break it is now to keep the mixture as one component.
    - S1446 no longer says that the duration around a call of `heating` is unknown: nothing is evaluated after the syntax error. S1453 no longer names `choose`: a `Choice` cannot be the input of a step (`TYP015`). S1485 says what `liquid-substituted` checks: each vessel written with `or`, so the one that `KIT004` puts in place.
    - S1498 names `G-PLAT-LINUX`, whose bridges run `bindings/inputs.txt`. The platform jobs that R6 names (`wasm`, `ios`, `android`, `fuzz`, `gate`) run only by hand or on a tag, so P2-4 starts them with `gh workflow run ci.yml` and reads `G-PLAT-CI`.
    - The examples of `reference/estimates.md` run in `G-DOCS-EXAMPLES` (`d87147b`): the Taro data is checked and the onion of the model of `until:` gives `480..900 s`.
  - Not taken, each reported to the user, because each needs a decision of the design that the plan does not make:
    - `@expect` with a category that holds both codes of the estimates and codes of the language, such as `@expect(ASM)` where no `ASM` code is reported: with the estimates off, `levels.c` drops its `NAM018 expectUnfulfilled` because the category holds `ASM010`, so the output with the estimates off lacks a diagnostic of the language that the output with them on has (S1403, S1408). Dropping it only when every code of the selector belongs to the estimates turns the difference around for a step whose only match is `ASM010`; either way one case differs.
    - A level given to `SCH012`, the code that stands for `ASM010` with the estimates off: `--deny durationUnknown` gives an error only with the estimates off, and `@expect(durationUnknown)` gives `NAM018` only with them on, so the number of errors or the diagnostics differ (S1403, S1405). The layer checker leaves out the levels given to the codes of the estimates (P1-2), but not those given to `SCH012`.
    - The bundle header's `estimates:` version is read as a requirement: a header that names a newer or an incompatible version of the estimates is `PKG006 requiresNewer` or `PKG007 requiresIncompatible`, with the estimates on or off, so a version of the estimates can decide an error (D193, D194, D206).
    - A raw hard ingredient mixed with a heated soft one in a step that does not heat (`mix`), then heated as one value (`simmer(mixed, 10 min)`), gets no `EST001`: the first step does not heat and the second combines nothing (D208, S1473).
  - Not taken for a reason of their own: comparing the text of each schedule in the layer checker, since `schedule-per-dish`, `until-off` and `cli/es-sample-t2` check the schedules on and off and the checker's comparison of errors stays (S1403); a test of the 64 leaves of S1474, which no dish reaches; and a list of the plates that the volume rule decides, since `G-ES-SAMPLES` now shows that no sample run gets `EST002` and R3 names the soup that it cannot decide.
  - The JSON field `sources` lists the sources used also when every diagnostic of the estimates is allowed; the text line is left out then (S1455). This matches `reference/estimates.md` (`sources` is empty only when nothing was used), so it is kept.
  - Goal changed: `G-ES-SAMPLES` (above). Standing goals changed:

    | goal | change | commit | reason |
    | --- | --- | --- | --- |
    | `G-DOCS-EXAMPLES` | runs the examples of `reference/estimates.md` (`readme: 2 examples, 0 mismatches`) | `d87147b` | S1499 |

  - Goals: `G-ES-COVERAGE`, `G-ES-PLAN-TESTS` (`mutations: 113 rows, 113 recorded`), `G-ES-AUDIT`, `G-ES-GOLDEN` (the goldens of `tests/golden/estimates`: 86 passed), `G-ES-SAMPLES` (`26 runs, 0 EST002`), `G-ES-DOCS`, `G-DOCS-EXAMPLES` and the lint goals pass.
  - Mutation check: `cgolden/estimates/liquid-dry` — S1508, a composite with any `Liquid` leaf reported (`L.hi < R.lo` not checked): the golden failed (`info EST002` for `fried` and for `soup`). Restored: pass
  - Audit mutation: `cgolden/estimates/order-soft-medium` — S1470, only a raw `hard` leaf reported: the golden failed (no `EST001`); `order-medium` passed. Restored: pass
  - Audit mutation: `cgolden/estimates/line-sorted` — S1456, the names left in the order they were used: the golden failed (`sources=zebraNotes,appleNotes`); `line-unsourced` passed. Restored: pass
  - Audit mutation: `cgolden/estimates/schedule-per-dish` — S1410, every dish lowered when one has an estimated step: the golden failed (`info SCH010` for `soupB`); `schedule-kept` and `schedule-lowered` passed. Restored: pass
  - Audit mutation: `cgolden/estimates/order-second` — S1474, only the first heated leaf looked at: the golden failed (no `EST001`); `order-once` passed. Restored: pass
  - Audit mutation: `cgolden/estimates/order-no-doneness` — S1472, a leaf without `doneness` compared: the golden failed (`EST001 ["Cabbage", "Pebble"]`); `order-no-hardness` passed. Restored: pass
  - Audit mutation: `cgolden/estimates/until-nested` — S1435, a nested mixture kept as one component in `gather`: the golden failed (`180..300 s`, the egg alone). Restored: pass
  - Audit mutation: `cgolden/estimates/until-stage-first` — S1434, the formula used before the stage value for `done`: the golden failed (`120 s`); `until-stage-value` passed. Restored: pass
  - Audit mutation: `cgolden/estimates/json-syntax-error` — S1458, the version read only without syntax errors: the golden failed (`"version":""`, on and off); `json-on` passed. Restored: pass
  - Audit mutation: `cgolden/removed/heating-forms` — S1446, the bare name after `|>` not checked: the golden failed (two `SYN018` of three); `heating-builtin` passed. Restored: pass
  - Audit mutation: `cli/es-flag-commands` — S1462, the flag reset in `debug`: the test failed (`ASM010 and SCH012 of debug ir with the estimates off: got '1 0', want '0 1'`); its earlier version passed. Restored: pass
  - Audit mutation: `G-ES-SAMPLES` — S1486, the miso soup of `samples/T2` written in millilitres and plated on `FlatPlate`: the check `EST002 in the sample runs` failed (`26 runs, 2 EST002`). Restored: pass
  - Audit mutation: `G-DOCS-EXAMPLES` — S1499, the range of the onion in `reference/estimates.md` changed to `480..600 s`: the check `reference/estimates.md` failed (`1 mismatches`). Restored: pass
  - `extend-replace-whole` has no mutation: merging the fields of a project's section with the package's would need a second lookup that the code does not have.
- Coverage audit: 24 findings, 20 taken (P2-3, above; the four not taken are reported to the user)
- P2-4 (2026-12-05): the final gate, at `20f2986` and then `00bb7ef`. Every goal of `scripts/goals.sh --list` (117) was run at `20f2986`: 95 passed and 22 failed, 19 of them because no run of their CI jobs covered `HEAD` yet. With the run of `20f2986` the 19 passed but `G-PLAT-IOS` (below); after `00bb7ef` the goals that read CI were run again with the run of `00bb7ef`.
  - The jobs `wasm`, `ios`, `android`, `fuzz` and `gate` run only on `workflow_dispatch` and tags, so they were started with `gh workflow run ci.yml` (S1498, R6). The run of `f21237c` (`47465120458`) failed in the job `gate`; the run of `20f2986` (`47467760363`) succeeded in every job; the run of `00bb7ef` (`47470927235`) succeeded in every job.
  - With the run of `00bb7ef`, every goal passes but three, which fail as at `es-start`: `G-CORE-FUZZ` (`fuzz-core: configure failed`: the goal builds the fuzz targets here, and this machine has no fuzz build; the CI job `fuzz` succeeds), `G-REPO-RELEASE-PUBLISHED` (`v0.3.0` is not published) and `G-VOCAB-TESTS` (`Ran = fx + py`: got 122, want 17). The seven goals that failed at `es-start` for want of a run of their jobs (`G-CORE-DETERMINISM`, `G-PLAT-ANDROID`, `G-PLAT-CI`, `G-PLAT-IOS`, `G-PLAT-WASM`, `G-REND-BROWSER-SAFE`, `G-REPO-TOOLS-CI`) pass.
  - Two defects that only the platform jobs could show, both fixed:
    - The job `gate` runs the self-test of `scripts/bump-version.sh`, which bumps the version and runs `G-CORE-GOLDEN`. `tests/golden/estimates/sarif.out` (P1-2) named the SARIF tool's version `0.3.0` in place of `{{STD_VERSION}}`, so the bumped goldens failed in the run of `f21237c`. `4e1e7e8` writes the placeholder, and `20f2986` lets `G-REPO-VERSION` reject a literal version of the SARIF tool in any golden output; before, it checked only `ozenVersion`, and the P1-6 record's fix of seven JSON outputs did not reach this one.
    - `G-PLAT-IOS` failed in the run of `20f2986`: the iOS digest was `32e4dd6c…` and the local one `4985dfec…`, which Android's digest matched. Since `d0e2203` (P1-2) `scripts/run-golden.sh` runs every `// args:` line of a golden, but `scripts/digest.sh` ran only the first. The job `ios` builds its digest from the outputs that the golden runner kept (`--reuse`), so for the 15 goldens of `tests/golden/estimates` with two args lines its digest held both runs and the others held one. `00bb7ef` runs every line in the digest too (its test, red, is `28691b2`); the local digest is then `32e4dd6c…`, the iOS digest of the run of `20f2986`, so the outputs on iOS did not differ.
  - `G-ES-REND` failed once in the `--summary` run at `f21237c` and was not reproduced: it passed alone, in the run of the `G-ES-*` goals, in the full run at `20f2986`, and in five runs each of `G-REND-TESTS` and `G-REND-PHRASES-RENDER`, which it runs. `--summary` does not print the failing check, so its cause is not known.
  - `G-ES-*`: every goal passes, `G-ES-API` and `G-ES-CLI` with the run of `00bb7ef`.
  - §8 presented to the user at the end of the work: the Japanese messages of `ASM010`, `EST001` and `EST002`, and the volume rule of D209 against a cook's idea of a soup (R3: the miso soup of `samples/T2` gets no `EST002`, since its volume is unknown), stay checks of a reader; the pushes were allowed.
  - Standing goals changed:

    | goal | change | commit | reason |
    | --- | --- | --- | --- |
    | `G-REPO-VERSION` | rejects a literal version of the SARIF tool in `tests/golden` | `20f2986` | the job `gate` failed on it |
    | `G-PLAT-IOS`, `G-PLAT-ANDROID`, `G-PLAT-WASM`, `G-CORE-DETERMINISM` | the digest that they compare holds every args line of a golden (`scripts/digest.sh`) | `00bb7ef` | the iOS digest reused the golden runner's outputs |
- Retired goals: 2026-12-05, `c307500`. The 26 `G-ES-*` goals are removed from `scripts/goals.sh`; to run one again, check out `c307500^`. Their lasting rules moved first, in `387657d` (D213):
  - `G-ES-LAYER` to the standing goal `G-API-ESTIMATES-LAYER`: the checker over `tests/golden` gives `layer: <n> inputs, 0 differ` with n the expected outputs of `tests/golden`, over `samples` at least one run per sample, and its self-test ends with `0 failed`. The comparison with `tests/es/ir-at-start/` and the floor of `tests/es/counts-at-start.txt` are gone.
  - The first two checks of `G-ES-MOVED` (S1402, S1413) to the lint goal `G-CORE-ESTIMATES-SEPARATE` (`scripts/lint.txt`): no word of the models in `core/src/sema.c`, no data of the models in `stdlib/`.
  - `G-ES-PACKAGE`: its embedding check (S1411) to `G-CORE-STD-EMBED`, its provenance check (S1427) to `G-STD-PROVENANCE` (any number of values, 0 without source) and its sources check (S1428) to `G-STD-SOURCES`, each with `--module estimates`. Its comparison with `tests/es/data-at-start.txt` is gone; `G-STD-CHECK` runs `ozen debug std-check`.
  - `G-ES-ORACLE` to the standing goal `G-EST-ORACLE`, unchanged.
  - The severity rule of `G-ES-DIAG` (S1406, no `EST` code is an error) to `G-CORE-DIAG-REGISTRY`.
  - `G-API-ESTIMATES-LAYER` and `G-EST-ORACLE` need a build and run here, as `G-API-IR-INVARIANT` and the other goals of their kind do; `ci/goals.txt` lists none of those, so it does not change.
  - Covered by standing goals already (D213): `G-ES-SCHEMA` (`G-API-SCHEMA`), `G-ES-FORMATS` (`G-API-FORMATS`), `G-ES-REND` (`G-REND-TESTS`), `G-ES-API` (`G-CORE-UNIT`) and `G-ES-TOOLS` (`G-REPO-SELFTESTS`).
  - Removed without a successor, because they check this plan's text, the range from `es-start`, the tree or the records of `es-start`, or that a change of this plan is present, which the tests and the standing goals cover: `G-ES-ACCOUNTED`, `G-ES-AUDIT`, `G-ES-CLI`, `G-ES-COVERAGE`, `G-ES-DECISIONS`, `G-ES-DOCS`, `G-ES-FIELDS`, `G-ES-GOLDEN`, `G-ES-LANG-ITEMS`, `G-ES-PHRASES`, `G-ES-PLAN-TESTS`, `G-ES-SAMPLES`, `G-ES-SCOPE`, `G-ES-SELFTESTS`, `G-ES-UNTIL-SAME`, `G-ES-VERSION`. `G-CORE-GOLDEN`, `G-CLI-TESTS`, `G-REND-TESTS` and `G-SAMPLE-CHECK` run the tests of this plan.
  - Deleted: `scripts/check-golden-accounted.py` and `scripts/check-estimates-data.py` with their self-tests (only these goals ran them), `scripts/es-scope.txt` and the records of `tests/es/`. §5 keeps the goals as they were defined.
  - `scripts/check-estimates-layer.py` keeps its options `--ir-base`, `--until-base` and `--since`, which compare with the records of a tag; no goal uses them now, and its self-test still covers them.
  - `.rulesync/rules/overview.md` and the agent files generated from it say that every plan has ended (`52f893b`).
  - The done check of P2-5: `grep -c '^goal_G_ES_' scripts/goals.sh` gives 0; `G-API-ESTIMATES-LAYER`, `G-CORE-ESTIMATES-SEPARATE`, `G-EST-ORACLE`, `G-CORE-STD-EMBED`, `G-STD-PROVENANCE`, `G-STD-SOURCES` and `G-CORE-DIAG-REGISTRY` pass; `scripts/lint.txt` lists `G-CORE-ESTIMATES-SEPARATE` once; `G-REPO-RULESYNC`, `G-REPO-SELFTESTS` and the lint goals pass. `scripts/goals.sh --list` names 94 goals.

---

## 10. Risks

- **R1. Turning the estimates off changes more than their output**: `G-ES-LAYER` runs every golden and sample both ways and compares the outputs and the IR; its self-test feeds it a pair that differs in a language diagnostic.
- **R2. The moved model gives other numbers**: `G-ES-ORACLE` recomputes the estimates from the text of the package with its own arithmetic, and `G-ES-UNTIL-SAME` compares them with the records of `es-start`.
- **R3. A soup on a flat plate becomes a warning until `dish` exists** (D197, D209): the reference says so; the fourth plan of the review makes it an error again when the author declares the dish liquid. A soup whose volume cannot be computed gets nothing (S1484): the miso soup of `samples/T2` has tofu, wakame and miso, which have no `density`.
- **R4. Authors lose `heating()` and `props.heating`**: `SYN018` names the replacement, and the reference's section of removed syntax lists them (S1501).
- **R5. Other work lands inside the range of this plan**: P0-2 starts on a clean tree; `G-ES-SCOPE` fails on any changed file outside `scripts/es-scope.txt`, and the user is asked before the list grows.
- **R6. Embedding a second package breaks a platform build**: the core's CMake builds every platform; `G-PLAT-CI` reads the CI run after the push at the gate.
- **R7. The JSON schema version changes for consumers**: `schemaVersion` 3 is checked by `G-ES-SCHEMA`; the renderers and the bindings read the version through `G-API-SCHEMA`, `G-API-FORMATS` and `G-ES-API`.
- **R8. Data that nothing reads**: `direct` stays in the package unread after D210 (and `hardness` and `at` stay without a source, S1414). `sources=unsourced` (S1456) shows the missing sources to every reader of `EST001`; a later estimate reads `direct` or the field is removed then.
- **R9. Lower levels hide a real problem of the schedule** (D214): the diagnostics stay in the output, one step lower, and the `estimates` line says that the schedule rests on an estimate; an author who wants the full level writes a time.
