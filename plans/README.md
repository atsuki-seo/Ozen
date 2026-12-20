# Plans

A plan in progress is a file in this folder, written with its goals in §5 and its record in §9
(see `.rulesync/rules/overview.md`). When a plan ends, its file leaves this folder and gets a
line in the table below. The table names where the plan's range starts and ends; the file
itself can be read at the commit before it left (`dabdbf4b` for the plans up to the gate feedback plan, the
range end for the later ones):

```bash
git show dabdbf4b:plans/ozen-gate-feedback.md
git show a2d46fd5:plans/ozen-gate-simplify.md
```

One file here is a list of candidates, not a plan, and is not started: `ozen-authoring-support.md` (what would
make Ozen easier to write for people and agents).

## Ended plans

The gate simplification plan ended with `G-GS-SMALLER` short (7,672 to 5,854 lines of gate code, want at least
2,000 fewer). `270954a9` and `27b460c8` cut the self-tests of the gate and process checks to smoke cases, as QS5
decided, and bring it to 5,656 lines (2,016 fewer). The owner chose to keep those smoke cases (2026-12-12).

| File | Goals | Range start | Range end | What it did |
| --- | --- | --- | --- | --- |
| `ozen-roadmap.md` | `G-*` | `plan-start` | — | The implementation plan of the core, the CLI, the standard library and the renderers |
| `ozen-syntax-refresh.md` | `G-RF-*` | `refresh-start` | — | The syntax refresh, the test rewrite and the removal of the prototype (`proto-final`) |
| `ozen-readme-compact.md` | `G-RD-*` | `readme-start` | `readme-end` | The compact README and the per-folder documents |
| `ozen-quantity-checks.md` | `G-QC-*` | `qc-start` | `qc-end` | Checking quantity arguments and non-positive amounts |
| `ozen-cooking-feedback.md` | `G-FB-*` | `fb-start` | `fb-end` | Cracking eggs, `until:` and subject-first calls |
| `ozen-dev-setup.md` | `G-DS-*` | `ds-start` | `ds-end` | Agent rules, the development setup, English documents, the reference and releases |
| `ozen-dev-environment.md` | — | — | — | A list of candidates for the development setups and documents for each kind of reader, carried out by `ozen-dev-setup.md`; the file can be read at `32b2bac1` |
| `ozen-record-checks.md` | `G-RC-*` | `rc-start` | `rc-end` | Ozen as a checkable record: unstated and supplied values, sources, positions |
| `ozen-language-restructure.md` | `G-LR-*` | `lr-start` | `lr-end` | Removed syntax, the definition stage, general rules for arguments, composites and effects, menus and people |
| `ozen-estimates-split.md` | `G-ES-*` | `es-start` | `es-end` | Moving the approximate models out of the language into the estimates |
| `ozen-gates-repair.md` | `G-GR-*` | `gr-start` | `c9461a06` | Every check runs at a gate and fails on empty input or a missing tool |
| `ozen-gate-escapes.md` | `G-GE-*` | `ge-start` | `699f76f9` | Goals with no checks, hidden zero counts, swallowed failures, tools outside the fixed list |
| `ozen-layer-boundaries.md` | `G-LB-*` | `lb-start` | `lb-end` | The comparison of outputs, the layer and table checks, the split of `sema.c` |
| `ozen-estimates-rest.md` | `G-ER-*` | `er-start` | `er-end` | The rest of the estimates boundary, with the changed outputs listed |
| `ozen-gate-feedback.md` | `G-GF-*` | `b32fe62d` | `a31822ab` | Commit-time checks, the details of a failing goal, the local push class, red `main`, the wait of the release |
| `ozen-gate-simplify.md` | `G-GS-*` | `b04c1ce1` | `a2d46fd5` | A table of goals and one runner in place of the hand-written goals and their parser; smoke tests for the process scripts |
| `ozen-judgment-consistency.md` | `G-JC-*` | `7ec73d2a` | `17a1a06d` | One verdict for every output, unknown times judged in three values, and nothing written dropped in silence (C2) |
| `ozen-states-effects.md` | `G-SX-*` | `a51bfe06` | `991eba6f` | States and effects in one vocabulary: new axes, the kinds of effect, value arguments in three values, the std's actions; old forms are `SYN018` (plan 2) |
| `ozen-ledger-safety.md` | `G-LS-*` | `5b2ac2f7` | `b0ccedbc` | The ledger of amounts and safety: every value ends, media and absorption, capacity, whole sizes, `minDoneness` and soil (plan 3) |
| `ozen-dish-type.md` | `G-DT-*` | `31365d04` | `fcd5d98d` | The dish type: `dish` with `food`, `liquid`, `concentration`, `serve` and `check`; `season` absorbs, `freeze`, `Pick`, typed options; aliases of mixtures are `SYN018` (plan 4) |
| `ozen-estimates-models.md` | `G-EM-*` | `ef8b4ed0` | `df4497c2` | The models of the estimates: the cut's size from the IR, `done:`, `thickness`, the rise of liquids, `EST013` for a short written heating, the order by each leaf's time, `EST014` for a long wait; sources; estimates 0.2.0 (plan 5) |
| `ozen-evaluation.md` | `G-EV-*` | `054c8e89` | `4d1d8fb2` | The evaluation and the summary of the campaign: exceptions removed, the allergen and bound-list holes fixed, four gates added, `G-CORE-OOM` in two jobs, the evaluation of seven revisions (plan 6) |
| `ozen-judgment-repairs.md` | `G-JR-*` | `3af14e6b` | `fe25309a` | The judgment repairs: a dissolved soup keeps its cuts (the 12 lost declared rewrites are errors again), a diner's allergies keep their severity past a bad or vague item, the estimates' names are seen only in their places, guide and calculation sources, the stale lines of the output comparison, v0.7.0 with the estimates 0.3.0 (plan 7) |
| `ozen-lid-evaporation.md` | `G-LE-*` | `c8b854e5` | `14d9a08b` | The lid and evaporation: `simmer`'s optional lid, a default `none` that `--record` does not ask for, the comparison's `except` lines, `evaporationRate` and `EST015` for a liquid that boils away, two lasting gates, v0.8.0 with the estimates 0.4.0 (plan 8) |
| `ozen-gate-exceptions.md` | `G-GX-*` | `34560695` | `73404131` | The gates' exceptions: a subcommand's summary counts the items it examined, a dead line of an exception list fails (the 176 of the red-first list left), the comparison's `same-diff` and `mask`, `--push-local` with CI's variables, the lint's time, the gate `prepush` with `G-REPO-PUBLIC`, `G-REPO-EST-VERSION`, `G-CORE-SPEED`, `G-REPO-SCHEDULE-AGE` and `G-REPO-PLANS-INDEX` as lasting goals, the release's wait from CI's timeouts (plan A of the eighth review) |
| `ozen-docs-one-place.md` | `G-DX-*` | `1a7eebf2` | `0d61f0cf` | The documents in one place: the concept keeps its reasons and its rules live in `reference/` and the READMEs, held by `G-DOCS-ONE-PLACE` and `G-DOCS-LINKS`; the frozen vocabulary, the ended documents and `spec/notes/` left; the std's and the estimates' unused definitions, `@group` on an ingredient line, `EST010` and `EST012` left; the estimates 0.5.0 (plan G of the eighth review) |
| `ozen-duplicates.md` | `G-DU-*` | `7bcf5971` | `f4c62d55` | A key written twice is one fixed error: `NAM014` for every field, record key, axis, argument, parameter, bound name, annotation, set-like item and rule case, reported by one walk over every file and read first by every later stage; the fixed table `diag_fixed.def`, the registry `keys.def` and the lint `G-CORE-DUPLICATES` (plan B1 of the eighth review) |
| `ozen-safety-closed.md` | `G-SC-*` | `55c5a212` | `96390d5e` | Safety closed: a food whose safety material is unknown is the fixed `SAF008`; the stops (`SYN`, `MAC`), `NAM024` for a std ingredient's name, `PKG015` for a dependency with errors and `TYP043` for arithmetic on a food are fixed; the options' diners, a requirement's `Allergen<k>`, the allergen kinds as a set, the dirt `allergen` from the trait, `choose` and made lists judged; the standing safety sweep; v0.9.0 with the estimates 0.5.0 (plan B2 of the eighth review) |
| `ozen-cli-entries.md` | `G-CE-*` | `a397a029` | `537df289` | The CLI's arguments and entries: the flags in one registry read by the usage, the parser and the lint `G-CLI-FLAGS`; a flag given twice, a missing or empty value and a flag the command does not read refused; one function of the core resolves the entry for every command (`NAM010`, `NAM009` with `MODULE.NAME`); `build` builds every entry; `render` prints `check`'s lines for an error; the comparison tools pass only the flags a run reads; `out/index.json`'s schema |
| `ozen-core-split.md` | `G-CS-*` | `7a2344dc` | `354c062b` | The core's split by layer, no output changed: the check in the 15 files of `sema.c`'s concerns, `struct sema` as 12 parts by layer with the notes as arguments and the layer check's rules `parts`, `reach` and `write`; long functions cut into stages (`G-CORE-SIZE`), `core/src` private (`G-CORE-INCLUDES`), keys of values, field identifiers (`G-CORE-FIELD-NAMES`), one writer of digits and of a JSON name (`G-CORE-WRITERS`), `G-CORE-SPEED`'s 80 chains |
| `ozen-one-judgment.md` | `G-OJ-*` | `b44f4bec` | `f46bc4c4` | One judgment for each concern: one unit table, one rule of the lowest doneness, one check of a default's fit (with an options type's fields and levels), `TYP044 kindCycle`, `SAF009 dinersUnread`, one table of the built-ins, one count of people and of every count with `TYP045 wholeCount`, names with no fixed length and arrays bounded by rows (`G-CORE-BOUNDS`), one JSON string writer; the heating steps' `temp` (D20) not carried out |
| `ozen-estimates-boundary.md` | `G-EB-*` | `108d0fb1` | `ba1fd4e0` | The estimates' boundary: the check records the steps and the estimates choose their models from the records (`settled`, the layer check's rules `write`, `setting`, `record`); `EST016 heatingNotJudged`; the meats' heating data with `G-STD-HAZARD-HEATING`; every source of an estimate kept; the estimates 0.6.0 and the release 0.10.0 |
