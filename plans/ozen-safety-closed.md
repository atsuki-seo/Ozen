# Safety closed: a safety judgement that cannot be made is an error, and no relaxation silences it (plan B2)

- Written: 2026-12-17
- Source: the owner's review of 2026-12-16 and 2026-12-17 (the criteria U1 to U7 and G1 to G7, and the answers Q1 to
  Q14, all as recommended). This plan carries U6 ("safety closes": an error that breaks, removes or leaves unknown
  what a safety judgement reads keeps the judgement on the unsafe side, and no `--allow`, `@allow`, hiding of a
  dependency or override removes it) and the answers Q1 (an unresolved or broken safety material is a new `SAF` code
  that says the judgement cannot be made; the diagnostics that stop the checks, `SYN` errors and the `MAC` limits,
  cannot be relaxed), Q3 (a dependency's errors make the user's result an error, in one line), Q4 (an `ingredient`
  with the name of a std ingredient is an error), Q5 (the dirt `allergen` comes from the trait `Allergen<k>`) and Q7
  (the release `0.9.0` at the end of this plan). Facts of the review outside the repository are cited as "findings"
  (its defects N8-1 to N8-18, L4, L16 and I8-1), "the sweep" (its mutation sweep of the safety material, 2,678 mutants
  of 461 runs) and "the registry" (its table of the diagnostics and its probes `r08a` to `r08k`); probes written for
  this plan are cited as "probe `b2now/NAME`", kept in a scratch folder, not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`, after plan A (`ozen-gate-exceptions.md`), plan G
  (`ozen-docs-one-place.md`) and plan B1 (`ozen-duplicates.md`); the next plan, C (`ozen-cli-entries.md`), changes
  the entry of `core/src/resolve.c` after this one.
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, red-first, separation, releases). The standing goals of
  the earlier plans are prerequisites and are not redefined here; this plan builds on B1's fixed table
  (`core/src/diag_fixed.def`), B1's code `NAM014` and its sweep's mutation kinds, and on A's line forms of
  `scripts/rulelib.py`, `scripts/compare-outputs.py` and `scripts/red-first-exceptions.txt`.

## 0. How to read this plan

- This plan changes the safety checks of the language and releases `0.9.0`. Every output that differs between the
  range start and `HEAD` is a `- Changed output:` line of §9 with its reason, and nothing else differs
  (`G-SC-SAME`); the folders the plan does not touch are listed in `G-SC-SURFACE`.
- It has five parts, ordered by what they depend on (D4). **The stops and the sweep** (Phase 1): the `SYN` and `MAC`
  codes join B1's fixed table (N8-15, N8-16, D6), and the review's sweep becomes a tool of the repository whose count
  of silent losses every later phase lowers (D21, D22). **Unknown material** (Phase 2): a food whose safety material
  does not resolve or carries an error is `SAF008` (the name is D7's), an error no relaxation lowers (Q1, D7 to D10),
  with the options' diners (N8-18), the requirements' `Allergen<k>` (L16, D11) and the std's ingredients shadowed
  (Q4, D12). **Dependencies** (Phase 3): a dependency with errors is one line and an error of the user's result (Q3,
  N8-1, D13). **Allergens and washing** (Phase 4): the allergen kinds held as a set (I8-1, D14), the dirt `allergen`
  made from the trait (Q5, D15, D16), a bound alternative of `choose` washed for (N8-11, D17), a `make` whose result
  is a list (N8-8, D18, D19), and `+` on foods (N8-3, L4, D20). **The gate and the release** (Phase 5): the sweep is
  a standing CI goal at 0 silent losses, the audit, the release `0.9.0` and the end.
- Each task ends in a command whose result decides it. The goals `G-SC-*` (§5) check only what the plan reaches; they
  run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1): this plan
  adds `G-CORE-SAFETY-SWEEP` (CI, `checks`), `G-STD-ALLERGEN-DIRT` (lint) and unit tests of `G-CORE-UNIT`.
- §2 has 24 decisions, all **[decided]**: 10 were settled by the owner's answers, the brief of the review or the
  repository's rules, and 14 (D6 to D13, D16, D17, D19 to D22) were decided by the owner as recommended on
  2026-12-17, each with the alternatives set aside and its reason. P0-1 checks them again against the facts at the
  range start (§3.1). Plans A and B1 were decided as recommended too (A's D7 to D21, B1's D7 to D16, 2026-12-17);
  this plan rests on that, and P0-1 takes the facts again where one was carried out otherwise (§3.1).
- The independent audit of the draft (34 findings, 32 taken, 2 answered; §5.3, end) added `buy`, the comparisons and
  `and`/`or`, the declarations that take a std ingredient's name, the order of the marks, the dependency's own
  `SAF008`, the CLI cases of the outputs not written, the layer of the estimates, and the sweep's own check of
  `SAF008`'s cause.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the not-run list, the phase gates, the changed outputs and the end.
- Words: the **safety material** of a food is what the safety judgements read of it: its type, the traits it has
  (`Hazard`, `Allergen<k>` and their descendants), its allergen kinds, its states (`initial`, `minDoneness`, the type
  arguments), the dirt it leaves (`leaves:`) and, for a run, the diners and their allergies; a **safety judgement** is
  a diagnostic of `SAF` but `SAF002`, an `SCH006 washInserted`, or a wash task of a schedule; a judgement is **lost
  silently** when a run ends `result ok` with fewer judgements than the run it was made from; a **stop** is a
  diagnostic after which the checks do not run (a parser's error, which sets `syntax_errors`, and a limit, which sets
  `limit_hit`, `core/src/check.c:67`, `:134`); the **fixed table** is B1's `core/src/diag_fixed.def`.

---

## 1. Goal and scope

**Goal.** No error in a recipe, its packages or its options can make a safety judgement disappear while the run says
`result ok`. When the safety material of a food does not resolve or holds an error, the safety judgement says it
cannot be made, with an error that names the food and the cause and that no flag, annotation, options block or
dependency boundary lowers or hides. The diagnostics that stop the checks cannot be relaxed either. A dependency with
errors makes the user's result an error and says so in one line. The allergen dirt follows from the trait, so a food
that has `Allergen<k>` always leaves it. A sweep of mutants of the safety material over the goldens and samples, run
in CI, finds no silent loss, and the release `0.9.0` carries this plan and plan B1.

### In scope

- **The stops** (N8-15, N8-16; Q1's second half): every `SYN` error and every `MAC` code is fixed (D6): `--allow SYN`,
  `--warn unexpectedToken`, `@allow(unexpectedToken)`, an options block's `allow: [SYN]`, `--allow MAC` and
  `--allow nodeLimit` keep the error and add `SAF002`.
- **Unknown material** (Q1; N8-2, the 327 mutants of a misspelt food type, N8-18, the registry's `r08a` to `r08k`): a
  new code `SAF008` (D7) for a food whose material does not resolve or carries an error (D8), reported where the food
  enters a recipe or a menu (D9), and for the diners of an options block with an error (D10).
- **L16** (D11): a requirement's `Allergen<k>` (a dish's `food:`, a recipe's result type) checks `k` against
  `AllergenKind` and matches by the food's allergen kinds; `defs/trait-arg-not-enum` changes.
- **Q4** (N8-9; D12): an `ingredient` of a project or a dependency with the name of a std ingredient is an error, fixed.
- **Q3** (N8-1; D13): a dependency with errors gives the user one fixed error line naming the package and the count,
  and the user's result is an error; the dependency golden with a table of the dependency's errors × the safety
  forms (R8.4.3).
- **I8-1** (D14): the allergen kinds of a food, a dirt mark and a wash target are held as kinds, not as texts read
  back; no buffer drops a mark.
- **Q5** (N8-12; D15, D16): the dirt `allergen` is made from `Allergen<k>`, the std's eight hand-written
  `leaves: allergen` are removed, and a lint keeps them out (`G-STD-ALLERGEN-DIRT`, R8.4.3).
- **N8-11** (D17): an alternative of `choose` bound by an earlier `let` gets the allergic diner's wash as a `make`
  written in the `choose` does.
- **N8-8** (D18, D19): a `make` whose recipe ends in a list carries each item's allergens; a plate whose value is not a
  food still judges the allergens of the foods it holds.
- **N8-3, L4** (D20): an arithmetic operator, a comparison or `and`/`or` with a food operand (but a food divided by a
  quantity) is an error, fixed.
- **The gate of R8.4.3** (D21, D22): the safety sweep as a standing CI goal, `G-CORE-SAFETY-SWEEP` (0 silent losses,
  each exception a line with its reason); the unit test that the stops are fixed (`G-CORE-UNIT`); the lint that the
  std writes no `leaves: allergen` (`G-STD-ALLERGEN-DIRT`); the dependency golden's table (D23).
- **The release** `0.9.0` (Q7, D2).

### Out of scope (why)

- **A key written twice** (N8-4 to N8-6, N8-13, N8-17, L5): plan B1, which this plan follows; its kinds join the sweep
  (D21), and its `NAM014` is a cause `SAF008` names (D8).
- **The CLI's flags** (N8-10, `--options` twice, `--entry` that selects nothing): plan C. The sweep runs each case's
  flags as written.
- **A heating step with no data** (N8-7, Q6): plan F (an info for a step not judged, and the meats' data).
- **`--allow pickUnmatched` lowering the number of people** (N8-14): the review judged it not a breach of U6 (the writer
  chose to relax, and no allergic diner is served what they must not eat); unchanged.
- **`--allow doubleUse` on a bound list** (L17's `LIN001`): plan 7's D5 decided it may be relaxed; the food stays in
  the ledger and the `SAF` checks go on; unchanged.
- **Std traits, dirts, rules and actions shadowed** (`NAM006 localOverride` for `Fatty`, `freeze`, `peel`, …): Q4
  names ingredients; the other kinds stay an info (D12's alternative, §8).
- **The wording of the new codes beyond what §4 states**: a person's reading (§8).
- **The split of `core/src/sema.c`** (plan D) and the one judgement of units and people (plan E): later plans; this plan
  adds its code where the present functions are.
- **The estimates' version**: the package `estimates` gains no definition here, so it stays at `0.5.0`, the version
  plan G gave it (D2).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits (`G-REPO-SEPARATION`);
  a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`); a golden green when added is a
  commit of its own, named in `scripts/red-first-exceptions.txt` in a later commit in the form plan A gave the file
  (`SHA cannot fail first because REASON`, Q11). (2026-12-17, settled by the repository's rules and plans 7, 8 and B1.)

### D2. Version and release [decided]

- **Decision:** `VERSION`, `stdlib/package.ozen` and `cli/README.md`'s bundle header go from `0.8.0` to `0.9.0` by
  `scripts/bump-version.sh 0.9.0`, in the commit `Release 0.9.0` after the last `G-SC-SAME`; the tag `v0.9.0` at that
  commit runs `.github/workflows/release.yml`, and `G-REPO-RELEASE-PUBLISHED` (its `publish` job) and `gh release
  view v0.9.0` confirm it, as plan 8's P4-4 did. The std changes (D15: eight `leaves: allergen` removed and the dirt
  `allergen` a lang item), so its version moves with `VERSION`. The package `estimates` gains no definition here
  and stays `0.5.0`, the version plan G raised it to when it removed the estimates' unused data, so `0.9.0` carries
  the estimates `0.5.0`; plan A's `G-REPO-EST-VERSION` checks it at the release commit. The commit after the tag (the
  end, D24) removes the lines of `scripts/red-first-exceptions.txt` the tag made dead, as plan A's D10 asks of the plan
  that pushes a release tag. (2026-12-17, the owner's Q7; the form of plan 8's D2; the estimates' version as the
  owner decided across plans G, B2 and F on 2026-12-17: G raises it to `0.5.0`, F's release `0.10.0` carries `0.6.0`.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-SC-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-SC-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file, in
  the line form plan A leaves the script (a line of every context needs `except`, `info-only`, `same-diff` or `mask`;
  P0-1 reads it). `G-SC-SURFACE` wants no change in the folders the plan does not touch and, in `core/`, none outside
  §4.12's files. When plan A made standing goals of the time and of the personal paths (`G-CORE-SPEED`,
  `G-REPO-PUBLIC`), `G-SC-PUSH` runs them and this plan has no `*-TIME` or `*-PUBLIC` block; otherwise P0-1 copies
  B1's two blocks into §5 as `G-SC-TIME` and `G-SC-PUBLIC`. Likewise, if A made no `G-REPO-EST-VERSION`, P0-1 adds
  plan 8's `G-LE-EST-VERSION` block as `G-SC-EST-VERSION` (wanting the range start's version, `0.5.0`, since the
  package's definitions do not change), and if A made no `G-REPO-EXCEPTIONS`, the sweep's own stale-line rule (S86)
  is the only gate of its list. The plan's goals run by hand at the tasks and the phase
  gates and leave with this file; the standing goals it adds are rows of `ci/goals.tsv` (§5.1). (2026-12-17, the form
  of plans 7, 8 and B1.)

### D4. Order of the stages [decided]

- **Decision:** the stops and the sweep (Phase 1: D6, D21, D22) → unknown material (Phase 2: D7 to D12) →
  dependencies (Phase 3: D13, D23) → allergens and washing (Phase 4: D14 to D20) → the standing sweep, the audit, the
  release and the end (Phase 5: D2, D24). Each phase ends at a gate (D1). (2026-12-17, the overview's rule "order the
  work by what it depends on": the sweep comes first so that each later phase shows its effect as a lower count of
  silent losses; `SAF008` reads the stops' rule only through `levels.c`, but a mutant that breaks the syntax would hide
  every other kind, so the stops close first; the dependency's line counts the errors Phase 2 makes; the dirt from the
  trait is built on the kinds held as a set; the sweep becomes standing when it reaches 0.)

### D5. What plan B2 does and leaves [decided]

- **Decision:** the findings of §1 "In scope" are fixed with their goldens; their changed outputs are lines of §9. The
  items of §1 "Out of scope" are left as they are and named in §8 where a person decides them. (2026-12-17, the
  review's split of R8.6: B2 is U6, all of it.)

### D6. The stops in the fixed table [decided]

- **Settled by Q1** (2026-12-17): every `SYN` error and every `MAC` code is fixed.
- **Decision:** B1's `core/src/diag_fixed.def` gains a second row form, `OZNI_DIAG_FIXED_CATEGORY(CAT,
  "REASON")`, with two rows, `SYN` and `MAC`; `core/src/levels.c` treats a diagnostic whose category has a row as it
  treats a listed code. A new `SYN` or `MAC` code is fixed without a new row. `scripts/check-tables.py` refuses a
  category row whose category has no live code in `core/src/diag_codes.def` and a code row whose category already has
  a row (a dead row, G7). `tools/refgen/refgen.py` prints `- Fixed: yes` for each live code of a listed category.
  The unit test `test_levels_fixed_stops` (`core/tests/unit/test_levels.c`) relaxes a `SYN003`, a `SYN018` and a
  `MAC003` by name, by category, by `--warn`, by an annotation and by an options block and wants each kept with one
  `SAF002`, and relaxes `NAM013` by name and wants it lowered (R8.4.3's row "U6 the stops cannot be relaxed").
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) one row per code (15 live `SYN` codes and 5 `MAC` codes, B1's row form only), with a rule of
  `check-tables.py` that every live code of `SYN` and `MAC` has a row: explicit, but a new code needs two lines in two
  tables. (b) fix only the codes that stop the checks (the parser's and the limits'), and leave `SYN018
  removedSyntax`, which `ozni_defcheck` reports without stopping, relaxable: narrower, but `r08c` (`safeDoneness`
  relaxed drops `SAF001`) then rests on `SAF008` alone.
- **Reason:** Q1 names the categories; a category row keeps one fact in one place (U3) and covers a future code; the
  category `SYN` holds only errors and `MAC` only limits (§3), so no code is fixed by accident.

### D7. The code that says a safety judgement cannot be made [decided]

- **Settled by Q1** (2026-12-17): a new `SAF` code, an error that cannot be relaxed.
- **Decision:** `OZNI_DIAG(SAF008, SAF, safetyUnknown, ERROR)`, appended after the last line of
  `core/src/diag_codes.def` (`G-CORE-DIAG-APPEND`), with the arguments `[WHAT, CAUSE]`: `WHAT` is the food's name as
  the ingredients line or the type writes it (`Prok`, `Kidney`) or `diners` (D10), `CAUSE` the code of the diagnostic
  that removed the material (`NAM001`, `NAM023`, `TYP013`, …; the first when there are several, below). Its
  phrase `diag-safety-unknown`: "The safety of { $arg1 } cannot be checked because of the error { $arg2 }; fix that
  error", and in Japanese `{ $arg1 } の安全を確かめられません（{ $arg2 } の誤りのため）。その誤りを直してください`.
  Being a `SAF` code, `levels.c:355` keeps its severity and `:374` shows it from a dependency, with no new mark.
  `renderers/lib/names.mjs` gives its arguments the kinds `['name', 'name']` (the first may be `diners` or a type
  that does not exist, so it is printed as written), with a case of a new `renderers/test/sc-diag-kinds.test.mjs`
  (the form of `ls-diag-kinds.test.mjs`). When the causes lie in several files, the first is the first by the order
  the project loads its files (the project's modules, then the dependencies', then the std's), then by position.
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) the name `materialUnknown` or `unjudged`; (b) one argument, the food, and the cause only in the
  message's span (the cause is then not machine-readable); (c) no new code: mark each causing diagnostic fixed in a
  safety context (Q1's rejected alternative).
- **Reason:** the name says what the reader must know (safety, not judged); the cause in the arguments answers R8.7's
  weakness ("the message must name the cause"), so the reader goes to the one place to fix.

### D8. What makes a safety material unknown [decided]

- **Decision:** two rules, both structural, so that a new kind of error closes without a new rule (Q1, "a new
  error closes by itself"):
  - **A type that does not resolve**: a food whose type is unknown (`food.file == NONE`, `core/src/sema.c:760`–`:763`:
    `pork: Prok 200 g`, an implicit `prok: 200 g`, a dish's `food: Prok`).
  - **A declaration with an error**: a declaration of kind `ingredient` (its parts and props included), `alias`, `trait`, `kind`, `dirt` or `rule`, of the project, a dependency, the std or the estimates package, is **broken** when a
    diagnostic whose default severity is error has its span inside the declaration's span, or names it as a duplicate
    (`NAM004`, the second declaration of `r08f`: the first's name is broken too). A food is broken when its type's declaration is broken, or the alias its type names and any alias that alias names (P5-3), or any trait or kind it descends from, or a dirt its `leaves:` names. A rule's mark is read by no food: a project's rule cannot lower the `@fixed` washes, so a broken rule loses no judgement. The marks are a table
    of the project (`ozni_project`, a set of `(file, node)` with the first causing code), built once after
    `ozni_defcheck` and the definitions' checks of `ozni_sema_run` (`check_definitions`), before any entry is
    evaluated, by one function `ozni_safety_marks` that reads the diagnostics' spans (§4.3).
  A diagnostic that is not an error by default (a warning, an info such as `NAM006`) marks nothing, and neither does
  one inside an `estimates { … }` section, an `extend ingredient` or the estimates package, so `SAF008` is the same
  with the estimates on and off (the overview's layer rule). A recipe's own
  errors (a step's `TYP015`, an `LIN006`) mark nothing: they are not material (`+` is D20's, a list result D18's).
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) a list of `(code, field)` pairs that break a material (`NAM023` in `props`, `TYP013` in
  `minDoneness`, …): narrower and exact, but each new error needs a line, which Q1's recommendation set aside;
  (b) mark the food only when the error lies in a field the safety checks read (`leaves`, `props.minDoneness`,
  `initial`, the parents): fewer `SAF008`, but the list of those fields is a second fact beside `fields.def`;
  (c) a mark on `ozni_def` (B1-style per definition): a second declaration of `r08f` is not a definition, so it needs
  the side table anyway.
- **Reason:** the span of a diagnostic is the one link the core has between an error and a declaration (§3); a
  declaration with an error is one that cannot be trusted whole, and a food that does not use one is not marked.

### D9. Where `SAF008` is reported [decided]

- **Decision:** at the use, once per food and run: at the ingredients line (the line's span) of a recipe that
  holds a broken food or a food of unknown type, at a menu's `buy` of such a type (`buy Prok 200 g`), and at the
  `food:` of a dish. A recipe of a dependency is evaluated as the user's are, so its ingredients line gets its own
  `SAF008`, shown to the user since it is a `SAF` error (`levels.c:374`, as `packages/dep-saf-shown` shows a
  dependency's `SAF001`); the user's `make` of that recipe gets none, and the dependency's `PKG015` (D13) is the line
  in the user's own file. A declaration nobody uses gives no `SAF008`. The other safety judgements of a broken food are made as today with what
  is known (a `SAF001` of a food whose `minDoneness` is misspelt still follows from its `Hazard`), so `SAF008` adds an
  error and never replaces one. (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) at the declaration, once: one error per broken declaration, in the file of the error, and a
  declaration nobody uses gives one too. (c) also at the user's `make` of a dependency's recipe: the user's own file
  holds it, but one broken food gives two `SAF008`.
  (b) at each judgement that would read the material (each plate, each cooked check, each wash): closer to the lost
  judgement, but one error becomes many.
- **Reason:** the user reads the error where the food is used, in their own file; one per food keeps the count of
  errors small (R8.7).

### D10. The diners of an options block with an error (N8-18) [decided]

- **Decision:** an options block (or a program's options type's block) is a declaration of D8's second rule for
  its field `diners`: an error inside the block whose span is not inside another field (an unknown field such as
  `diner:` of `r08g`, `NAM013` at `core/src/sema.c:3207`–`:3210`), or inside `diners` (plan 7's fixed diagnostics of
  `Diner`), makes the run's diners unknown, and the run gets `SAF008 ["diners", CODE]` at the block's name, once. The
  other fields of the block (`cooks:`, `allow:`) do not break the diners: an error in `cooks:` stays relaxable.
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) mark the unknown field's `NAM013` of an options block fixed (plan 7's per-diagnostic form):
  closes `r08g` but not the next field name; (b) every error of an options block gives `SAF008`.
- **Reason:** an unknown field may be the diners misspelt, which the checker cannot tell; a field it knows is not.

### D11. The requirements' `Allergen<k>` (L16) [decided]

- **Decision:** in a dish's `food:` and a recipe's result type, `Allergen<k>` reads `k` as a value of the std's
  `AllergenKind`, as a parent's `Allergen<k>` does: an unknown value is `TYP013 axisValue`, fixed as plan 7 fixed the
  parent's (`report_kept`, `core/src/defcheck.c:98`–`:104`); a food matches `Allergen<k>` when its allergen kinds
  (`food_allergens`, `core/src/sema.c:3527`) hold `k`, and `Allergen` without an argument when it has any. A food that
  does not match is `TYP019 outputMismatch` as for any other trait. `defs/trait-arg-not-enum`'s `food: Allergen<wheet>`
  becomes `TYP013`, and a dish `food: Allergen<egg>` given `Naan` becomes `TYP019` (probe `b2now/l16`).
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** refuse `Allergen<…>` with an argument in a requirement (a new error), since no golden or sample uses
  it but `defs/trait-arg-not-enum`.
- **Reason:** U1 (one meaning of `Allergen<k>`): the parent's and the requirement's read the same enum.

### D12. The std's ingredients shadowed (Q4) [decided]

- **Settled by Q4** (2026-12-17): an `ingredient` with the name of a std ingredient is an error that cannot be relaxed.
- **Decision:** the code is `NAM024 reservedName` (plan 7's code for `AllergenKind`, `core/src/resolve.c:486`),
  with the arguments `[NAME]`, at the declaration, in place of `NAM006 localOverride`, and listed in the fixed table
  by code (`OZNI_DIAG_FIXED(NAM024, …)`), which also fixes the reserved lang items. It covers a declaration of any
  kind of a project or a dependency whose name is that of a std ingredient (`ingredient Carrot`, and `dish Onion` of
  `dish/ingredient-name`, which today hides the std's `Onion` so that `onion: 1 pcs` resolves to the dish, `TYP029`),
  a dependency's then counting in its line (D13), and not `extend ingredient` (the estimates' group,
  `extends_group`, `core/src/resolve.c:677`). A name that is both a reserved lang item and a std ingredient
  (`Mixture`, `Oil`, `Assembly`, `core/src/lang_items.def:45`–`:47`) gives one `NAM024`. The std's other declarations
  shadowed (traits, dirts, rules, actions, enums) keep `NAM006`. The goldens whose input takes a std ingredient's
  name change (§3): the two of `safety/` rename their `Egg` to `HouseEgg`, since what they check is the allergen
  bowl, not the override; `dish/ingredient-name` and `langitems/other-name-override` take the new error.
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) a new code `NAM025 stdIngredientShadowed`: a message of its own, one more code; (b) extend the
  rule to the std's dirts and traits whose descendants carry `Hazard` or `Allergen` (U6 asks it; Q4 does not; P5-1
  measures what it would close, §8); (c) only an `ingredient` declaration: `dish Onion` then still hides the std's
  food.
- **Reason:** the phrase of `NAM024` already says "a name the compiler knows, so a definition outside std cannot take
  it", which is what Q4 decides; one code for one rule.

### D13. A dependency's errors in one line (Q3) [decided]

- **Settled by Q3** (2026-12-17): a dependency with errors makes the user's result an error, with one line naming the
  dependency and the count, that cannot be relaxed; its warnings and infos stay hidden.
- **Decision:** a new code `OZNI_DIAG(PKG015, PKG, dependencyErrors, ERROR)`, appended after D7's `SAF008`, with
  the arguments `[PACKAGE, COUNT]`, listed in the fixed table, at the `requires` entry of the user's `package.ozen`
  that names the package (or at the start of the first file of the project when the package is reached only through
  another dependency), one per dependency with at least one error. `COUNT` counts the dependency's diagnostics whose
  severity after the levels is error, hidden or not. The dependency's `SAF` errors and its fixed errors stay shown at
  their places as today (`packages/dep-saf-shown`, `packages/dep-allergen-kind`, `levels.c:374`); its other errors
  stay hidden. Its phrase `diag-dependency-errors`: "The package { $arg1 } has { $arg2 } errors; check it on its own
  (ozen check in its folder)". The levels of the user's project (`--allow`, an options block) do not reach the
  dependency's diagnostics they count, either way (`--allow` does not lower the count, and `--deny` or `--strict`
  does not raise a warning into it), since the dependency's own annotations decided them. Each package counts its
  own diagnostics only: a package reached by two paths gives one line, and an indirect dependency's errors are its
  own line, not part of the package between. (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (a) hide every diagnostic of the dependency, its `SAF` errors too, behind the one line: shorter, but
  a dependency's unsafe recipe is then not named; (b) show every error of the dependency (Q3's rejected alternative).
- **Reason:** the user cannot fix the dependency, but must know their result rests on a broken one (U6); the line is
  where the dependency is named.

### D14. The allergen kinds as a set (I8-1) [decided]

- **Decision:** a food's allergen kinds, a dirt mark's kind and a wash task's target hold the kind as an interned
  index (`ozni_index`), as `wmark.allergy` already does (`core/src/sema_int.h:416`–`:426`); the texts `Allergen<k>`,
  `allergen(k)` and `allergicPerson(k)` are composed only where an output prints them (the IR's text, the schedule's
  JSON, `SCH006`'s arguments), with no fixed buffer (`char buf[256]`, `core/src/sema.c:3627`–`:3637`; `char buf[160]`,
  `core/src/plan.c:186`–`:197`), and no reader parses them back (`ozni_sema_allergen_kind`'s callers,
  `core/src/plan.c:299`–`:300`). The printed texts do not change, so no output of the range start's inputs changes by
  this decision (§4.7); a dirt of 252 characters or more is washed for, as one of 251 is today. (2026-12-17, the
  review's R8.5 row of I8-1, "hold the allergens as a set", which the brief of this plan names.)

### D15. The dirt `allergen` from the trait (Q5) [decided]

- **Decision:** a food whose allergen kinds are not empty leaves the std's dirt `allergen` for each kind wherever an
  action's `leaves: x on T` names it, whether or not its declaration writes `allergen` in `leaves:`; the dirt is found
  through a new lang item of kind `dirt` (`OZNI_LANG(allergen, dirt, …)` in `core/src/lang_items.def`), so a
  project's declaration of any kind named `allergen` is `NAM024`. A food that writes `leaves: allergen` gets the marks
  once (the marks are a set by dirt and kind), at the place it writes; a food that does not gets them after the dirts
  it writes, so `VanillaIce`'s `allergen, starch` becomes `starch` then the allergen mark. The eight `leaves: allergen` of `stdlib/prelude.ozen` (`SteamedNoodles`, `Naan`, `Egg`,
  `CurryRoux`, `VanillaIce`, `Cream`, `ChocolateSauce`, `Milk`; §3) are removed, a line `leaves: allergen` alone
  (`Naan`) with its line. `G-STD-ALLERGEN-DIRT` (lint, `python3 -B scripts/rules_core.py allergen-dirt`) reads the
  std's and the estimates package's text and fails on a declaration whose `leaves:` names a dirt with the trait
  `Allergen` (R8.4.3: "no hand-written `leaves: allergen` in the std"). (2026-12-17, the owner's Q5; the lang item and
  the lint's place by the form of plan 8's `uncovered` and B1's `duplicates`.)

### D16. Which foods the dirt from the trait reaches [decided]

- **Decision:** every food with allergen kinds, whatever gave them: its declaration's parents, a trait's parents
  (`Gluten : Allergen<wheat>`), the contents of a mixture or a `contains` type (`Mixture<contains Naan, …>`, whose
  allergens `combine` carries), and a part. So a `mix([torn, leaf])` of `Naan` and lettuce in a bowl gets the bowl
  washed before an allergic diner's food (probe `b2now/mix-list-naan`: no wash at the range start), as `mix(torn)` of
  `Naan` alone does. (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** only the foods whose declaration has `Allergen<k>` (the std's eight and their like): the smallest
  change, but a mixture of an allergen food leaves no allergen dirt, the hole the probe shows.
- **Reason:** the safety judgement of the plate already reads a mixture's allergens (`SAF004` on `Mixture`); the wash
  must read the same set (U1).

### D17. A bound alternative of `choose` (N8-11) [decided]

- **Decision:** a food made by `make` carries the range of IR nodes its recipe produced (`food` gains
  `ir_from`, `ir_to`, set by `eval_make`, `core/src/sema.c:7378`, kept by `ozni_sema_food_copy`); `eval_choose`
  (`:7929`–`:7969`) takes that range for an alternative that produced no node of its own (a name bound by an earlier
  `let`), so the `pick_range` of the allergic diner covers the bound recipe's steps and `task_targets`
  (`core/src/plan.c:288`–`:316`) gives them `allergicPerson(k)`. An alternative bound to a food not made by `make`
  (an ingredient) keeps no range, as today. (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** (b) `task_targets` reads the steps upstream of the chosen alternative's node (`choice_opt.irn`) by
  the IR's dependencies instead of a range: also covers a step shared by two alternatives, but changes how every pick
  is targeted.
- **Reason:** the smallest change that makes the bound and the written alternative the same (probe `b2now/choose-bound`:
  `lunch1` and `lunch3` print the same IR but schedule differently); (b) is a wider rule for a case no input has.

### D18. A `make` whose recipe ends in a list (N8-8) [decided]

- **Decision:** `eval_make` (`core/src/sema.c:7632`–`:7638`) returns, for a recipe whose result is a list, a list whose
  items each carry the recipe's allergens (`made_from`, `:7105`), as it does for a tuple (`:7608`–`:7631`), instead of
  `Nothing`. `TYP019`'s second argument names the list's type (`:7347`–`:7358` printed it empty). (2026-12-17, the
  review's R8.5 row of N8-8, "carry each item's allergens", which the brief names.)

### D19. A plate whose value is not a food [decided]

- **Decision:** `plate_allergens` (`core/src/sema.c:6631`) judges the allergens of every food a plate's value
  holds when the value is a list or a tuple, besides its `TYP015 ["Food", "List"]`: `let both = [x, y]` plated with
  an allergic diner gives `SAF004` beside the `TYP015`, so `--allow type` leaves the `SAF004` (probe
  `b2now/plate-list`: `result ok` at the range start). (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** make the plate's `TYP015` fixed when the value holds a food with allergens (the per-diagnostic form).
- **Reason:** the judgement, not the type error, is what must survive; the same rule as D9 (the other judgements are
  made with what is known).

### D20. Arithmetic on foods (N8-3, L4) [decided]

- **Decision:** a new code `OZNI_DIAG(TYP043, TYP, foodArithmetic, ERROR)`, appended after `PKG015`, listed in the
  fixed table, with the arguments `[OPERATOR, KIND]` (`["+", "Food"]`), at the expression, for every binary operator
  (`+`, `-`, `*`, `/`, the comparisons `==`, `!=`, `<`, `<=`, `>`, `>=`, and `and`, `or`) with an operand that is a
  food, a list or a choice, but a food divided by a quantity (`divide_food`, `core/src/sema.c:5062`–`:5064`); `KIND`
  is the kind of the left operand when it is not a quantity, else of the right (`Food`, `List` or `Choice`); both
  operands are touched (`refuse`), so no `LIN006` follows, and the value is unknown. The comparisons and `and`/`or`
  drop a food as `+` does (`mix(miso == pork)` relaxed by `--allow unended` loses the raw pork's `SAF001`, audit
  probe). Its phrase: "{ $arg1 } does not combine foods; use mix([a, b]) or another action". `args/range-reversed-size`
  (`mix(diced + carrotDice)`) and `diag/depth-exceeded` (`rice + rice + rice + rice`) change (§3).
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** `TYP015 type ["Quantity", "Food"]` with the per-diagnostic fixed mark (`fixed_at`): no new code, but
  `TYP015` would be fixed in one context and relaxable in the others.
- **Reason:** a fault of its own gets a code of its own, as plans 2 to 8 did; fixed because the dropped food's safety
  judgements are lost when it is relaxed (N8-3).

### D21. The sweep: one tool, its kinds and B1's sweep [decided]

- **Settled by R8.4.3** (2026-12-17): the sweep of the safety material runs in CI as `G-CORE-SAFETY-SWEEP`; it passes
  with 0 silent losses, each exception a line with its reason.
- **Decision:** one tool, `scripts/safety-sweep.py --ozen build/core-gcc-release/ozen`, beside the property
  tests (`G-CORE-PROPS`'s form and plan A's self-test of them), whose last line is `safety_sweep: N cases, M mutants,
  S silent, E excused, K closed`. It takes B1's `G-DU-SWEEP` kinds (eleven) and the review's (§4.13's table), runs each
  golden's `check` lines and each sample's runs that show a safety judgement, and judges each mutant as is and with
  the relaxations of §4.13. `G-DU-SWEEP` ends with B1's file, so one sweep remains. The exceptions are
  `scripts/safety-sweep-exceptions.txt` (`CASE<TAB>KIND<TAB>REASON`, the reason a sentence of six words or more);
  a line that excuses no silent mutant is `stale:` and fails (G7); the list is a key of plan A's
  `G-REPO-EXCEPTIONS` table. Its self-test, `scripts/test-safety-sweep.sh`, runs the tool on a scratch tree with a fake
  `ozen` (a script that prints fixed JSON) and wants a silent mutant found, an excused one excused, a stale line
  failing and an empty tree failing. The row has the gate `plan:plans/ozen-safety-closed.md` from P1-1 and `checks`
  from P5-1. Its wall time in CI is recorded at P1-1 (§3.1); over 10 minutes, it moves to its own job of
  `ci/jobs.txt` (§10, R2). (Decided by the owner, as recommended, 2026-12-17.) (Re-decided in the campaign,
  2026-12-18: the tool is `scripts/safety-sweep.py`, alternative (b), since plan A's D19 made every
  `tests/props/*.py` a property test that `scripts/run-props.sh` runs under `G-CORE-PROPS` and `scripts/test-props.sh`
  wants a fake for; and `check-gates.py lists` wants a goal of a plan gate to carry the plan's prefix, as plan B1
  found, so the row is `G-SC-SAFETY-SWEEP` with the gate `plan:plans/ozen-safety-closed.md` from P1-1 and becomes
  `G-CORE-SAFETY-SWEEP` with the gate `checks` at P5-1.)
- **Alternatives:** (a) extend B1's `G-DU-SWEEP` block into a script and keep the kinds of each plan apart: two
  places to add a kind; (b) a tool under `scripts/` (`scripts/safety-sweep.py`): the property tests already have the
  harness, the `--ozen` form and A's self-test.
- **Reason:** R8.7 warns that a new syntax needs a new kind; one list of kinds in one tool is the place to add it.

### D22. A wash made lighter counts as lost [decided]

- **Decision:** the sweep compares wash tasks by `(resource, method, dirt)`, not by their number, so a mutant
  whose wash becomes a `rinse` (the findings' `n17-leaves-dup`: `wash board#1 after rawMeat` becomes `rinse board#1
  after odor`) or whose allergen kind changes counts as a lost judgement.
  (Decided by the owner, as recommended, 2026-12-17.)
- **Alternatives:** count the wash tasks only (the review's sweep): the "rinse" case is then missed, as the findings
  noted.
- **Reason:** a lighter wash after raw meat is the unsafe side (U6); the findings named it as the sweep's gap.

### D23. The dependency golden's table [decided]

- **Decision:** one package golden, `tests/golden/packages/dep-error-safety`, whose project depends on four packages,
  each holding one kind of error (`bakery`: `Alergen<wheat>`; `butcher`: `Hazzard` and a shadowed `Pork`; `farm`:
  `leavs: soil`; `broken`: a syntax error) and a recipe the user makes; its `args` file has one line per dependency ×
  safety form (`SAF004` with an allergic diner, `SAF001` with a raw meat, `SAF007` with soil, a wash with `--kitchen
  home`), each run as is, with `--allow NAM` and with `--allow SYN`. Each run of `bakery`, `butcher` and `farm` has
  the dependency's `PKG015` line, the dependency's `SAF008` and the safety judgement the material still gives; each
  run of `broken` has the dependency's syntax error, shown and kept (D6; the checks stop, so no `SAF008`, and the
  package is not told apart when the parse stops, so no `PKG015`); no run ends `result ok`.
  (2026-12-17, R8.4.3's row "a table of the dependency's errors × the safety forms in a dependency golden".)

### D24. The end [decided]

- **Decision:** after the release, the last commit writes §9's end, removes the dead lines of
  `scripts/red-first-exceptions.txt` that the tag `v0.9.0` made (D2), moves this file to a line of `plans/README.md`
  and removes the overview's item, with `scripts/rulesync.sh generate`; the goals `G-SC-*` leave with the file;
  `G-CORE-SAFETY-SWEEP`, `G-STD-ALLERGEN-DIRT` and the unit tests stay; no row with the gate
  `plan:plans/ozen-safety-closed.md` remains in `ci/goals.tsv`. (2026-12-17, the overview's rule for a plan's end.)

---

## 3. Facts (2026-12-17, at writing; taken again by P0-1 at the range start)

- **At the range start** (P0-1, `55c5a212`): plans A, G and B1 ended (`plans/README.md` names all three); `v0.8.0` is
  the newest tag and the estimates are `0.5.0`. Their decisions were carried out as written, with these differences,
  which this file follows: every subcommand of `scripts/rules_*.py` ends `NAME: N items, F failed`; a line of
  `scripts/red-first-exceptions.txt` is `SHA cannot fail first because REASON` (40 digits, at least 6 words) and
  names a commit after the one that adds it; a `--changed` line of every context needs `except`, `info-only`,
  `same-diff:` or `mask REGEX:`; A's standing `G-CORE-SPEED` and `G-REPO-PUBLIC` exist, so this plan has no `G-SC-TIME`
  or `G-SC-PUBLIC` block (D3), and `G-REPO-EST-VERSION` and `G-REPO-EXCEPTIONS` exist; `G-CORE-PROPS` runs every
  `tests/props/*.py` (so the sweep is `scripts/safety-sweep.py`, D21 re-decided); a plan gate's goal carries the plan's
  prefix (`G-SC-SAFETY-SWEEP` until P5-1). B1's fixed table is `core/src/diag_fixed.def` (`NAM014`), B1's walk runs in
  `ozni_project_load` (`core/src/resolve.c`) and reports at load, so a key written twice stops `debug definitions`,
  `render` and `bundle`; every later stage reads the first written (`ozni_key_first`, `ozni_annotation_first`); a
  rule's case written twice is keyed. B1's `G-DU-SWEEP` (eleven kinds) is in `git show f4c62d55:plans/ozen-duplicates.md`,
  §5's third block; it ended `sweep: 328 cases, 401 mutants, 0 silent, 0 without NAM014, 1 syntax`. Plan G retired
  `EST010` and `EST012`, removed `Hardness`, `nominalCutSize`, `ChocolateSauce` and `beforeMelts`, and a rule of the
  language is written in `reference/` (held by `G-DOCS-ONE-PLACE`). The line numbers below are `7afe2769`'s; each task
  finds a place by its name. Two findings of B1's audit fall here: `collect_notes` of `core/src/levels.c` recurses
  without a bound (a stack overflow under AddressSanitizer on a chain of 45000 operators; the release stops at
  `MAC002`), a stop this plan's D6 makes fixed; and `NAM014` stays beside every reader that reads the first.
- **The sweep at the range start** (P1-1, §3.1): `scripts/safety-sweep.py` on `55c5a212`'s build and on `HEAD`'s (the
  same output): `safety_sweep: 328 cases, 2876 mutants, 1202 silent, 0 excused, 335 closed`, 7.1 s wall and 68 s CPU
  on 16 processors here. Silent by kind: `syntax-elsewhere` 394, `limit` 324, `food-typo:implicit` 207, `shadow:both`
  82, `shadow:leaves` 73, `food-typo:type` 34, `options-typo:diners` 24, `plus` 11, `compare` 11, `food-typo:buy` 10,
  `shadow:traits` 9, `trait-typo:Allergen` 7, `value-typo:minDoneness` 5, `field-typo:minDoneness` 5, `redeclare` 5,
  `trait-typo:Hazard` 1; none of `kind-typo:trait`, `kind-typo:diner`, `field-typo:leaves`, `value-typo:leaves`;
  B1's eleven kinds alone `328 cases, 401 mutants, 0 silent`. The measured `shadow:dirt` gives 7 mutants and none
  silent; `shadow:trait` none (no std trait has a `Hazard`, `Allergen` or `Soiled` parent).
- **Found by P1-1 and P1-2.** `G-REPO-EXCEPTIONS` wants a list's goal at a lint, lint2 or CI gate, so the key
  `safety-sweep-exceptions.txt` names `G-REPO-EXCEPTIONS` with `scripts/safety-sweep.py --lint` (the form, a reason of
  six words, a case and a kind that exist), as `check-red-first.sh --lint`; the sweep's own run reports a line that
  excuses no silent mutant. The schedule's JSON carries no dirt per cleaning task (`cleans.resource`, `cleans.level`),
  so D22 counts the cleaning tasks by (resource, method) and `SCH006` by (resource, dirt). The cause check (S111) runs
  on runs as is only, since a relaxed run drops the diagnostic it allows; a case's `--allow` flags excuse a cause, an
  `@allow` in its file does not. `redeclare` inserts the copy before the original (the first declaration is kept).
  `diag_fixed.def` holds the category rows `SYN` and `MAC` (`fixed_code` matches a three-letter row as a prefix);
  options blocks' levels are merged inside sema, which a stop ends, so `allow: [SYN]` is never read (S3, S106 green).
  At the range start `render --allow SYN` failed with a renderer's error (exit 2) and `bundle --allow SYN` printed
  `result ok` with exit 1. `MAC005` needs a recipe that uses an ingredient with the cyclic trait. `scripts/test-rules-core.sh`'s
  `unit-list` case pins the count of unit tests, so a task that adds one (P2-1's `test_safety`) raises it.
- **Found by P2-1.** `ozni_safety_marks` runs once in `ozni_sema_run` (`core/src/run.c`), after the checks of the
  definitions, the kitchens, the configurations, the estimates and the rules, before any entry; `SAF008` is reported
  at the three places that make a food (`eval_ingredients` at the line, `eval_buy` at the expression,
  `check_one_result` at a dish's `food:`). A mark is a diagnostic of error weight in the check layer, not `SAF`, not
  inside an estimates section or the estimates package; `NAM004` marks the first declaration kept; the cause is the
  first by the user's project, then a dependency, then the std, then file and position. A dish's `food:` naming no
  food (`FlatPlate`) gives `SAF008 [NAME, "TYP029"]`; an error inside a dish or an alias marks nothing (neither is a
  kind of D8), so an alias whose member does not resolve gives no `SAF008`. 47 goldens changed;
  `defs/name-parent` and `removed/safe-doneness` did not (no recipe uses their broken declarations); of `silent/*` only
  `ingredient-type-kind`; `dish/ingredient-name` gives `SAF008 ["Onion", "TYP029"]` until P2-4's `NAM024`. `--allow
  undefined` lowers the cause, not `SAF008`, so no `SAF002` (S13); `SAF002 ["SAF"]` needs `--allow SAF`. `build`
  writes a failed `out/` (as S7); `render` stops at the load's `NAM001` at the range start already. The renderers'
  kind `name` lowers its words (`prok`, `nam001`). `SAF008` in the list of codes changes every definitions path, so
  §9 has `* | PATH` lines with masks for the JSON paths and exact lines for the contexts whose exit changes (93).
  The sweep with Phase 2's kinds: `410 cases, 3862 mutants, 188 silent` (`shadow:*` 164 for P2-4,
  `options-typo:diners` 24 for P2-2), every other kind silent at the range start now 0; the tool exits 1 on 167
  `cause missing`: 152 because it maps a code to its name from the run's own output, which a relaxation by name
  empties (the map must come from the registry), and 15 in a dependency's files, whose cause is hidden until
  P3-1's `PKG015`. The unit test `test_safety` needs `safety.h`, which the red commit lacks (`ozen_unit` globs
  `tests/unit/*.c`), so it follows the code.
- **Found by P2-2 and P2-3.** `options_diners_unknown` runs in `ozni_sema_setup_configs` after `check_picks` and
  before `run_checks`, on the chosen options block and the flags' block; it counts an error-weight check-layer
  diagnostic, not `SAF`, in the block's span but not in a field the options type knows other than `diners`, and
  reports `SAF008 ["diners", CODE]` once at the block (CODE the first in load order); `safety.c` gained
  `ozni_safety_cause_except`. It now also reports the errors of picks (`people/pick-undefined`, `pick-kind`,
  `silent/picks-undefined`), `diners: 3` or `[Kid, Diner]` (`TYP015`) and an options block's name twice (`NAM004`);
  29 goldens and the CLI case `lr-formats-same.sh` gained it; a failed `check` row of the options type and an error
  at evaluation (`TYP030`) are not counted. With `--options FILE` it is at `<options>:L:C`; a dependency's block puts
  it in the dependency's file. D11 changed `MATCH_RESULT` only (a dish's `food:`, a recipe's result type): a bare
  `Allergen` means any allergen, a mixture is judged by its whole kinds, and `-> Allergen<wheet>` is `TYP013`.
- **Found by P2-4 and the sweep's mend.** The sweep maps a code to its name from the registry (`ozen check --format
  json --emit definitions` on an empty file, once), so a cause relaxed by name is no missing cause; 15 `cause missing`
  stay, every one in a dependency's files (until P3-1's `PKG015`), and 2 more in `packages/dep-shadow-std`.
  `check_overrides` reports a declaration named as a std ingredient, of any kind, `NAM024` (`report_reserved`, new
  `is_std_ingredient`) and keeps it, so its use gives `SAF008 [NAME, "NAM024"]`; `extend ingredient` makes no
  definition, so S45 holds whatever `extends_group` is. Beyond §4.16: `decl/ingredient` (`ingredient Pork` is now
  `NAM024`, every output but `debug ast` changes) and `decl/recipe`, `decl/menu`, `decl/axis-shape-user` (the folder's
  build and render). `dish/ingredient-name` keeps `SAF008 ["Onion", "TYP029"]` beside its `NAM024` (a dish is no kind
  of D8). §5.2's command of S105 also masks `infos=` (the removed `NAM006` changes the count). S100's break as written
  (report the two at one span) is merged by the output; reporting the second at the name's span fails
  `reserved-each-kind`. With every change of Phase 2, the sweep of Phase 2's kinds leaves `options-typo:diners` to
  none and `shadow:*` to none.
- **Found by P3-1.** D23's table cannot be one golden: `broken`'s syntax error stops the whole project, so it is the
  green `packages/dep-error-safety-broken` (its runs keep `SYN003`, and `--allow SYN` adds `SAF002`), and
  `packages/dep-error-safety` splits by `--entry` with three safety forms (`SAF004` with `--options wheatFree`;
  `SAF001` and `SAF007` together; the wash in `debug schedule --kitchen home --options wheatFree`) under three
  relaxations, 27 runs, none `result ok`. `bundle/dep-error-bundled` was green at its parent (P2-1's marks read every
  module of the bundle file). A fault of the range start: a diagnostic with no place (`NAM009 ambiguousEntry` of a
  `bundle` with no entry) is at file 0's start, which, when file 0 is a dependency's module, hid it as the
  dependency's and let a failed bundle print `result ok`; `dependency_at` now takes file 0's empty span at its start
  as the project's (`packages/dep-first-file-entry` first). A `PKG015` for a package reached only through another is
  at the user's `package.ozen:1:1-1:1`; `SAF002` for a relaxed `PKG015` is at file 0's start, as P1-2's. D9's part for
  a dependency's recipe already held at P2-1. COUNT includes a dependency's shown `SAF` and fixed errors; `check` of
  a dependency's file alone gives no `PKG015`. The sweep of Phase 2's kinds: `517 cases, 5883 mutants, 0 silent, 0
  excused, 2438 closed`, no `cause missing`.
- **Found by P4-1 and P4-2.**
  - At the parent, the readers of the texts were: `food_allergens` and `inherit_traits` (the `Allergen<k>` texts
  in `food.derived`), `ozni_sema_allergen_kind` (sema.c), `task_targets` (plan.c, parsed `allergicPerson(k)`),
  and `dirt_id` (plan.c, compared the composed dirt text). The texts were composed in `dirt_marks`
  (`char buf[256]`) and `prefixed_allergy` (`char buf[160]`). None remain; the only `ozni_sema_after_head` left
  in plan.c is HeatSource's.
  - Now: `food` has `allergen_kinds`, a set of interned kinds beside `derived`; `wmark.dirt` holds the dirt's
  name and `wmark.allergy` its kind, and `dirt_id` keys a dirt by both; a wash target is
  `sched_target {name, allergy}` (plan.h); the texts are composed in `ozni_sema_dirt_text` and
  `ozni_sema_target_text` (plan.c, which the schedule's JSON, the text and SCH006 call) and `allergen_text`
  (sema.c, the IR's `with Allergen<k>`), with `ozni_buf`. `add_derived` and `add_allergen_kind` share
  `add_once`.
  - Of §4.17's D14 list, `add_decl_allergens`, `add_contains_traits`, `collect_allergens` and `meta_push` did not
  change (they already went through `add_allergen_kind` / `food_allergens`); `plan_out.c` changed only its calls.
  - G-SC-SAME at P4-1: `compare: 2841 contexts, 89109 runs, 0 differ, 19878 allowed, 0 stale, 22.3% allowed`, with
  only the new golden's lines (its context `--entry lunchLong`; `lunchShort` gives the same output at the
  parent). The new golden's definitions paths need exact lines, since the `* | PATH` lines' same-diff refuses
  its other infos count.
  - The std has seven hand-written `leaves: allergen`, not eight: ChocolateSauce left with plan G. Removed:
  SteamedNoodles, Naan (its line), Egg, CurryRoux, VanillaIce, Cream, Milk.
  - `reference/std.md` lists no ingredient and no dirt, so P4-2 changed nothing there.
  - The trait's marks: in `leaves_marks`, after the food's own `leaves:`, unless one of them resolved to the std's
  `allergen` dirt (`std_allergen_dirt`, by `std_decl`), `dirt_marks` runs for the lang item `allergen` resolved
  from the action's file. `dirt_marks` now takes the resolved declaration (`dirt_found` resolves).
  - A declaration with a reserved name is skipped, not kept, so `dirt allergen`, `recipe allergen` and
  `options allergen` in one file give three NAM024 and no NAM004.
  - `wash/allergen-once` (S63) holds at its parent (a written `leaves: allergen` was already once): a green
  golden, own commit, a line of `scripts/red-first-exceptions.txt`.
  - D16 reaches beyond §4.16's prediction: `sched/pull-forward-fallback` (the egg mixture's pot#2 now holds
  allergen(egg), so the egg-allergic diner's simmer takes pot#3), `samepot/bowl-continue` (allergen(egg) on
  the bowl in the JSON), and 13 sample contexts (menuE, menuB, curryRice, T3a, T2, T3b) whose roux, milk or
  egg mixtures now leave allergen dirts: only the JSON outputs and `build` change, no text schedule gains a
  wash. P4-1's `wash/allergen-long-dirt` gains `allergen(egg)` after its long dirt (its wash reason stays
  the long dirt).
  - G-SC-SAME needs the `* | PATH` lines' masks to hide the std file's index (`"module":"std\.prelude","file":N`
  differs by context) and the via spans into std/prelude.ozen (782 -> 781 after Naan's removed line), as plan
  G's lines did; the contexts whose schedule changes need exact lines for check.emit-all, the three
  mask-* paths and render (their same-diff refuses the extra schedule change).
  - G-SC-SAME at P4-2 with §9's lines: see the report.
  - G-STD-ALLERGEN-DIRT reads 264 declarations of stdlib/ and estimates/.
  - The sweep with every kind: `521 cases, 5925 mutants, 18 silent, 0 excused, 2487 closed` (plus 9, compare 9,
  for P4-5); with Phase 2's kinds `521 cases, 5867 mutants, 0 silent, 0 excused, 2477 closed`.
- **Found by P4-3, P4-4 and P4-5.**
  - P4-3: `food` gains `ir_from` and `ir_to`; `eval_make` takes `ir_from` as the count of IR nodes at its start (its
  arguments included) and sets both on the food it returns and on each item of a tuple or a list, after its
  `record_step`. `ozni_sema_food_copy` keeps them (`*f = *src`), so a food made from a made food by a step outside the
  recipe still carries the recipe's range, not its own step. `eval_choose` reads the range only for the `pick_range`
  of an alternative that produced no node of its own; the IR's `choice { … }` is unchanged, so `wash/choose-bound`'s
  `lunchBound` and `lunchWritten` print the same IR and now the same schedule: the wheat-allergic diner's cabbage
  gets `allergicPerson(wheat)` and is cut before the Naan, the order avoiding the wash (no wash task). At the range
  start the bound form cut the Naan first and the cabbage after it on the same board and knife, `result ok`.
  - P4-3: a choose of names bound to makes whose value is not plated gives `LIN006 unended` for the first bound food
  (`let side = choose perPerson from { naanDish, greens }` alone), while the written form gives none; it holds at the
  range start and is not a lost judgement (it adds an error), so the goldens plate the choice. Left as it is.
  - P4-3: S70 holds as written: an alternative bought and cut in the menu (`let cuke = buy Cucumber 100 g; let sticks
  = cut(cuke, …)`) has no range, so an allergic diner who picks it gets no `allergicPerson` target on its steps, at the
  range start and now (`wash/choose-bound-ingredient`, green). A step of the menu itself that only an allergic
  diner's alternative uses is therefore still not targeted; D17 leaves it, and no input or sweep kind reaches it.
  - P4-4: `eval_make` takes the tuple's path for a recipe whose result is a list whose every item is a food: each
  item is copied with `made_from` (the allergens of every food the recipe used, as a tuple's items get), `portion`,
  pushed to `s->portions`, and the list (`made_list`) holds them with the refs `%N.k` for the first nine; more than 64
  items hit `combineItems`. A list with an item that is not a food keeps `Nothing`. `TYP019`'s second argument for a
  list is its items' types in brackets, `[Naan<form: pieces(slice, 3 mm)>, Cabbage<form: pieces(slice, 3 mm)>]`.
  - P4-4: `plate_allergens` takes the plated value: a list's or a tuple's foods, nested included, are judged, their
  kinds joined, one `SAF004` per kind at the plate, beside the `TYP015 ["Food", "List"]` or `["Food", "Tuple"]`. A
  list with no allergen (`lunchPlain`) gives nothing more.
  - P4-4: the first `safety/make-list-allergen` held S73 only through the items' own types (Naan's wheat), so the
  break "drop the items' allergens" passed it; the case `lunchGreens` (cabbage and cucumber listed beside a Naan cut
  and discarded in the same recipe) gives `SAF004` only through `made_from`, and the red commit holds it.
  - P4-5: `TYP043` is reported in `eval_binary` (`food_arithmetic`); `KIND` is the left operand's kind when it is a
  food, a list or a choice, else the right's (D20's "the left when it is not a quantity" would give `Bool` for `true
  and pork`). `and`/`or` with a `Bool` left that does not decide gives `TYP043` for a food on the right; a right that
  the left decides is not evaluated, as at the range start. A relaxed `TYP043` gives `SAF002 ["foodArithmetic"]` or
  `["TYP"]` at `1:1`, an info, as the other fixed codes.
  - P4-5: a food divided by a value not known (`pork / kitchen.wok.capacity` with no kitchen, `V_UNKNOWN`) is still a
  division (no `TYP043`): the value may be a quantity, and its own error, if any, is reported where it is. So
  `control/kitchen-no-entry` and `silent/repeat-kitchen-typo` do not change. A food divided by `Nothing` (`rice /
  result` of a recipe with no result) or by an undefined name (`rice / nope`, which evaluates to a name) gives
  `TYP043 ["/", "Food"]`.
  - P4-5: beyond §4.16: `control/condition-on-an-error` (`rice == pork` and `bad == 2` give `TYP043 ["==", "Food"]`
  in place of the condition's `TYP015 ["Bool", "Value"]`), `control/skip-make-after` (`TYP043` in place of `TYP015
  ["Quantity", "Nothing"]`), `stages/make-no-result` (the same, and `rice / nope` gains `TYP043` beside its `NAM001`).
  `diag/depth-exceeded` is unchanged (S81).
  - P4-5: a tuple operand is not one of D20's kinds: `split(bread, 1 pcs) + 5 g` gives nothing, at the range start
  and now, and the tuple's foods leave no `LIN006` (an unused tuple of `split` gives none either). A loss of the same
  kind as N8-3 that no input and no sweep kind reaches; for P5-1 or §8.
  - G-SC-SAME at P4-5: the seven `* | PATH` lines' masks and reasons extended to `TYP043 foodArithmetic` (D20, S91),
  each new context a `CONTEXT | *` line, and the definitions paths and `render` of the new contexts and of the four
  changed goldens exact lines (101), since the masks do not reach their other changes: `compare: 2879 contexts,
  90377 runs, 0 differ, 21043 allowed, 0 stale, 23.3% allowed`.
  - P4-5: `reference/language.md`'s section on conditions said a comparison of an amount (`if pork > 200 g`) is
  `type` (TYP015); its example now gives `TYP043 [">", "Food"]` and the sentence says so (`G-DOCS-EXAMPLES`).
  - The sweep with every kind after P4-5: `safety_sweep: 530 cases, 6033 mutants, 0 silent, 0 excused, 2584
  closed`, no `cause missing` (the kinds `plus` and `compare`, 9 silent each after P4-2, are closed).
- **Found by P5-3 (the audit).**
  - An alias was no declaration of D8: `alias TofuOrPork = Tofu | Prok` relaxed by `--allow undefined` dropped the
    member and its `SAF001` with `result ok`, and an alias whose members all fail (`alias Misspelt = Prok | Beeef`)
    the same. The food of an alias is its first member's food with the members as candidates; a member that does not
    resolve is no candidate, and the written type is the alias, so neither the `file == NONE` rule nor a
    candidate's declaration saw it. Now an alias is one of D8's declarations, and `food_unknown` and a dish's
    `food:` read the alias the type names and every alias it names (`broken_walk` follows a union's members). The
    kind `food-typo:alias` (the first member of an alias misspelt) at the build before the fix: `530 cases, 10
    mutants, 3 silent` (`parts/alias-hazard-any`, `limits/internal-aliasDepth-exact` twice); after it: `535 cases,
    20 mutants, 0 silent, 0 excused, 3 closed`. No golden, sample or renderer input changed but the new ones.
  - Three ways to lose a judgement that D8 leaves out, measured by kinds outside the default set (S112):
    `action-typo:leaves` (an action's `leaves: X on Y` written `leavs:`) `535 cases, 7 mutants, 5 silent, 0 excused,
    2 closed`; `name-typo:make` (the recipe a `make` names misspelt) `535 cases, 212 mutants, 58 silent, 0 excused,
    24 closed`; `name-typo:plate` (the name a plate holds misspelt) `535 cases, 266 mutants, 31 silent, 0 excused, 40
    closed`. A misspelt `let` name in a step (`cut(hm, …)`) loses the same way: the food is then `LIN006` only, as
    `+` was before D20. A kitchen's tool misspelt (`board: CutingBoard`), relaxed with `--allow undefined --allow
    requiresUnmet`, schedules the steps with no board and no wash, `result ok` (probe). §8 holds the three.
  - A prototype that makes `action` a declaration of D8 and reports `SAF008 [ACTION, CAUSE]` at each call of a
    broken action changes 37 goldens (`actiondef/*`, `silent/*`, `removed/*`, `typeargs/*` and others whose
    actions hold an error in `takes`, an effect or an annotation); it was not kept.
  - A rule is a declaration of D8, but no food reads a rule's mark (`broken_walk` follows traits, kinds, aliases
    and dirts), so a broken rule's mark changes nothing; a project's rule cannot lower the `@fixed` washes after
    `Hazard` and `Allergen` either, so a broken rule loses no judgement.
  - S105's command of §5.2 printed `renamed: 2 differ` at `HEAD`: the `infos=` count of both goldens changed with
    the removed `NAM006`, which P2-4 masked by hand but the command did not. With `infos=` masked it is `renamed: 0
    differ`, and it is the check of S61 for `safety/allergen-bowl`, whose `| *` lines of §9 (the rename) let
    `G-SC-SAME` accept any change of it.
  - A dependency's own `@allow` had no golden: `packages/dep-own-allow` (green) pins that its `@allow(unended)` and
    `@allow(undefined)` lower its errors, so `PKG015` counts its one `SAF008`; at the range start the same run was
    `result ok`.
  - `scripts/safety-sweep-exceptions.txt` holds its header only: P5-1 wrote no line.
  - The sweep's misspelling can repair an input misspelt on purpose: with `pork: Prok 10 g` as its one error,
    `packages/dep-own-allow` gave 2 silent mutants of `food-typo:type`, since `Prok` misspelt is `Pork`; the golden
    writes `Porc` (misspelt `Proc`). The other goldens that write `Prok` keep another error in each mutant.

In the same commit, the sentence of "Found by P2-1" that reads "an error inside a dish or an alias marks nothing

> an error inside a dish marks nothing (a dish is no kind of D8); an alias was none either until P5-3, which made it
> one (below).
- **Found by P5-5.** The first tag `v0.9.0` (at `3c0d5a06`, `Release 0.9.0`) failed its CI (run 50234850768) twice:
  `G-REPO-RED-FIRST` found every line of `scripts/red-first-exceptions.txt` stale, since plan A's rule read the tag at
  `HEAD` itself (`check-red-first.sh` now leaves out a tag that points at `HEAD`; the lines leave in the commit after
  the release, D24), and the Android emulator's golden run gave `duplicates/records` exit 2 on its `render` line (the
  emulator has no node; the line left the golden). No release was made; the runs were cancelled, the mends pushed,
  and the tag made again, with `--force-with-lease`, at the mended commit, so `G-SC-RELEASE` (re-decided) wants the
  tag at `Release 0.9.0` or a commit after it with `VERSION` 0.9.0.
- Taken at `7afe2769` (`ozen 0.8.0`, the estimates `0.4.0`) with `scripts/build-core.sh --only core-gcc-release` in a
  worktree; plans A, G and B1 were written but not carried out, so every line number below is that of `7afe2769`
  and moves with them (P0-1 takes them again), and plan G raises the estimates to `0.5.0` before the range start.
  The probes are the findings' inputs run again on that build (same outputs as the findings) and inputs written for
  this plan.
- **The order of a check** (`core/src/check.c:58`–`:79`): `ozni_project_load` parses, resolves and runs
  `ozni_defcheck` (`core/src/resolve.c:1873`); `ozni_sema_run` runs only when `!pr.syntax_errors && !c.limit_hit`
  (`check.c:67`; the JSON path `:134`); `ozni_apply_levels` (`core/src/levels.c:306`) then sets each diagnostic's
  severity. A parser's error sets `syntax_errors` (`resolve.c:1796`–`:1798`); `MAC001` to `MAC003` set `limit_hit`
  (`core/src/limits.c:51`, `core/src/parse.c:78`, `core/src/sema.c:94`); `MAC005 internalLimit` (`limits.c:30`–`:40`)
  does not, and the checks go on.
- **The levels** (`core/src/levels.c:355`): a diagnostic keeps its severity when its code starts with `SAF` or it is
  marked `fixed`, and it is not an info; a relaxation that tries gives `SAF002` at the annotation or the start of the
  file. A dependency's diagnostic is hidden unless it is such an error (`:374`; `dependency_at`, `:211`–`:228`). The
  mark `fixed` is set by `report_kept` (`core/src/defcheck.c:98`–`:104`, the std's `Allergen`'s argument), by
  `fixed_since` and `fixed_at` (`core/src/sema.c:2461`–`:2471`, a diner's allergy, plan 7's D9). `ozni_diag`
  (`core/src/ctx.h:18`–`:32`) holds a span and no link to a declaration. B1 adds `core/src/diag_fixed.def` (one row
  per code, `NAM014`) read beside the `SAF` prefix (B1's D7).
- **The registry of codes** (`core/src/diag_codes.def`): `SYN001` to `SYN018`, of which `SYN012`–`SYN014` are retired
  (`core/src/diag_retired.def`), all errors; `MAC001` to `MAC005`, all errors; `SAF001` to `SAF007`, `SAF005` retired,
  the last `SAF` line `:165`; `PKG001` to `PKG014`; `NAM024 reservedName` (`resolve.c:486`); the last line of the file
  is `EST015`. A new code is appended after the last line (`G-CORE-DIAG-APPEND`).
- **N8-15, N8-16** (the findings' `min/n15-syntax-allow`, `min/n16-limit-allow`, run again at `7afe2769`): a recipe
  with a raw pork and an options block `cooks: 1 2` gives `SYN003 unexpectedToken` and `result error`; with
  `--allow SYN`, `--allow unexpectedToken` or `--warn unexpectedToken` it is `result ok`, rc 0, and no `SAF001`;
  `build --allow SYN` writes its outputs (`build: 1 entries, 1 passed`). `--max-nodes 5 --allow nodeLimit`,
  `--max-depth 2 --allow MAC`, `--max-steps 1 --allow MAC` and `--max-input-bytes 20 --allow SYN` are `result ok`, rc
  0. An `@allow(unexpectedToken)` on the recipe and an options block's `allow: [SYN]` do not hide the error (the levels
  of a file with a syntax error are not read): `result error`.
- **A food of unknown type** (the findings' `min/t-food-typo`): `pork: Prok 200 g` is `NAM001 ["Prok"]`
  (`resolve.c:1351`–`:1358`, `report_undefined` `:1075`–`:1083`), an implicit `prok: 200 g` the same at
  `:1364`–`:1374`; `--allow undefined` or `--allow NAM` gives `result ok` and no `SAF001`. The food is made with
  `file = NONE` (`food_new`, `core/src/sema.c:754`–`:763`) and no axes; every safety judgement then reads nothing:
  `check_cooked_one` (`core/src/ledger.c:974`) has no `doneness`, `food_allergens` (`sema.c:3528`) gives none, the marks
  of `leaves:` (`:3666`) none, and the type requirements answer "holds" (`core/src/state.c:565`, `:1072`,
  `sema.c:7117`, `:7476`–`:7477`). The sweep's 327 mutants of this kind (`food-typo:type`, `food-typo:implicit`) lost
  `SAF001` 190 times, `SAF007` 77, a wash 36, `SAF006` 18 and `SAF004` 5, all when relaxed.
- **A trait misspelt** (the findings' `p20-local-misspelt`): `Alergen<wheat>` is `NAM001` and `TYP035
  traitArgumentIgnored` (`core/src/defcheck.c:220`–`:249`), `Hazzard` `NAM001`; relaxed, no `SAF004` and no `SAF001`:
  `decl_allergens` (`sema.c:1787`–`:1806`) reads a parent only when it resolves, and `cand_written(Hazard)`
  (`ledger.c:815`) is false.
- **The registry's `r08a` to `r08k`** (all eleven outputs the same at `7afe2769`): `minDonenes` (`NAM023`,
  `defcheck.c:823`–`:825`), `minDoneness: dne` (`TYP013`, `defcheck.c:1015`), `safeDoneness` (`SYN018`,
  `defcheck.c:1101`), `leavs` (`NAM023`), `leaves: alergen` (`NAM001`, `defcheck.c:307`–`:310`), a second
  `ingredient Roll` with `Allergen<wheat>` (`NAM004`, `resolve.c:458`–`:464`, the second not kept), an options block's
  `diner:` (`NAM013`, `sema.c:3203`–`:3210`, not fixed, unlike a `Diner`'s unknown field at `:2540`–`:2547`),
  `leaves: Naan` (`TYP029`, `defcheck.c:311`), `minDoneness` twice (`NAM014`, `defcheck.c:1534`, B1's) and a trait
  cycle (`MAC005 ["typeDepth", "32"]` from `decl_allergens`, `sema.c:1789`–`:1791`): each relaxed by its name ends
  `result ok` with the `SAF001`, the `SAF004` or the wash marks gone, but the last, whose `SAF001` stays.
- **An options block's unknown field** (probe `b2now/r08g-diner-field`): `Diner { allergy: [...] }` relaxed with
  `--allow unknownArgument` keeps `NAM013` and adds `SAF002` (plan 7); `diner: [...]` relaxed the same way is
  `result ok`, rc 0, with no `SAF004`.
- **L16** (the findings' `p02-req-allergen`; probe `b2now/l16`): `dish NoWheat { food: Allergen<wheet> }` and
  `dish EggOnly { food: Allergen<egg> }` given `Naan` give nothing; `food: Allergen<egg>` given `Cabbage` nothing,
  `food: Allergen` given `Cabbage` `TYP019`. `dish_fields` (`defcheck.c:568`, `:581`–`:586`) and `results`
  (`:508`, `:516`–`:521`) do not read a trait's arguments, and `ozni_sema_check_result` returns at `sema.c:7117` when
  `ozni_written_sound` is false. `tests/golden/defs/trait-arg-not-enum` pins `result ok` for `food: Allergen<wheet>`;
  it is the only input with a requirement's `Allergen<…>`.
- **Q4** (the findings' `min/t-shadow-leaves`, `p34-shadow`): a project's `ingredient Carrot` without `leaves: soil`
  is `NAM006 localOverride ["Carrot", "std.prelude"]`, an info (`check_overrides`, `resolve.c:656`–`:681`), and the
  `SAF007` is gone; the sweep's `shadow:*` mutants lost `SAF007` 224 times, a wash 64 and `SAF004` 10. The std
  declares 38 ingredients (`grep -c '^ingredient ' stdlib/prelude.ozen`). Four goldens take one's name:
  `dish/ingredient-name` (`dish Onion`, which hides the std's `Onion`, so `onion: 1 pcs` resolves to the dish,
  `TYP029`), `langitems/other-name-override` (`ingredient Onion`), `safety/allergen-bowl` and
  `safety/allergen-in-portion` (`ingredient Egg`, with `Allergen<egg>` and `leaves: allergen`);
  `langitems/reserved-each-kind`'s `ingredient Mixture` is `NAM024` already (a lang item), and `decl/ingredient`'s
  `ingredient Pork` runs `debug ast` only; no sample, renderer input or
  reference document does (`docs/concept.md` has six, outside the gates' examples).
- **N8-1** (the findings' `p19-dep-hidden`, `u6/dep`): a dependency's `Alergen<wheat>` and `Hazzard` give nothing to
  the user (`result ok`, rc 0), while the dependency checked alone gives three errors. Of the review's 16 dependency
  mutants × 4 entries, nine are `result ok` with a judgement lost; four of them by a hidden error (a food type and
  the two traits misspelt), the others by a duplicate (B1's) or a shadow (Q4). `tests/golden/packages/
  dep-diag-suppressed` pins a dependency's `LIN006` and `TYP003` hidden, `dep-saf-shown` a dependency's `SAF001`
  shown, `dep-allergen-kind` and `dep-diner-allergy` its fixed errors shown. A dependency's syntax error is shown
  (`root_pkg` is not set when the parse stops), but relaxed it gives `result ok` with no `SAF`.
- **I8-1** (the findings' `impl/i04`; probes `b2now/len251`, `b2now/len252`): a dirt with the trait `Allergen` whose
  name has 252 characters or more gives no wash and no `SCH006` (`result ok`, rc 0), one of 251 gives both
  (`dname.len + kn.len + 2 > 256`, `sema.c:3628`–`:3630`, `continue`). The kinds are texts `Allergen<k>` in
  `food.derived` (`add_allergen_kind`, `sema.c:1808`–`:1816`), read back by `food_allergens` (`:3534`–`:3536`) and
  `ozni_sema_allergen_kind` (`:3504`–`:3513`); `plan.c` builds `allergicPerson(k)` in `char buf[160]`
  (`prefixed_allergy`, `:186`–`:197`), compares dirts by text (`dirt_id`, `:245`–`:260`) and reads the kind back
  (`task_targets`, `:299`–`:300`). The texts reach the outputs: the schedule's `"dirt":"allergen(wheat)"`, the targets
  `allergicPerson(wheat)`, `SCH006`'s arguments, the IR's ` with Allergen<milk>` (21 goldens print it), and the
  renderer reads `dirt(kind)` (`renderers/lib/names.mjs:326`). `OZNI_LV_allergens` is 16 (`core/src/limits.def:12`);
  `limits/internal-allergens-*` give 16, 17 and 34 `TYP013` and never reach `MAC005`, since `AllergenKind` has nine
  values and a project cannot declare it (`NAM024`).
- **Q5**: the std declares `dirt allergen : Allergen` (`stdlib/prelude.ozen:268`) and the rule `afterAllergen`
  (`:270`, `@fixed`); eight ingredients write `allergen` in `leaves:` (`:290`, `:299`, `:386`, `:550`, `:576`, `:584`,
  `:633`, `:642`), all with `Allergen<k>`. `allergen` is no lang item (`core/src/lang_items.def` has `Allergen`,
  `AllergenKind` and `allergicPerson`). `leaves_marks` (`sema.c:3641`–`:3673`) reads only the food's own
  declaration's `leaves:` (`:3665`), so a mixture, which has no `leaves:`, leaves no allergen dirt: `mix([torn,
  leaf])` of `Naan` and lettuce gets no wash while `mix(torn)` does (probe `b2now/mix-list-naan`). 26 golden inputs
  declare an `Allergen<k>` food without `leaves: allergen` (`safety/allergen-kind-*`, `limits/internal-allergens-*`,
  `packages/dep-allergen-kind`, …); none is run with a kitchen, so none prints a wash. The five goldens that print the
  std's definitions (`actiondef/signature-until`, `api/local-not-listed`, `defs/value-slots`, `dish/definitions`,
  `estimates/definitions-section`) print the eight `leaves`. `spec/vocab/ingredients.yaml` has the same `leaves` and
  is frozen (`G-VOCAB-FROZEN`), unless plan G removed it (Q9).
- **N8-11** (the findings' `p37-cross-contact`; probe `b2now/choose-bound`): `let n = make naanPart; choose { n, s }`
  and `choose { make naanPart, make salad }` print the same IR, but the first schedules the allergic diner's cabbage
  on the board and knife that cut the `Naan` with no wash, `result ok`. `eval_choose` (`sema.c:7864`) sets
  `ir_from[j] = ir_to[j]` (`:7929`) and pushes a `pick_range` only when `ir_to[j] > ir_from[j]` (`:7964`–`:7969`); a
  bound alternative adds no node. `task_targets` (`plan.c:288`–`:316`) targets `allergicPerson(k)` from the ranges.
  No golden of `tests/golden/wash/` (17) uses `choose`; `safety/allergen-bowl` pins the written form's wash.
- **N8-8** (the findings' `p30-list-result`; probe `b2now/plate-list`): `make` of a recipe whose last value is a list
  is `Nothing` (`eval_make`, `sema.c:7602`, `:7632`–`:7638`, which drops `made_allergens`), so a plate of it is
  `TYP015 ["Food", "Nothing"]`, and `--allow type` is `result ok` with no `SAF004`. A menu's `let both = [x, y]`
  plated is `TYP015 ["Food", "List"]`, and `--allow type` drops the `SAF004` the same way. `-> Food` declared on such a
  recipe prints `TYP019 ["twoThings", ""]` (`:7347`–`:7358`). No golden makes a recipe that ends in a list.
- **N8-3, L4** (the findings' `p05-plus`, `p21-plus-drop`): `eval_binary` (`sema.c:5044`) returns an unknown value
  with no diagnostic when an operand of `+` is not a quantity (`:5065`–`:5067`), so the IR has `op mix :` with no
  input, the dropped food is `LIN006 unended` only, and `--allow unended` leaves nothing of it (a raw chicken added
  with `+` gives no `SAF001`). `TYP001` and `TYP015` are what `+` gives quantities of other dimensions or `Nothing`.
  Two goldens add foods: `args/range-reversed-size` (`mix(diced + carrotDice)`, whose output is one `TYP033`) and
  `diag/depth-exceeded` (`rice + rice + rice + rice`, `MAC002`).
- **The sweep of the review** (`u6/`): over the 1,838 runs of the goldens and samples, 464 show a safety judgement;
  the relaxation of their own diagnostics (2,491 runs) loses none; 2,678 mutants of 461 of them lost a judgement with
  `result ok` 729 times (300 as is, 429 more with every non-`SAF` name allowed). The kinds and their counts are the
  findings' table; a wash was counted by number only, so a wash made a `rinse` was missed. B1's `G-DU-SWEEP` (its
  §5) reads the cases the same way and printed `sweep: 320 cases, 387 mutants, 37 silent, …` in 2.4 seconds on 16
  processors.
- **The gates**: `ci/goals.tsv`'s rows are `GOAL GATES TIER TOOLS COMMAND PASS PICK`; the property tests run in the
  `checks` job as `python3 -B tests/props/NAME.py --ozen build/core-gcc-release/ozen` with a last line `NAME: N cases,
  0 differences` (`G-CORE-PROPS`, `ci/goals.tsv:144`–`:151`); `G-CORE-UNIT` runs `core/tests/unit/` (`test_levels.c`
  exists) and `G-CORE-UNIT-LIST` lists the tests (`core/tests/unit/tests.def`); `G-CORE-TABLES` counts 10 tables at
  `7afe2769` (11 after B1); a new code needs `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`,
  `renderers/lib/names.mjs` (its argument kinds; `soilServed: ['ingredient']`, `:156`), a case of a
  `renderers/test/*-diag-kinds.test.mjs`, `reference/diagnostics.md` and `reference/ai-guide.md` (generated by
  `tools/refgen/refgen.py`). `scripts/bump-version.sh X.Y.Z` writes `VERSION`, `stdlib/package.ozen` and
  `cli/README.md`'s bundle header. `reference/language.md:966`–`:980` lists the fixed diagnostics and says a
  dependency's are shown.

### 3.1 To confirm at the start of a phase

- P0-1: that plans A, G and B1 ended (`grep -c 'ozen-gate-exceptions.md\|ozen-docs-one-place.md\|ozen-duplicates.md'
  plans/README.md` is 3), that `v0.8.0` is the newest tag and that `estimates/package.ozen` is `0.5.0` (plan G); that
  their decisions, all decided as recommended on 2026-12-17, were carried out as written (A's D7 line form, D10
  red-first form, D11 the list of lists, D12 the comparison's rules, D13 and D15 standing goals; B1's D7 the fixed
  table's form, D8 the walk, D9 what is read after a key twice); where one was carried out otherwise, the §2, §4 and
  §5 of this file are corrected in the same commit; this plan's own decisions (decided on 2026-12-17) checked again
  against the facts at the range start; the facts of §3 at the range start (line numbers that
  moved are corrected).
- P1-1: the sweep's wall time on the `checks` runner (the first push's run) and its cases, mutants and silent losses
  at the range start, recorded in §3 (the baseline that Phases 2 to 4 lower).
- P2-1: every place a food's material is read with `file == NONE` (§3's list) and where `ozni_safety_marks` runs (after
  `check_definitions`, `core/src/run.c`); the goldens whose output gains `SAF008` (an input with an unresolved type or
  a broken declaration that a recipe uses: `names/ingredient-type-omitted`, `composite/undefined-leaf`,
  `dish/food-undefined`, `defs/name-parent`, `silent/*`, `removed/safe-doneness`, …), each a line of §9.
- P3-1: where a dependency's diagnostics are counted (after the levels of the dependency's own options, or of none);
  the goldens of `tests/golden/packages`, `bundle` and `modules` whose dependency has an error.
- P4-1: every reader of the texts `Allergen<`, `allergen(` and `allergicPerson(` in `core/src` (a `grep -n`), each
  changed; that no output of the range start's inputs changes (`G-SC-SAME` with no new line).
- P4-2: which goldens print a wash or a dirt that the trait now adds (runs with a kitchen whose foods have allergens
  without `leaves: allergen`, and mixtures of them).

---

## 4. Behaviour

### 4.1 The stops (D6)

- **S1** A syntax error relaxed by `--allow SYN` stays an error, the result is `error`, rc 1, and one `SAF002
  ["SYN"]` is at the start of the first file the project loads (`n15-syntax-allow`; for a package with a dependency,
  `deps/NAME/package.ozen`, as `--allow SAF` at the range start).
- **S2** The same holds for `--allow unexpectedToken` and for `--warn unexpectedToken` (no warning: the error is kept).
- **S3** A syntax error under an `@allow(unexpectedToken)` or an options block's `allow: [SYN]` stays an error, as at
  the range start.
- **S4** A limit relaxed keeps the errors the same run gives unrelaxed: `--max-nodes 5 --allow nodeLimit`,
  `--max-depth 2 --allow MAC`, `--max-steps 1 --allow MAC` and `--max-input-bytes 20 --allow SYN` on
  `n16-limit-allow` (whose unrelaxed runs give `MAC003` with a `SYN003`, `SYN011`, `MAC001` and `SYN010`).
- **S5** `SYN018 removedSyntax` relaxed (`r08c`, `--allow removedSyntax`) stays an error.
- **S6** `MAC005 internalLimit` relaxed (`r08h`, `--allow internalLimit`, `--allow MAC`) stays an error.
- **S7** `build`, `render`, `bundle` (in a package), `debug schedule`, `debug ir` and `check --record` with `--allow
  SYN` on a project with a syntax error exit 1; `bundle` writes no bundle file; `build` writes `out/` as a failed build
  does at the range start, with `index.json`'s status `error` and the `SYN` diagnostic an error in `diagnostics.json`
  (P1-2: the range start's `build` writes `out/` on any error, and `cli/src` is outside this plan).
- **S8** A dependency's syntax error relaxed by the user's `--allow SYN` stays shown as an error.
- **S9** `core/src/diag_fixed.def` has a category row for `SYN` and for `MAC`; `scripts/check-tables.py` refuses a
  category row whose category has no live code, and a code row whose category has a row.
- **S10** `reference/diagnostics.md` prints `- Fixed: yes` for each live code of `SYN` and `MAC`.
- **S11** A code of no listed category and no listed code (`NAM013 unknownArgument` of a call) relaxed by name is
  lowered, as at the range start.

### 4.2 Unknown material (D7, D8, D9)

- **S12** `pork: Prok 200 g` in a recipe gives `SAF008 safetyUnknown ["Prok", "NAM001"]` at the ingredients line,
  beside the `NAM001`.
- **S13** With `--allow undefined` or `--allow NAM` the cause is lowered and the `SAF008` keeps its severity, with no `SAF002`; with `--allow NAM --allow SAF` a `SAF002 ["SAF"]` is added; the result is `error`, rc 1.
- **S14** An implicit type misspelt (`prok: 200 g`) gives `SAF008 ["Prok", "NAM001"]` the same way.
- **S15** A dish whose `food:` does not resolve (`dish/food-undefined`) gives `SAF008` at the `food:`.
- **S16** A food whose declaration's parent is misspelt (`Alergen<wheat>`, `Hazzard`) gives `SAF008 [FOOD, "NAM001"]`
  at each ingredients line that holds it.
- **S17** The registry's `r08a`, `r08b`, `r08c`, `r08d`, `r08e`, `r08j` and `r08k`, each relaxed by the name of its
  error, give `SAF008` with the causes `NAM023`, `TYP013`, `SYN018`, `NAM023`, `NAM001`, `TYP029` and `NAM014`, and
  `result error`.
- **S18** A second declaration of an ingredient (`r08f`, `NAM004`) breaks the name: the recipe that holds `Roll` gives
  `SAF008 ["Roll", "NAM004"]`, and `--allow duplicateDefinition` keeps it.
- **S19** An error inside a trait (`trait Gluten : Alergen<wheat>`) breaks every food that descends from it.
- **S20** An error inside a dirt declaration breaks every food whose `leaves:` names it.
- **S21** A broken declaration that no recipe uses gives no `SAF008`.
- **S22** A declaration whose only diagnostics are warnings or infos (a `TYP003 vagueAmount` in its props, the info
  `NAM006` of a trait shadowed) is not broken.
- **S23** A recipe's own error that is not in a declaration (a step's `TYP015`, an `LIN006`) gives no `SAF008`.
- **S24** Two ingredients lines that hold the same broken type give one `SAF008` each; one line used by two entries of
  one run gives one.
- **S25** A broken food's other safety judgements are still made from what is known: `ingredient Ham : Meat, Hazard`
  with `leavs: rawMeat` and `minDoneness: done` cut raw gives both `SAF001` and `SAF008 ["Ham", "NAM023"]`.
- **S26** `SAF008` is the same in the text, JSON and SARIF outputs and whatever `--emit` asks (`G-API-EMIT-SAME`).
- **S27** `build` and `render` of a recipe with `SAF008` relaxed by `--allow NAM` exit 1; `build` writes `out/` as a failed build does (`index.json`'s status `error`, `SAF008` in `diagnostics.json`, as S7), and `render` writes no `out/`.
- **S28** The std, the estimates package, the samples and the renderer inputs give no `SAF008`.
- **S29** The phrase `diag-safety-unknown` exists in both languages, and `renderers/lib/names.mjs` gives `SAF008` the
  kinds `['name', 'name']`.

### 4.3 The marks (D8)

- **S30** The table of broken declarations has a type that is incomplete outside `core/src/safety.c` (declared in
  `core/src/safety.h`, held by pointer in `ozni_project`), so `ozni_safety_marks` is its only writer; called twice
  on one project it leaves the same table.
- **S31** The table holds each broken declaration once, with the code of its first error by position.

### 4.4 The options' diners (D10)

- **S32** An options block with an unknown field (`diner:` of `r08g`) relaxed with `--allow unknownArgument` gives
  `SAF008 ["diners", "NAM013"]` at the block's name, and `result error`.
- **S33** An error inside an options block's `cooks:` (`cooks: "two"`) gives no `SAF008` and stays relaxable.
- **S34** An error inside `diners` (plan 7's fixed `Diner { allergy: [milk] }`) also gives `SAF008 ["diners",
  "NAM013"]`, once.
- **S35** An options file given to `--options FILE`, and a block of a program's options type (`type House : Options`,
  as `safety/diner-allergy-options-type`), are read the same as a block of the project.

### 4.5 The requirements' `Allergen<k>` (D11)

- **S36** `dish NoWheat { food: Allergen<wheet> }` gives `TYP013 axisValue` at `wheet`, as a parent's
  `Allergen<wheet>` does (`defs/trait-arg-not-enum` changes).
- **S37** That `TYP013` relaxed by `--allow axisValue` keeps its severity with `SAF002`.
- **S38** `food: Allergen<egg>` given `Naan` is `TYP019 outputMismatch`; given `Egg`, nothing.
- **S39** `food: Allergen` given `Cabbage` is `TYP019` (as at the range start) and given `Naan` nothing.
- **S40** A recipe's result type `-> Allergen<egg>` matches as a dish's `food:` does.
- **S41** A mixture whose contents carry `wheat` matches `Allergen<wheat>`.

### 4.6 The std's ingredients shadowed (D12)

- **S42** A project's `ingredient Carrot` gives `NAM024 reservedName ["Carrot"]` at the declaration, an error, and no
  `NAM006` for it.
- **S43** `--allow reservedName` and `--allow NAM` keep it, with `SAF002`.
- **S44** A dependency's `ingredient Pork` gives `NAM024` in the dependency, counted by its `PKG015`, and the user's
  `make` of the dependency's recipe that holds it gives `SAF008 ["Pork", "NAM024"]`.
- **S45** `extend ingredient Carrot` (the estimates' group) gives no `NAM024`.
- **S46** A project's action, trait, dirt or enum with a std name keeps `NAM006`, an info.
- **S47** A reserved lang item's name taken by a project (`AllergenKind`) stays `NAM024` and is now kept when relaxed.

### 4.7 Dependencies (D9, D13, D23)

- **S48** A dependency with at least one error gives `PKG015 dependencyErrors [PACKAGE, COUNT]` at the user's
  `requires` entry that names it, and the user's result is `error`, rc 1 (`p19-dep-hidden`).
- **S49** `--allow dependencyErrors`, `--allow PKG` and an options block's `allow: [PKG]` keep `PKG015`, with `SAF002`.
- **S50** A dependency whose diagnostics are only warnings and infos gives no `PKG015`, and they stay hidden.
- **S51** The dependency's `SAF` errors and its fixed errors stay shown at their places and count in `COUNT`.
- **S52** `COUNT` reads each dependency diagnostic as the dependency's own annotations leave it; the user's flags and
  options do not change it either way (`--allow unended` does not lower the count of `dep-diag-suppressed`, and
  `--deny vagueAmount` or `--strict` does not add its warning to it, nor give a dependency with only warnings a
  line).
- **S53** A dependency reached only through another dependency gives its `PKG015` at the start of the project's first
  file; two dependencies with errors give two lines; a dependency reached by two paths gives one; the package
  between counts only its own errors.
- **S54** A dependency's recipe that holds a broken food gives `SAF008` at its own ingredients line, shown to the
  user; the user's `make` of it gives no second `SAF008`.
- **S55** `packages/dep-error-safety`: each of its runs (four dependencies × four safety forms × three relaxations)
  ends `result error`; the runs of `bakery`, `butcher` and `farm` have the dependency's `PKG015` and its `SAF008`,
  and the runs of `broken` its syntax error, kept (D23).
- **S56** `ozen bundle` of a project whose dependency has an error exits 1 and writes no bundle file.

### 4.8 The allergen kinds as a set (D14)

- **S57** A dirt with the trait `Allergen` whose name has 252 characters or more is washed for, with its `SCH006`, as
  one of 251 is (`len252`).
- **S58** No output of the range start's inputs changes by holding the kinds as a set (`G-SC-SAME` after P4-1 with no
  new line).
- **S59** `core/src` has no caller of `ozni_sema_allergen_kind` and no fixed buffer that composes an allergen text.

### 4.9 The dirt from the trait (D15, D16)

- **S60** A project's `ingredient Bread : Grain, Allergen<wheat>` with no `leaves:`, cut on a board before an allergic
  diner's cabbage, gets `wash board#1 after allergen(wheat)` and `SCH006` (`p37`'s `Bread`).
- **S61** The std's eight foods leave the same marks as at the range start: `egg/crack-dirt`, `wash/compat-rules` and
  `safety/allergen-bowl` do not change.
- **S62** No declaration of `stdlib/` or `estimates/` names a dirt with the trait `Allergen` in `leaves:`
  (`G-STD-ALLERGEN-DIRT`); the lint fails on such a line and on an empty std.
- **S63** A food that writes `leaves: allergen` gets each mark once: the schedule's JSON `leaves` has one
  `allergen(egg)` per resource for `safety/allergen-bowl`'s `HouseEgg`.
- **S64** A project's declaration of any kind named `allergen` (`dirt allergen`, `recipe allergen`, `options
  allergen`) is `NAM024`.
- **S65** A mixture of `Naan` and lettuce mixed in a bowl gets the bowl washed before an allergic diner's food
  (`mix-list-naan`).
- **S66** A food whose allergen comes from a trait's parent (`trait Gluten : Allergen<wheat>`) leaves the dirt.
- **S67** A food with no allergen kind leaves no allergen dirt.
- **S68** The outputs that print the std's definitions print the eight ingredients without `allergen` in `leaves`.

### 4.10 A bound alternative of `choose` (D17)

- **S69** `let n = make naanPart; choose { n, s }` with a wheat-allergic diner schedules as `choose { make naanPart,
  make salad }` does: the allergic diner's steps get `allergicPerson(wheat)` and the board is washed or the order
  avoids it.
- **S70** An alternative bound to an ingredient keeps no range, as at the range start.
- **S71** The steps of a bound recipe that no allergic diner picks get no `allergicPerson` target.

### 4.11 A `make` whose recipe ends in a list, and a plate of a list (D18, D19)

- **S72** `make` of a recipe whose last value is a list gives a list whose items carry the recipe's allergens; plated
  for a wheat-allergic diner it gives `SAF004` beside the plate's `TYP015 ["Food", "List"]`.
- **S73** `--allow type` keeps that `SAF004`, and the result is `error`.
- **S74** `-> Food` declared on such a recipe prints `TYP019` with the list's type as its second argument.
- **S75** A menu's `let both = [x, y]` plated gives `SAF004` beside the `TYP015`, and `--allow type` keeps it.
- **S76** A recipe that ends in a food or a tuple makes what it made at the range start.

### 4.12 Arithmetic on foods (D20)

- **S77** `chicken + bread` gives `TYP043 foodArithmetic ["+", "Food"]` at the expression, an error, and no `LIN006`
  for either food.
- **S78** `--allow foodArithmetic` and `--allow TYP` keep it, with `SAF002`.
- **S79** `-`, `*` and `/` with a food, a list or a choice operand give `TYP043` with their operator.
- **S80** A food divided by a quantity (`divide_food`) and arithmetic on quantities (`5 min + 3 min`, `5 min + 3 g`'s
  `TYP001`) are as at the range start.
- **S81** `args/range-reversed-size` gains `TYP043 ["+", "Food"]`, and `diag/depth-exceeded` keeps its `MAC002` and
  gives no `TYP043` (the checks stop).

### 4.13 The sweep (D21, D22)

- **S82** `G-CORE-SAFETY-SWEEP` passes with `safety_sweep: N cases, M mutants, 0 silent, E excused, K closed`, `N` and
  `M` at least 1.
- **S83** The tool's kinds are those of the table below; each kind applies to at most its first two matches in a file.
- **S84** Each mutant runs as is, with every non-`SAF` name it shows allowed but `washInserted` (up to four rounds),
  with every category it shows allowed, and with every name it shows warned.
- **S85** A mutant is silent when a run of it ends `result ok` with a safety judgement fewer than its case, the wash
  tasks compared as a multiset of `(resource, method, dirt)` (D22).
- **S86** A line of `scripts/safety-sweep-exceptions.txt` excuses the silent mutants of its case and kind; a line whose
  reason has fewer than six words is refused; a line that excuses nothing is `stale:` and fails.
- **S87** The tool fails on a tree with no case that shows a safety judgement.
- **S88** The mutants include the files of a case's dependencies (`deps/`), so a dependency's error is swept.

| Kind | Mutation (first two matches per file) | From |
| --- | --- | --- |
| `syntax-elsewhere` | append an options block `options sweepBroken { cooks: 1 2 }` | N8-15 |
| `limit` | run with `--max-nodes 5` (a flag, not a text) | N8-16 |
| `trait-typo:Allergen`, `trait-typo:Hazard` | `Allergen<` → `Alergen<`, `Hazard` → `Hazzard` | the review |
| `kind-typo:trait`, `kind-typo:diner` | a kind of `Allergen<k>` or of `allergies: [k]` misspelt | the review |
| `food-typo:type`, `food-typo:implicit` | an ingredients line's type misspelt; an implicit type written misspelt | the review |
| `field-typo:minDoneness`, `field-typo:leaves` | `minDoneness:` → `minDonenes:`, an ingredient's `leaves:` → `leavs:` (not an action's `leaves: X on Y`) | `r08a`, `r08d` |
| `value-typo:minDoneness`, `value-typo:leaves` | the value of `minDoneness:` misspelt; a dirt of an ingredient's `leaves:` misspelt | `r08b`, `r08e` |
| `options-typo:diners` | `diners:` → `diner:` | N8-18 |
| `shadow:traits`, `shadow:leaves`, `shadow:both` | a std ingredient the input uses, written again without its safety traits, its safety dirts, or both | the review, N8-9 |
| `redeclare` | an ingredient of the input declared again with its `Allergen` and `Hazard` parents removed | `r08f` |
| `plus`, `compare` | `mix([a, b])` → `mix(a + b)`, → `mix(a == b)` | N8-3, the audit |
| `food-typo:buy` | the type of a `buy` misspelt | the audit |
| `food-typo:alias` | the first member of an alias misspelt | the audit (P5-3) |
| `typearg-first`, `typearg-last` | `<doneness: X` → `<doneness: done, doneness: X`, → `<doneness: X, doneness: done` | B1 |
| `allergen-kind` | `Allergen<k>` → `Allergen<kind: k, kind: k>` | B1 |
| `initial-before` | before an `initial: {`, a line `initial: { doneness: done, temp: room }` | B1 |
| `record-key` | an `initial: { … }` that writes `doneness` gains `, doneness: done` | B1 |
| `leaves-before`, `leaves-after` | an ingredient's `leaves: L` gets a line `leaves: light` before it, after it | B1 |
| `diners-before`, `diners-after` | a line `diners: [Diner {}]` before, after a `diners:` line whose brackets balance | B1 |
| `allergies-before`, `allergies-after` | `allergies: [A]` → `allergies: [], allergies: [A]`, → `allergies: [A], allergies: []` | B1 |
| `shadow:dirt`, `shadow:trait` (not in the default set, S112) | a std dirt or trait the input uses, written again without its `Hazard`, `Allergen` or `Soiled` parent | D12's alternative |
| `action-typo:leaves`, `name-typo:make`, `name-typo:plate` (not in the default set, S112) | an action's `leaves: X on Y` → `leavs:`; the recipe of a `make` misspelt; the name a plate holds misspelt | the audit (P5-3), §8 |

### 4.14 The documents

- **S89** `reference/language.md`'s section on the fixed diagnostics names `safetyUnknown`, `dependencyErrors`,
  `foodArithmetic`, `reservedName` and the categories `SYN` and `MAC`, says what makes a material unknown and that a
  dependency's errors are one line, with an example that `G-DOCS-EXAMPLES` runs.
- **S90** `reference/language.md` says that `Allergen<k>` leaves the dirt `allergen` and that `+` does not combine
  foods; `reference/std.md` lists the eight ingredients without `allergen` in `leaves`.
- **S91** `reference/diagnostics.md` and `reference/ai-guide.md` hold `SAF008`, `PKG015` and `TYP043` with their
  phrases (`G-DOCS-REFERENCE`).

### 4.15 Boundaries and the release

- **S92** Every output of the goldens, the samples and the renderer inputs that differs between the range start and
  `HEAD` is accepted by a `- Changed output:` line of §9, and nothing else differs (`G-SC-SAME`).
- **S93** No file of `cli/src`, `schemas/`, `bindings/`, `estimates/`, `samples/`, `spec/` or `renderers/` but
  `renderers/lib/names.mjs` and `renderers/test/*.test.mjs` changes, and no file of `core/` outside §4.17's list
  (`G-SC-SURFACE`).
- **S94** `VERSION` and `stdlib/package.ozen` are `0.9.0` at the commit of the tag `v0.9.0`, and the release
  `v0.9.0` is published with its assets (`G-SC-RELEASE`, `G-REPO-RELEASE-PUBLISHED`).
- **S95** `estimates/package.ozen` stays `0.5.0`, the version plan G gave it, so `0.9.0` carries the estimates
  `0.5.0` (`G-REPO-EST-VERSION`, plan A).
- **S96** `build` of `samples/T1` and `check` of `tests/golden/menus/output-contains.ozen` take at most 1.5 times as
  long as at `v0.8.0` (`G-CORE-SPEED`, plan A).

### 4.15.1 Added by the audit of the draft

- **S97** A menu's `let raw = buy Prok 200 g` gives `SAF008 ["Prok", "NAM001"]` at the `buy`, and `--allow NAM` keeps
  it (D9).
- **S98** `mix(miso == pork)`, `mix(miso < pork)` and `mix(miso and pork)` give `TYP043` with their operator, and no
  `LIN006` (D20).
- **S99** `dish Onion` (`dish/ingredient-name`) gives `NAM024 ["Onion"]` (D12).
- **S100** A declaration named `Mixture`, `Oil` or `Assembly` gives one `NAM024`, not two
  (`langitems/reserved-each-kind` unchanged).
- **S101** `VanillaIce` cut on a board in a run with a kitchen gives its marks in the order `starch`, then
  `allergen(milk)` in the schedule's JSON (D15).
- **S102** `SAF008` is the same with the estimates on and off, and an error inside an `estimates { … }` section or an
  `extend ingredient` marks nothing (D8).
- **S103** `renderers/lib/names.mjs` gives `PKG015` the kinds `['name', 'value']` and `TYP043` `['name', 'name']`;
  `SAF008 ["diners", "NAM013"]` and `["Prok", "NAM001"]` render in English and Japanese as `sc-diag-kinds.test.mjs`
  writes them.
- **S104** The sweep applies a kind to at most its first two matches in a file, relaxes in at most four rounds, and
  `--list-kinds` prints the kinds of its default set.
- **S105** The outputs of `safety/allergen-bowl` and `safety/allergen-in-portion` at `HEAD`, with `HouseEgg` read as
  `Egg` and the spans masked, equal those of the range start without their `NAM006` line.
- **S106** An options block's `allow: [MAC]` with a limit keeps the limit's error, as at the range start.
- **S107** A plate of a tuple that holds a food with an allergen gives `SAF004` beside its type error (D19).
- **S108** A part of an ingredient with `Allergen<k>` and a value of a `contains` type that holds one leave the dirt
  `allergen` (D16).
- **S109** When the causes of one `SAF008` lie in two files, its cause is the first file's by the order the project
  loads its files (D7).
- **S110** A bundle file that holds a dependency's module with a broken ingredient gives `SAF008` at its use, and
  `--allow NAM` keeps it.
- **S111** The sweep fails on a run whose `SAF008` names a cause that is neither in the same output nor behind a
  `PKG015` of the same output.
- **S112** A kind outside the sweep's default set (`shadow:dirt`, `shadow:trait`, `action-typo:leaves`, `name-typo:make`, `name-typo:plate`) runs only when `--kinds` names it, and does not count towards the standing goal.

### 4.15.2 Added by the audit (P5-3)

- **S113** An alias whose member does not resolve (`alias TofuOrPork = Tofu | Prok`), or that holds another error,
  gives `SAF008 [ALIAS, CAUSE]` at the ingredients line, the `buy` or the dish's `food:` that names it or an alias
  that names it, and `--allow undefined` or `--allow NAM` keeps it (D8, D9).

### 4.16 The changed outputs (predicted; §9 holds the lines)

- Phase 1: the new goldens (`levels/stops-fixed`, `packages/dep-syntax-fixed`) by context; any golden whose input
  relaxes a `SYN` or `MAC` code by category or by name, by a flag, an annotation or an options block (P1-2 lists them
  with a `grep -rlE` over `tests/golden` of `SYN|MAC` and the names of the live `SYN` and `MAC` codes of
  `core/src/diag_codes.def` beside `allow`, `warn` or `deny`; at writing only `removed/retired-select`, whose names are
  retired and give `NAM017`).
- Phase 2: the goldens of §3.1's P2-1 list gain `SAF008` (by context); `defs/trait-arg-not-enum` gains `TYP013`;
  `dish/ingredient-name` and `langitems/other-name-override` give `NAM024` for `Onion`; `safety/allergen-bowl` and
  `safety/allergen-in-portion` rename `Egg` (their `NAM006` line leaves, the name changes in their outputs); the
  safety goldens of plan 7's diners (`safety/diner-allergy-*`, `config/options-bad-field`, `people/diner-type`) gain
  `SAF008 ["diners", …]` where §4.4 says; the definitions' paths list `SAF008` (as plan 8's `EST015` did).
- Phase 3: `packages/dep-diag-suppressed` gains `PKG015 ["dashi", "1"]` and `result error`; `dep-saf-shown`,
  `dep-allergen-kind` and `dep-diner-allergy` gain their `PKG015`; the definitions' paths list `PKG015`.
- Phase 4: none by P4-1; P4-2 the definitions' paths (the std's eight `leaves`, the lang item) and the runs with a
  kitchen whose foods have allergens without `leaves: allergen` or are mixtures of them; P4-3, P4-4 and P4-5 their
  new goldens, `args/range-reversed-size` (S81) and the definitions' paths for `TYP043`.
- `reference/diagnostics.md`, `reference/ai-guide.md`, `reference/language.md` and `reference/std.md` are documents,
  outside the comparison.

### 4.17 Where the code goes

| Part | Files |
| --- | --- |
| D6 | `core/src/diag_fixed.def` (the category rows), `core/src/levels.c` (read them), `tests/cli/sc-stops-fixed.sh` (new), `core/tests/unit/test_levels.c`, `core/tests/unit/tests.def`, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `tools/refgen/refgen.py`, `scripts/test-refgen.sh` |
| D7 to D10 | `core/src/diag_codes.def` (`SAF008`), `core/src/safety.c` and `core/src/safety.h` (new: `ozni_safety_marks`, the table's incomplete type and its lookups), `core/tests/unit/test_safety.c` (new), `tests/cli/sc-safety-unknown.sh` (new), `core/src/resolve.h` (the table's pointer in `ozni_project`), `core/src/run.c` (its call), `core/src/sema.c` (the reports at the ingredients line, the dish's `food:`, the `make`, the options), `core/src/sema_int.h`, `core/CMakeLists.txt`, `core/README.md`, `scripts/layers.txt`, `core/tests/diag-names.txt` |
| D11 | `core/src/defcheck.c` (`dish_fields`, `results`, `written_states`), `core/src/sema.c` (`ozni_sema_check_result`), `core/src/state.c` (`satisfies_alt`) |
| D12 | `core/src/resolve.c` (`check_overrides`), `core/src/diag_fixed.def` |
| D13 | `core/src/diag_codes.def` (`PKG015`), `core/src/levels.c` (the count and the line), `core/src/diag_fixed.def`, `tests/cli/sc-dep-error-bundle.sh` (new) |
| D14 | `core/src/sema.c` (`add_allergen_kind`, `add_decl_allergens`, `inherit_traits`, `add_contains_traits`, `food_allergens`, `collect_allergens`, `dirt_marks`, `meta_push`, `put_food_line`), `core/src/sema_int.h` (`food`, `wmark`), `core/src/plan.c` (`prefixed_allergy`, `dirt_cases`, `dirt_id`, `task_targets`), `core/src/plan.h`, `core/src/plan_out.c` |
| D15, D16 | `core/src/lang_items.def` (`allergen`), `core/src/sema.c` (`leaves_marks`), `stdlib/prelude.ozen` (the eight lines), `scripts/rules_core.py` (`allergen-dirt`), `scripts/test-rules-core.sh`, `reference/std.md` |
| D17 | `core/src/sema.c` (`eval_make`, `eval_choose`, `ozni_sema_food_copy`), `core/src/sema_int.h` (`food`) |
| D18, D19 | `core/src/sema.c` (`eval_make`, `ozni_sema_check_recipe_output`, `plate_allergens`) |
| D20 | `core/src/diag_codes.def` (`TYP043`), `core/src/sema.c` (`eval_binary`), `core/src/diag_fixed.def` |
| D21, D22 | `scripts/safety-sweep.py`, `scripts/safety-sweep-exceptions.txt`, `scripts/test-safety-sweep.sh`, `scripts/selftests.txt` (the tool and its self-test), `scripts/check-gates.py` (the exception list's key), `ci/goals.tsv`, `docs/gates.md` |
| All codes | `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `renderers/test/sc-diag-kinds.test.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `reference/language.md` |
| D2 | `VERSION`, `stdlib/package.ozen`, `cli/README.md` (`scripts/bump-version.sh`) |

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates of
§6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-SC-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-SC-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those of §9; it runs plan A's `G-CORE-SPEED` and `G-REPO-PUBLIC` (S96, D3) |
| `G-SC-CI` | the fourth block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-SC-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale` (with the share plan A adds, if it does), with no `removed:` or `stale:` line (S92); `K` is 0 before Phase 1's goldens |
| `G-SC-SURFACE` | the second block below | `surface: 0 0 0` (S93, S95) |
| `G-SC-LIST-KINDS` | the fifth block below | `kinds: 0 differ` (S83, S104): the tool's default kinds are the rows of §4.13 but those S112 names |
| `G-SC-KINDS` | the third block below | `safety_sweep: N cases, M mutants, 0 silent, E excused, K closed` with `N` and `M` at least 1, for the kinds the phases so far closed (S82): from the phase gate P1 on |
| `G-SC-RELEASE` | the fourth block below | `release: ok` (S94) |

```bash
SC=plans/ozen-safety-closed.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$SC")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-SC-SAME (S92): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$SC" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
# G-SC-SURFACE (S93, S95): the folders the plan does not touch, core/ outside §4.17's files, and the estimates' version
SC=plans/ozen-safety-closed.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$SC")
a=$(git diff --name-only "$START" HEAD -- cli/src schemas bindings estimates samples spec renderers \
  ':!renderers/lib/names.mjs' ':!renderers/test/*.test.mjs' | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/src/diag_fixed.def' ':!core/src/diag_codes.def' \
  ':!core/src/levels.c' ':!core/src/safety.c' ':!core/src/safety.h' ':!core/src/resolve.h' ':!core/src/resolve.c' \
  ':!core/src/run.c' ':!core/src/sema.c' ':!core/src/sema_int.h' ':!core/src/state.c' ':!core/src/defcheck.c' \
  ':!core/src/plan.c' ':!core/src/plan.h' ':!core/src/plan_out.c' ':!core/src/lang_items.def' \
  ':!core/CMakeLists.txt' ':!core/README.md' ':!core/tests/diag-names.txt' ':!core/tests/unit/test_levels.c' \
  ':!core/tests/unit/test_safety.c' \
  ':!core/tests/unit/tests.def' | wc -l)
c=$(git diff "$START" HEAD -- estimates/package.ozen | grep -c '^[-+] *version:')
echo "surface: $a $b $c"
```

```bash
# G-SC-KINDS (S82): the sweep over the kinds closed so far; KINDS is the line of the last phase gate recorded in §6
KINDS="syntax-elsewhere,limit,typearg-first,typearg-last,allergen-kind,initial-before,record-key,leaves-before,leaves-after,diners-after,diners-before,allergies-after,allergies-before"
# from the phase gate P2 on, add: food-typo:type,food-typo:implicit,food-typo:buy,trait-typo:Allergen,trait-typo:Hazard,kind-typo:trait,kind-typo:diner,field-typo:minDoneness,field-typo:leaves,value-typo:minDoneness,value-typo:leaves,options-typo:diners,shadow:traits,shadow:leaves,shadow:both,redeclare
# from the phase gate P4 on, add: plus,compare (and every kind is then closed: the tool is run with no --kinds)
python3 -B scripts/safety-sweep.py --ozen build/core-gcc-release/ozen --kinds "$KINDS" | tail -n 1
```

```bash
# G-SC-CI, G-SC-RELEASE
SC=plans/ozen-safety-closed.md
# G-SC-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-SC-RELEASE (S94): the tag is at the commit "Release 0.9.0" or a commit after it (re-decided at P5-5), its VERSION
# is 0.9.0, and the release has assets
r=$(git log --grep '^Release 0.9.0$' -1 --format=%H)
n=$(gh release view v0.9.0 --json assets -q '.assets | length')
u=$(gh run list --workflow release.yml --branch v0.9.0 --json conclusion -q '.[0].conclusion')
[ -n "$r" ] && git merge-base --is-ancestor "$r" 'v0.9.0^{commit}' && [ "$(git show v0.9.0:VERSION)" = 0.9.0 ] &&
  git show v0.9.0:stdlib/package.ozen | grep -q '^ *version: "0.9.0"' && [ "$u" = success ] &&
  [ "${n:-0}" -ge 1 ] && echo "release: ok" || echo "release: tag, version, run or assets wrong"
```

```bash
# G-SC-LIST-KINDS (S83, S104): the tool's default kinds against §4.13's table (but the kinds S112 leaves out)
SC=plans/ozen-safety-closed.md
t=$(mktemp) u=$(mktemp)
python3 -B scripts/safety-sweep.py --list-kinds | sort > "$t"
sed -n '/^### 4\.13/,/^### 4\.14/p' "$SC" | grep '^| `' | grep -v 'not in the default set' | cut -d'|' -f2 |
  grep -oE '`[^`]+`' | tr -d '`' | sort > "$u"
echo "kinds: $(diff "$t" "$u" | grep -c '^[<>]') differ"
rm -f "$t" "$u"
```

`G-SC-KINDS` runs the build of `HEAD` and the tool P1-1 adds; its kinds grow with the phases, so a phase cannot
leave a kind it closed open again. It is the standing `G-CORE-SAFETY-SWEEP` restricted to a list of kinds; at the
phase gate P4 and after, the tool runs with every kind (`G-CORE-SAFETY-SWEEP` itself). A mutant that loses a
judgement through a kind not yet closed is not counted until its phase. When plan A made the time and the personal
paths standing goals (D3), `G-SC-PUSH` runs them; otherwise P0-1 adds B1's `G-DU-TIME` and `G-DU-PUBLIC` blocks here
as `G-SC-TIME` and `G-SC-PUBLIC`, with this file's path.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-SAFETY-SWEEP` (new) | `checks` (from P5-1; `plan:plans/ozen-safety-closed.md` from P1-1) | S82–S88: `python3 -B scripts/safety-sweep.py --ozen build/core-gcc-release/ozen`, passing on `^safety_sweep: ([1-9][0-9]*) cases, [1-9][0-9]* mutants, 0 silent, [0-9]+ excused, [0-9]+ closed$` |
| `G-STD-ALLERGEN-DIRT` (new) | `lint` (from P4-2) | S62: `python3 -B scripts/rules_core.py allergen-dirt`, passing on `^allergen-dirt: ([1-9][0-9]*) items, 0 failed$` (plan A's line form; the items are the declarations read) |
| `G-CORE-UNIT`, `G-CORE-UNIT-LIST` | `linux`, `lint` | S1–S4, S11: `test_levels_fixed_stops`; S30, S31: `test_safety_marks_once` |
| `G-CORE-GOLDEN` | `linux` | S1–S81: the goldens of §5.2 and the changed outputs of §9 |
| `G-CORE-TABLES` | `lint` | S9: the category rows of `core/src/diag_fixed.def` |
| `G-CORE-LAYERS` | `lint` | `core/src/safety.c` at the layer `check` |
| `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND` | `lint` | `SAF008`, `PKG015` and `TYP043` appended |
| `G-CORE-LANG-ITEMS` | `lint` | the lang item `allergen` (D15) |
| `G-API-EMIT-SAME`, `G-API-SCHEMA` | `checks` | S26: the new codes the same whatever `--emit` asks; the JSON of the new goldens |
| `G-API-ESTIMATES-LAYER` | `checks` | S102: `SAF008` the same with the estimates on and off and with the package's variants |
| `G-CLI-TESTS` | `linux` | S7, S27, S56: `tests/cli/sc-stops-fixed.sh`, `sc-safety-unknown.sh`, `sc-dep-error-bundle.sh` (exit status, a failed build's `out/`, no `out/` of `render`, no bundle file) |
| `G-SAMPLE-CHECK`, `G-STD-CHECK`, `G-REND-OUTPUTS` | `checks` | S28, S61: the samples, the std and the rendered outputs unchanged |
| `G-STD-PHRASES`, `G-REND-TESTS` | `checks` | S29: the phrases of the three codes; `sc-diag-kinds.test.mjs` |
| `G-DOCS-REFERENCE`, `G-DOCS-EXAMPLES` | `checks` | S89–S91: the generated references and the examples of the fixed diagnostics |
| `G-CORE-PROPS` | `checks` | the property tests on the goldens with the new codes |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `scripts/test-safety-sweep.sh`, `scripts/test-rules-core.sh` `allergen-dirt-*`, `scripts/test-check-tables.sh` and `scripts/test-refgen.sh` (§5.2) |
| `G-REPO-EXCEPTIONS` (plan A) | `lint` | S86: `scripts/safety-sweep-exceptions.txt` a key of its table, read by `G-CORE-SAFETY-SWEEP` |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION`, `G-REPO-TEST-NAMES` | `checks`, `lint` | the goldens red at their parent; the green ones listed; no one-letter name in the new goldens |
| `G-REPO-VERSION`, `G-REPO-EST-VERSION` (plan A) | `checks`, `lint` | S94, S95 |
| `G-REPO-RELEASE-PUBLISHED` | `publish` | S94: the release `v0.9.0` |
| `G-CORE-SPEED`, `G-REPO-PUBLIC` (plan A) | `gate`, `lint` | S96; no personal path in the range |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a golden
green when added is a commit of its own (D1). Each golden's expected output is written by hand from §4 (the code, the
place, the arguments), not copied from the build that passes. Names of recipes, menus and `let`s have two letters or
more (`G-REPO-TEST-NAMES`).

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-safety-sweep.sh`: `sweep-two-matches` (a file with three matches of a kind gives two mutants), `sweep-rounds` (a fake `ozen` that shows a new name at each round stops after four), `sweep-list-kinds` (`--list-kinds` prints the default set), `sweep-cause-missing` (a `SAF008` whose cause is not in the output fails, S111), `sweep-measured-kind` (`shadow:dirt` runs only when named, S112), `sweep-silent` (a fake `ozen` whose mutant run is `result ok` with one `SAF001` fewer: `1 silent`), `sweep-closed` (the mutant keeps a fixed error: `0 silent, … 1 closed`), `sweep-rinse` (the same number of wash tasks, one `rinse` for a `wash`: `1 silent`, D22), `sweep-excused` (a line of the exceptions for the case and kind: `1 excused`), `sweep-stale` (a line that excuses nothing: `stale:`, exit 1), `sweep-reason-short` (a reason of five words: refused, exit 1), `sweep-empty` (no case shows a judgement: exit 1), `sweep-deps` (a mutant in `deps/` is run), `sweep-kinds` (`--kinds` limits the kinds); the line of `scripts/selftests.txt`; the row `G-CORE-SAFETY-SWEEP` with the gate `plan:plans/ozen-safety-closed.md`, its tools `py:yaml`; `G-SC-LIST-KINDS` | S82–S88, S104, S111, S112 | P1-1 |
| `core/tests/unit/test_levels.c` `test_levels_fixed_stops` (a parsed project with `SYN003`, `SYN018`, `MAC003` and `MAC005`, relaxed by name, by category and by `--warn`, each kept with one `SAF002`; `SYN018` and `MAC005` also by an annotation and an options block, which are kept at the range start for `SYN003` and `MAC003` already; `NAM013` of a call relaxed by name lowered); red golden `levels/stops-fixed` (`n15-syntax-allow` with `--allow SYN`, `--allow unexpectedToken`, `--warn unexpectedToken`, `--format json`, `--format sarif`, `debug schedule`, `debug ir`, `check --record`; `n16-limit-allow` with the four limit runs of S4, each beside its unrelaxed run; `r08c` with `--allow removedSyntax`; `r08h` with `--allow internalLimit` and `--allow MAC`); red CLI case `tests/cli/sc-stops-fixed.sh` (`build`, `render` and, in a package, `bundle` with `--allow SYN`: exit 1, `build`'s `out/` a failed build's, no `out/` of `render`, no bundle file; S7); green golden `levels/stops-annotation` (S3, S106, the same at the parent); red package golden `packages/dep-syntax-fixed` (S8); `scripts/test-check-tables.sh` `fixed-category-dead`, `fixed-code-under-category`; `scripts/test-refgen.sh` with `- Fixed: yes` under a `SYN` and a `MAC` code | S1–S11, S106 | P1-2 |
| red goldens `safety/unknown-type` (S12–S14, S24, S26, S97, S102: `Prok` typed and implicit and in a menu's `buy`, two lines and two entries, runs as is, `--allow undefined`, `--allow NAM`, `--allow NAM --allow SAF`, `--format json`, `--format sarif`, `--estimates off`, and an ingredient whose `estimates { … }` section names an unknown key, which gives no `SAF008`), red CLI case `tests/cli/sc-safety-unknown.sh` (`build` and `render` with `--allow NAM`: exit 1, `build`'s `out/` a failed build's, no `out/` of `render`; S27), `core/tests/unit/test_safety.c` `test_safety_marks_once` (S30, S31), `safety/unknown-parent` (S16, S19: `Alergen<wheat>`, `Hazzard`, a broken `trait Gluten`), `safety/unknown-fields` (S17: one entry per `r08a`, `r08b`, `r08c`, `r08d`, `r08e`, `r08j`, `r08k`, each with the run that relaxes its error), `safety/unknown-redeclared` (S18), `safety/unknown-dirt` (S20), `safety/unknown-still-judged` (S25), `safety/unknown-first-cause` (S31: a declaration with two errors names the first), `safety/unknown-cause-files/` (S109: a folder golden whose causes lie in two modules); green golden `safety/unknown-unused` (S21–S23: a broken declaration no recipe uses, a declaration with a warning, a step's `TYP015`); the expected outputs of the goldens §3.1 lists for P2-1 and of `dish/food-undefined` (S15); the definitions' paths (`SAF008` listed); `renderers/test/sc-diag-kinds.test.mjs` (S29, S103: `["diners", "NAM013"]` and `["Prok", "NAM001"]` in both languages); `G-STD-PHRASES` (S29); `G-SAMPLE-CHECK`, `G-STD-CHECK` (S28); `G-API-ESTIMATES-LAYER` (S102) | S12–S31, S97, S102, S103, S109 | P2-1 |
| red golden `safety/options-diners-typo` (S32, S34, S35: `diner:` relaxed, `Diner { allergy: … }` relaxed, the same block as a `--options FILE` and as a block of `type House : Options`); green golden `config/options-cooks-error` (S33); the expected outputs of plan 7's diner goldens where §4.4 adds `SAF008` | S32–S35 | P2-2 |
| red golden `safety/requirement-allergen` (S37–S41: a dish's `food: Allergen<egg>` given `Naan` and `Egg`, `food: Allergen` given `Cabbage` and `Naan`, `-> Allergen<egg>`, a mixture with `Naan` for `Allergen<wheat>`, `--allow axisValue`); the expected output of `defs/trait-arg-not-enum` (S36) | S36–S41 | P2-3 |
| red goldens `names/std-ingredient-reserved` (S42, S43, S45: `ingredient Carrot`, relaxed by name and by `NAM`, beside an `extend ingredient Carrot` in an estimates section), `names/reserved-fixed` (S47: `enum AllergenKind` relaxed by `--allow reservedName`), red package golden `packages/dep-shadow-std` (S44, the dependency's `ingredient Pork` without `Hazard`, the user's `make` of its recipe); the expected outputs of `dish/ingredient-name` (`dish Onion`, S99) and `langitems/other-name-override` (`NAM024`; `peel` and `Fatty` keep `NAM006`, S46); `langitems/reserved-each-kind` unchanged (S100, `G-SC-SAME`); the inputs of `safety/allergen-bowl` and `safety/allergen-in-portion` with `HouseEgg` and their outputs, and the command of S105 (below) | S42–S47, S99, S100, S105 | P2-4 |
| red package goldens `packages/dep-error-line` (S48, S49, S52, S53: a dependency with an error, relaxed by `--allow dependencyErrors`, `--allow PKG`, an options block, `--allow unended`, and raised by `--deny vagueAmount` and `--strict`; a dependency of a dependency; two dependencies; one reached by two paths), `packages/dep-error-make` (S54), `packages/dep-error-safety` (S55, D23), `bundle/dep-error-bundled` (S110); red CLI case `tests/cli/sc-dep-error-bundle.sh` (`ozen bundle`: exit 1, no bundle file; S56); green package golden `packages/dep-warnings-only` (S50, with `--deny vagueAmount` and `--strict`); the expected outputs of `packages/dep-diag-suppressed`, `dep-saf-shown`, `dep-allergen-kind`, `dep-diner-allergy` (S51); the definitions' paths (`PKG015` listed) | S48–S56, S110 | P3-1 |
| red golden `wash/allergen-long-dirt` (S57: dirts of 251 and 252 characters, `--kitchen home --options today`, the schedule's JSON); `G-SC-SAME` with no new line (S58); `grep -c 'ozni_sema_allergen_kind' core/src/*.c` all 0 and no `char buf[` in `dirt_marks` or `prefixed_allergy` (S59) | S57–S59 | P4-1 |
| red goldens `wash/allergen-from-trait` (S60, S66, S67, S108: `Bread` without `leaves:`, a `Gluten` descendant, a food with no allergen, a part of `Bread`, a value of a `contains` type that holds `Naan`), `wash/allergen-order` (S101, `VanillaIce`, the schedule's JSON), `wash/allergen-mixture` (S65), `wash/allergen-once` (S63, `HouseEgg` with `leaves: allergen`, the schedule's JSON), `names/dirt-allergen-reserved` (S64); the expected outputs of the definitions' paths (S68); `scripts/test-rules-core.sh` `allergen-dirt-pass`, `allergen-dirt-hand-written`, `allergen-dirt-trait-descendant`, `allergen-dirt-empty` (S62); `G-SC-SAME` on `egg/crack-dirt`, `wash/compat-rules` and `safety/allergen-bowl` (S61) | S60–S68, S101, S108 | P4-2 |
| red golden `wash/choose-bound` (S69, S71: `lunch1` and `lunch3` of `p37`, a diner who picks the other alternative); green golden `wash/choose-bound-ingredient` (S70) | S69–S71 | P4-3 |
| red goldens `safety/make-list-allergen` (S72–S74), `safety/plate-list-allergen` (S75, S107: a list and a tuple); `G-SC-SAME` on the goldens that make a food or a tuple (S76) | S72–S76, S107 | P4-4 |
| red golden `args/food-arithmetic` (S77–S79, S98: `+`, `-`, `*`, `/`, `==`, `<`, `and` with foods, a list and a choice, on the left and on the right of a quantity, relaxed by name and by `TYP`); green golden `args/quantity-arithmetic` (S80); the expected outputs of `args/range-reversed-size` and `diag/depth-exceeded` (S81); the definitions' paths (`TYP043` listed) | S77–S81, S98 | P4-5 |
| red golden `safety/unknown-alias` (S113: an alias with a misspelt member, relaxed and not; an alias of misspelt members only; an alias of an alias; a `buy` of an alias in a menu with a wheat-allergic diner); `sweep-list-kinds` of `scripts/test-safety-sweep.sh` with `food-typo:alias`; green package golden `packages/dep-own-allow` (S52: a dependency's own `@allow(unended)` and `@allow(undefined)`) | S52, S113 | P5-3 |
| `G-DOCS-EXAMPLES`, `G-DOCS-REFERENCE`; in the section of `reference/language.md` that holds `fixedSeverity`, each of `safetyUnknown`, `dependencyErrors`, `foodArithmetic`, `reservedName`, `` `SYN` `` and `` `MAC` `` at least once; `grep -c 'leaves:.*allergen' reference/std.md` 0 | S89–S91 | P5-2 |
| `G-SC-SAME`, `G-SC-SURFACE` and `G-SC-KINDS` at each gate | S82, S92, S93, S95 | every gate |
| `G-SC-RELEASE`; `G-REPO-RELEASE-PUBLISHED`; `G-REPO-EST-VERSION`; `G-CORE-SPEED` | S94–S96 | P5-5 |

S105's command (P2-4), which prints `renamed: 0 differ`:

```bash
SC=plans/ozen-safety-closed.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$SC")
n=0
for g in allergen-bowl allergen-in-portion; do
  m() { sed -E 's/HouseEgg/Egg/g; s/[0-9]+:[0-9]+-[0-9]+:[0-9]+/SPAN/g; s/infos=[0-9]+/infos=N/' | grep -v 'NAM006'; }
  diff <(git show "$START:tests/golden/safety/$g.out" | m) <(m < "tests/golden/safety/$g.out") >/dev/null || n=$((n + 1))
done
echo "renamed: $n differ"
```

The machine checks cover the stops, the unknown material, the options' diners, the requirements, the shadowing, the
dependencies' line, the allergen set and dirt, `choose`, `make`, `+`, the sweep, the documents and the release; §8
holds what a person reads: the words of the new codes, whether `SAF008` beside its cause reads as one fault, and
whether D12's line (ingredients only) is where it should be.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `levels/stops-fixed` (`--allow SYN`); `test_levels_fixed_stops` | drop the `SYN` category row | P1-2 |
| S1 | data | `levels/stops-fixed` (`SAF002 ["SYN"]` once, at the start of the file) | add `SAF002` per diagnostic | P1-2 |
| S2 | normal | `levels/stops-fixed` (`--allow unexpectedToken`, `--warn unexpectedToken`) | keep only `allow` from lowering a fixed code | P1-2 |
| S3 | not applied | `levels/stops-annotation` (green; the same at the parent) | read the levels of a file with a syntax error | P1-2 |
| S4 | bounds | `levels/stops-fixed` (the four limit runs; `SYN010` of `--max-input-bytes`) | drop the `MAC` category row | P1-2 |
| S5 | normal | `levels/stops-fixed` (`r08c`) | fix only the parser's codes (D6's alternative b) | P1-2 |
| S6 | normal | `levels/stops-fixed` (`r08h`) | leave `MAC005` out of the category | P1-2 |
| S7 | path | `tests/cli/sc-stops-fixed.sh`; `levels/stops-fixed` (`debug schedule`, `debug ir`, `check --record`) | drop the category's fixedness on the JSON path only (`!set->api`) | P1-2 |
| S8 | path | `packages/dep-syntax-fixed` | hide a dependency's fixed error | P1-2 |
| S9 | data | `scripts/test-check-tables.sh` `fixed-category-dead`, `fixed-code-under-category`; `G-CORE-TABLES` | accept any category name | P1-2 |
| S10 | documents | `scripts/test-refgen.sh`; `G-DOCS-REFERENCE` | print `- Fixed: yes` for code rows only | P1-2 |
| S11 | not applied | `test_levels_fixed_stops` (`NAM013` lowered) | fix every error | P1-2 |
| S12 | normal | `safety/unknown-type` | skip the report for `file == NONE` | P2-1 |
| S13 | normal | `safety/unknown-type` (the relaxed runs) | report `SAF008` with a code that is not `SAF` | P2-1 |
| S14 | path | `safety/unknown-type` (the implicit type) | report only for a written type | P2-1 |
| S15 | path | `dish/food-undefined` | skip a dish's `food:` | P2-1 |
| S16 | normal | `safety/unknown-parent` | mark only the declaration, not its users | P2-1 |
| S17 | normal | `safety/unknown-fields` (seven entries) | mark only `NAM001` | P2-1 |
| S18 | bounds | `safety/unknown-redeclared` | read only spans inside a kept declaration | P2-1 |
| S19 | normal | `safety/unknown-parent` (`trait Gluten`) | do not follow the trait's parents | P2-1 |
| S20 | normal | `safety/unknown-dirt` | do not follow `leaves:` | P2-1 |
| S21 | not applied | `safety/unknown-unused` | report at the declaration | P2-1 |
| S22 | not applied | `safety/unknown-unused` (a warning in props) | mark on any diagnostic | P2-1 |
| S23 | not applied | `safety/unknown-unused` (a step's `TYP015`) | mark the recipe's declaration | P2-1 |
| S24 | bounds | `safety/unknown-type` (two lines, two entries) | report once per type name | P2-1 |
| S25 | side effects | `safety/unknown-still-judged` | skip the other judgements of a broken food | P2-1 |
| S26 | path | `safety/unknown-type` (`--format json`, `--format sarif`); `G-API-EMIT-SAME` | report only when the schedule is asked | P2-1 |
| S27 | path | `tests/cli/sc-safety-unknown.sh` | let `build` pass on a `SAF` error | P2-1 |
| S28 | not applied | `G-SAMPLE-CHECK`, `G-STD-CHECK`, `G-SC-SAME` on `samples` and `renderers/test/inputs` | mark a declaration by an info | P2-1 |
| S29 | data | `G-STD-PHRASES`; `sc-diag-kinds.test.mjs` | remove the Japanese phrase; give one kind | P2-1 |
| S30 | data | `test_safety_marks_once` (called twice, the same table) | append on each call | P2-1 |
| S31 | data | `safety/unknown-first-cause`; `test_safety_marks_once` (one entry per declaration) | keep the last cause | P2-1 |
| S32 | normal | `safety/options-diners-typo` (`diner:`) | read only `diners` errors | P2-2 |
| S33 | not applied | `config/options-cooks-error` (green) | break the diners on any error of the block | P2-2 |
| S34 | bounds | `safety/options-diners-typo` (`Diner { allergy: … }`, one `SAF008`) | report per error | P2-2 |
| S35 | path | `safety/options-diners-typo` (`--options FILE`) | read only blocks of the project's modules | P2-2 |
| S36 | normal | `defs/trait-arg-not-enum` | skip a trait's arguments in `dish_fields` | P2-3 |
| S37 | normal | `safety/requirement-allergen` (`--allow axisValue`) | report with `report` instead of `report_kept` | P2-3 |
| S38 | normal | `safety/requirement-allergen` (`Naan`, `Egg`) | match `Allergen<k>` as any `Allergen` | P2-3 |
| S39 | not applied | `safety/requirement-allergen` (`food: Allergen`) | require an argument | P2-3 |
| S40 | path | `safety/requirement-allergen` (`-> Allergen<egg>`) | change only `dish_fields` | P2-3 |
| S41 | path | `safety/requirement-allergen` (a mixture) | read the declaration's parents instead of `food_allergens` | P2-3 |
| S42 | normal | `names/std-ingredient-reserved`; `dish/ingredient-name`; `langitems/other-name-override` | keep `NAM006` for ingredients | P2-4 |
| S43 | normal | `names/std-ingredient-reserved` (relaxed runs) | leave `NAM024` out of the fixed table | P2-4 |
| S44 | path | `packages/dep-shadow-std` | apply the rule to the project's modules only | P2-4 |
| S45 | not applied | `names/std-ingredient-reserved` (`extend ingredient Carrot`) | drop the `extends_group` test | P2-4 |
| S46 | not applied | `langitems/other-name-override` (`peel`, `Fatty` keep `NAM006`) | reserve every std name | P2-4 |
| S47 | normal | `names/reserved-fixed` | list `NAM024` under a context mark only | P2-4 |
| S48 | normal | `packages/dep-error-line` | count after hiding | P3-1 |
| S49 | normal | `packages/dep-error-line` (relaxed runs) | leave `PKG015` out of the fixed table | P3-1 |
| S50 | not applied | `packages/dep-warnings-only` (green) | count warnings | P3-1 |
| S51 | data | `packages/dep-saf-shown`, `dep-allergen-kind` (shown and counted) | hide the dependency's `SAF` errors | P3-1 |
| S52 | bounds | `packages/dep-error-line` (`--allow unended`); `packages/dep-own-allow` (green; the dependency's own `@allow`) | count after the user's levels | P3-1, P5-3 |
| S53 | path | `packages/dep-error-line` (a dependency of a dependency; two lines) | report only for a `requires` entry | P3-1 |
| S54 | path | `packages/dep-error-make` | report `SAF008` only at an ingredients line | P3-1 |
| S55 | normal | `packages/dep-error-safety` (the table of D23) | drop `PKG015` when a `SAF` error is shown | P3-1 |
| S56 | path | `tests/cli/sc-dep-error-bundle.sh` | let `ozen bundle` skip hidden errors | P3-1 |
| S57 | bounds | `wash/allergen-long-dirt` (251 and 252) | keep a buffer of 256 | P4-1 |
| S58 | not applied | `G-SC-SAME` at P4-1 with no new line | print the kind's index instead of its name | P4-1 |
| S59 | data | the greps of §5.2 (P4-1's commit message) | keep `ozni_sema_allergen_kind` in `plan.c` | P4-1 |
| S60 | normal | `wash/allergen-from-trait` (`Bread`) | read only the declaration's own `leaves:` | P4-2 |
| S61 | not applied | `G-SC-SAME` on `egg/crack-dirt` and `wash/compat-rules`; S105's command on `safety/allergen-bowl` (its `| *` lines of §9 accept any change) | add the marks before the food's own | P4-2 |
| S62 | data | `G-STD-ALLERGEN-DIRT`; `test-rules-core.sh` `allergen-dirt-*` | read `stdlib/` only, not `estimates/`; accept an empty std | P4-2 |
| S63 | data | `wash/allergen-once` (one `allergen(egg)` per resource) | add the trait's mark beside the written one | P4-2 |
| S64 | normal | `names/dirt-allergen-reserved` | not make `allergen` a lang item | P4-2 |
| S65 | path | `wash/allergen-mixture` | read the declaration's parents instead of `food_allergens` | P4-2 |
| S66 | path | `wash/allergen-from-trait` (`Gluten`) | read only the direct parents | P4-2 |
| S67 | not applied | `wash/allergen-from-trait` (a food with no allergen) | add the dirt to every food | P4-2 |
| S68 | data | the definitions' paths of §9 (P4-2) | keep the eight lines | P4-2 |
| S69 | normal | `wash/choose-bound` (`lunch1` as `lunch3`) | not take the make's range in `eval_choose` | P4-3 |
| S70 | not applied | `wash/choose-bound-ingredient` (green) | give an ingredient a range | P4-3 |
| S71 | bounds | `wash/choose-bound` (a diner who picks the other) | target every pick's steps | P4-3 |
| S72 | normal | `safety/make-list-allergen` | return `Nothing` for a list | P4-4 |
| S73 | normal | `safety/make-list-allergen` (`--allow type`) | drop the items' allergens | P4-4 |
| S74 | data | `safety/make-list-allergen` (`-> Food`) | print the empty type | P4-4 |
| S75 | path | `safety/plate-list-allergen` | judge only a food plated | P4-4 |
| S76 | not applied | `G-SC-SAME` on the goldens that make a food or a tuple | copy the items of a tuple | P4-4 |
| S77 | normal | `args/food-arithmetic` (`+`) | return unknown with no diagnostic | P4-5 |
| S77 | side effects | `args/food-arithmetic` (no `LIN006`) | not `refuse` the operands | P4-5 |
| S78 | normal | `args/food-arithmetic` (relaxed) | leave `TYP043` out of the fixed table | P4-5 |
| S79 | bounds | `args/food-arithmetic` (`-`, `*`, `/`, a list, a choice) | test `+` only | P4-5 |
| S80 | not applied | `args/quantity-arithmetic` (green) | refuse a food divided by a quantity | P4-5 |
| S81 | data | `args/range-reversed-size`, `diag/depth-exceeded` | report after a stop | P4-5 |
| S82 | normal | `G-CORE-SAFETY-SWEEP`; `G-SC-KINDS` | revert a fix that a kind finds (D6, D7 to D10, D12, D20) | P1-1, P5-1 |
| S83 | data | `test-safety-sweep.sh` `sweep-kinds`; `G-SC-LIST-KINDS` | drop a kind | P1-1 |
| S84 | path | `test-safety-sweep.sh` `sweep-silent` (found only by the relaxed run) | run as is only | P1-1 |
| S85 | normal | `test-safety-sweep.sh` `sweep-rinse` | count the wash tasks by number | P1-1 |
| S86 | data | `test-safety-sweep.sh` `sweep-excused`, `sweep-stale`, `sweep-reason-short`; `G-REPO-EXCEPTIONS` | ignore the stale lines | P1-1 |
| S87 | bounds | `test-safety-sweep.sh` `sweep-empty` | pass on zero cases | P1-1 |
| S88 | path | `test-safety-sweep.sh` `sweep-deps` | skip `deps/` | P1-1 |
| S89 | documents | `G-DOCS-EXAMPLES`; §5.2's greps | remove the example | P5-2 |
| S90 | documents | §5.2's greps of `reference/language.md` and `reference/std.md` | keep a `leaves: allergen` line in `reference/std.md` | P5-2 |
| S91 | documents | `G-DOCS-REFERENCE` | not regenerate | P2-1, P3-1, P4-5 |
| S92 | boundary | `G-SC-SAME` | change an output without a line | every gate |
| S93 | boundary | `G-SC-SURFACE` | touch a file of `cli/src` | every gate |
| S94 | release | `G-SC-RELEASE`; `G-REPO-RELEASE-PUBLISHED` | tag another commit | P5-5 |
| S95 | release | `G-SC-SURFACE`'s third number; `G-REPO-EST-VERSION` | raise the estimates' version | P5-5 |
| S96 | cost | `G-CORE-SPEED` (plan A) at each gate | slow the marks by a walk per diagnostic per food | every gate |
| S97 | path | `safety/unknown-type` (`buy`); the kind `food-typo:buy` | report only at an ingredients line | P2-1 |
| S98 | bounds | `args/food-arithmetic` (`==`, `<`, `and`); the kind `compare` | test the arithmetic operators only | P4-5 |
| S99 | normal | `dish/ingredient-name` | reserve the names of `ingredient` declarations only | P2-4 |
| S100 | bounds | `langitems/reserved-each-kind` unchanged (`G-SC-SAME`) | report the lang item and the std name each | P2-4 |
| S101 | time and order | `wash/allergen-order` | add the trait's marks before the written ones | P4-2 |
| S102 | path | `safety/unknown-type` (`--estimates off`; a section's unknown key); `G-API-ESTIMATES-LAYER` | mark a declaration by an `EST` error | P2-1 |
| S103 | data | `sc-diag-kinds.test.mjs` (`PKG015`, `TYP043`, the two texts of `SAF008`) | give `SAF008`'s first argument the kind `ingredient` | P2-1, P3-1, P4-5 |
| S104 | bounds | `test-safety-sweep.sh` `sweep-two-matches`, `sweep-rounds`, `sweep-list-kinds`; `G-SC-LIST-KINDS` | apply a kind to every match | P1-1 |
| S105 | not applied | S105's command (`renamed: 0 differ`) | change the bowl's recipe while renaming | P2-4 |
| S106 | not applied | `levels/stops-annotation` (green; `allow: [MAC]` with a limit) | read an options block after a limit | P1-2 |
| S107 | path | `safety/plate-list-allergen` (a tuple) | judge a list only | P4-4 |
| S108 | path | `wash/allergen-from-trait` (a part; a `contains` type) | read the declaration of the whole food only | P4-2 |
| S109 | bounds | `safety/unknown-cause-files/` | order the causes by position only | P2-1 |
| S110 | persistence | `bundle/dep-error-bundled` | skip the marks of a bundle's modules | P3-1 |
| S111 | data | `test-safety-sweep.sh` `sweep-cause-missing`; `G-CORE-SAFETY-SWEEP` | drop the check of the cause | P1-1 |
| S112 | not applied | `test-safety-sweep.sh` `sweep-measured-kind` | put `shadow:dirt` in the default set | P1-1 |
| S113 | normal | `safety/unknown-alias` (`TofuOrPork`, relaxed and not) | leave `alias` out of D8's declarations | P5-3 |
| S113 | path | `safety/unknown-alias` (`Outer`, an alias of an alias; `buy Bread` in a menu) | follow only traits and kinds from the written type | P5-3 |
| S113 | data | the kind `food-typo:alias` (`G-CORE-SAFETY-SWEEP`; `sweep-list-kinds`) | drop the kind | P5-3 |

The sweep's kinds were read against the findings' table of causes (§3): every cause the review found has a kind; the
causes of a key written twice (`diners:`, `allergies:`, `initial:`, the type arguments, `leaves:`) are B1's eleven
kinds, which B1 closes and this sweep keeps.

The independent audit of the draft (2026-12-17) gave 34 findings; 32 are taken and 2 answered:

- High: `buy` of a misspelt type (1): D9, S97, the kind `food-typo:buy`. The comparisons and `and`/`or` drop a food as
  `+` does (2): D20, S98, the kind `compare`. A golden keeps only stdout and the exit status, and `bundle` needs a
  package (3): S7, S27 and S56 are CLI cases of `G-CLI-TESTS`.
- Medium: `dish Onion` hides the std's food (4): D12, S99, §3. `Mixture`, `Oil`, `Assembly` are lang items and std
  foods (5): S100. The lang item `allergen` reserves every kind of declaration (6): D15, S64. The order of the marks
  (7): D15, S101. The dependency's own `SAF008` (8): D9, S54, and the dependencies are swept from P1-1 (S88). The
  `broken` dependency stops the checks (9): D23, S55. `--deny` and `--strict` on the count (10): D13, S52. The
  renderer's kinds (11): D7, S29, S103. A program's options type (12): S35. The estimates' layer (13): D8, S102,
  `G-API-ESTIMATES-LAYER`. S82's break limited to the fixes a kind finds (14). The sweep's bounds and its kinds
  checked by a command (15): S104, `G-SC-LIST-KINDS`, B1's kinds written in §4.13. A writer of the table by type and
  a unit test (16): S30, `test_safety_marks_once`. `scripts/selftests.txt` and the tool's `py:yaml` (17): §4.17, P1-1.
  The renamed `Egg` checked by a command (18): S105, out of §8. D12's alternative measured (19): S112, P5-1, §8.
- Low: the `debug` commands and `--record` (20): S7. The annotation and options cases of the unit test use `SYN018`
  and `MAC005` (21): §5.2, S106. S4 written against the unrelaxed run (22). A tuple, a part, a `contains` type (23):
  S107, S108. `KIND` of mixed operands (24): D20. The cause across files (25): D7, S109. A dependency reached by two
  paths (26): D13, S53. A bundle file (27): S110. The release's checks (28): `G-SC-RELEASE` reads
  `stdlib/package.ozen` and the `release.yml` run. S89's check (29): §5.2's greps per term in the section. Plan A's
  goals without a fallback (31): D3. The grep of the goldens that relax `SYN` or `MAC` (32): §4.16. The cause's
  presence in the output (33): S111, the sweep.
- Answered (30): a standing lint that no code reads an allergen text back is not added; P4-1 removes
  `ozni_sema_allergen_kind` and the buffers (S59), so a reader would have to be written again, and S57's golden fails
  on the buffer's loss of a mark, which is the fault the rule guards. Answered in part (34): the placeholders of the
  three phrases are checked by `G-STD-PHRASES` (`phrases-check.mjs`'s unknown arguments); whether a Japanese sentence
  holds an English identifier is left in §8 with its tone, since the identifiers `diners` and the codes are meant to
  appear.


The audit of P5-3 (2026-12-18) read §1, §3, §4, §8, the goldens, the CLI cases, the self-tests and the sweep's
kinds against the code of the range, with probes of its own, and gave eleven findings. A fault, fixed with its
test first: an alias whose member does not resolve dropped the member's judgements when relaxed (1): D8, S113,
`safety/unknown-alias`, the kind `food-typo:alias`. Ways to lose a judgement that D8 leaves out, measured by kinds
outside the default set and handed to §8 (2 to 4): an action's `leaves:` with an error (`action-typo:leaves`, 5
silent of 7); a name that does not resolve in a recipe or a menu (`name-typo:make`, 58 of 212; `name-typo:plate`,
31 of 266); a kitchen's tool misspelt (a probe). §4 against the code (5 to 8): S13's `SAF002` (only `--allow SAF`
adds one), S27's `out/` of `build` (a failed build's, as S7), §4.13's `field-typo:leaves` (an ingredient's
`leaves:` only), D8's `rule` (no reader of its mark). Checks that did not decide what they named (9, 10): S105's
command did not mask `infos=` (`renamed: 2 differ` at `HEAD`), and S61's `safety/allergen-bowl` rested on it, not
on `G-SC-SAME`; S52's clause on a dependency's own annotations had no golden: `packages/dep-own-allow`. §8 against
a command (11): its item of the exceptions is decided, since `scripts/safety-sweep-exceptions.txt` holds no line.
---

## 6. Phases and tasks

Each phase gate runs `G-SC-PUSH`, `G-SC-SAME`, `G-SC-SURFACE`, `G-SC-KINDS` (with the kinds of the phases so far),
`scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-SC-CI` before the next phase. Reports name each platform:
"Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's mutation check (§5.3, "Break it by") is part
of each task's done condition: the break makes the test fail and the undo makes it pass, recorded as a self-test case
or one line of the commit message. A task that changes outputs writes their `- Changed output:` lines in §9 before
its phase gate; its red expected outputs, its green goldens and its code are separate commits, in that order, and the
green commit's SHA is a line of `scripts/red-first-exceptions.txt` in plan A's form (D1). A task that adds a code
appends it to `core/src/diag_codes.def`, adds its name to `core/tests/diag-names.txt`, its phrases, its argument
kinds in `renderers/lib/names.mjs` with a case of `renderers/test/sc-diag-kinds.test.mjs`, and regenerates
`reference/diagnostics.md` and `reference/ai-guide.md`.

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Every decision of §2 was decided on 2026-12-17; P0-1 checks them again against the facts at the range start (§3.1). Commit this file and the overview item (``- `plans/ozen-safety-closed.md`: safety closed, a judgement that cannot be made is a fixed error, and the release 0.9.0 (plan B2); goals `G-SC-*`. In progress.``, generated files by `scripts/rulesync.sh generate`); record the range start and the not-run goals in §9; the confirmations of §3.1 for P0-1 (D3's blocks added if plan A made no standing goals of the time and the personal paths) | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-safety-closed.md` is 24, `grep -c '^### D[0-9]*\. .*\[open\]' plans/ozen-safety-closed.md` is 0, `grep -c '^- \*\*Decision:\*\*' plans/ozen-safety-closed.md` is 24; the range start equals `git rev-parse HEAD~1` at that commit; the two commands of the end of §6 give nothing and 0; `G-SC-LINT` |
| P0-2 | Phase gate (push of the start) | `G-SC-CI` |

### Phase 1 — the stops and the sweep

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D21, D22: the cases of `scripts/test-safety-sweep.sh` first; then `scripts/safety-sweep.py` (the kinds of §4.13, the relaxations, the comparison of wash tasks, the check of `SAF008`'s cause, `--kinds`, `--list-kinds`, the exceptions), its line of `scripts/selftests.txt`, `scripts/safety-sweep-exceptions.txt` (empty but its header), its key in plan A's table of `scripts/check-gates.py`, the row `G-CORE-SAFETY-SWEEP` with the gate `plan:plans/ozen-safety-closed.md`, a paragraph of `docs/gates.md`; the sweep run at the range start's build and its counts and time recorded in §3 (§3.1) (S82–S88, S104, S111, S112) | the script fails at the parent (each case) and passes; `G-SC-LIST-KINDS`; `G-REPO-SELFTESTS`; `G-REPO-SELFTEST-COVERAGE`; `G-REPO-EXCEPTIONS`; on `HEAD`'s build, the tool's last line matches `^safety_sweep: [1-9][0-9]* cases, [1-9][0-9]* mutants, [0-9]+ silent, 0 excused, [0-9]+ closed$` |
| P1-2 | D6: the unit test, the red goldens `levels/stops-fixed` and `packages/dep-syntax-fixed`, the red CLI case `tests/cli/sc-stops-fixed.sh`, the green golden `levels/stops-annotation` (its own commit), and the cases of `scripts/test-check-tables.sh` and `scripts/test-refgen.sh` first; then the category rows of `core/src/diag_fixed.def` and their reading in `core/src/levels.c`, `scripts/check-tables.py`, `tools/refgen/refgen.py`, `reference/diagnostics.md` and `reference/ai-guide.md` regenerated; the lines of §9 (S1–S11, S106) | its tests fail at the parent and pass (but the green golden); `G-CLI-TESTS`; `G-CORE-UNIT`; `G-CORE-UNIT-LIST`; `G-CORE-GOLDEN`; `G-CORE-TABLES`; `G-REPO-SELFTESTS`; `G-DOCS-REFERENCE`; `G-SC-SAME` with the lines of §9 |
| P1-3 | Phase gate, with `G-SC-KINDS` at `syntax-elsewhere`, `limit` and B1's eleven kinds | `G-SC-PUSH`, `G-SC-SAME`, `G-SC-SURFACE`, `G-SC-KINDS`, `G-SC-CI` |

### Phase 2 — unknown material

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D7, D8, D9: the red goldens, the CLI case, the unit test and expected outputs of §5.2 for P2-1 in one commit, the green golden in another; then `SAF008` (code, phrases, kinds, references), `core/src/safety.c` and `core/src/safety.h` (`ozni_safety_marks`, the table's incomplete type and its lookups) with their rows in `scripts/layers.txt`, `core/CMakeLists.txt` and `core/README.md`, the table in `ozni_project` (`core/src/resolve.h`), its call in `core/src/run.c`, the reports in `core/src/sema.c`; the lines of §9; the confirmation of §3.1 for P2-1 (S12–S31, S91, S97, S102, S103, S109) | its goldens fail at the parent and pass (but the green one); `G-CLI-TESTS`; `G-CORE-UNIT`; `G-CORE-UNIT-LIST`; `G-API-ESTIMATES-LAYER`; `G-CORE-GOLDEN`; `G-CORE-LAYERS`; `G-CORE-DIAG-REGISTRY`; `G-CORE-DIAG-APPEND`; `G-API-EMIT-SAME`; `G-API-SCHEMA`; `G-STD-PHRASES`; `G-REND-TESTS`; `G-SAMPLE-CHECK`; `G-STD-CHECK`; `G-DOCS-REFERENCE`; `G-CORE-PROPS`; `G-SC-SAME` with the lines of §9 |
| P2-2 | D10: the red golden `safety/options-diners-typo` and the changed expected outputs first, the green `config/options-cooks-error` in its own commit; then the options' diners in `ozni_safety_marks` and the report at the block (`core/src/safety.c`, `core/src/sema.c`); the lines of §9 (S32–S35) | its goldens fail at the parent and pass (but the green one); `G-CORE-GOLDEN`; `G-SC-SAME` with the lines of §9 |
| P2-3 | D11: the red golden `safety/requirement-allergen` and `defs/trait-arg-not-enum`'s expected output first; then `core/src/defcheck.c` (`dish_fields`, `results`, `written_states`), `core/src/sema.c` (`ozni_sema_check_result`), `core/src/state.c` (`satisfies_alt`); the lines of §9 (S36–S41) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-CORE-PROPS`; `G-SC-SAME` with the lines of §9 |
| P2-4 | D12: the red goldens of §5.2 for P2-4, the changed expected outputs and the renamed inputs first; then `check_overrides` (`core/src/resolve.c`), the row `NAM024` of `core/src/diag_fixed.def`, `reference/diagnostics.md` regenerated; the lines of §9 (S42–S47, S99, S100, S105) | its goldens fail at the parent and pass; S105's command prints `renamed: 0 differ`; `G-CORE-GOLDEN`; `G-CORE-TABLES`; `G-DOCS-REFERENCE`; `G-SC-SAME` with the lines of §9 |
| P2-5 | Phase gate, with `G-SC-KINDS` at Phase 2's kinds | `G-SC-PUSH`, `G-SC-SAME`, `G-SC-SURFACE`, `G-SC-KINDS`, `G-SC-CI` |

### Phase 3 — dependencies

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D9 (a dependency's recipe), D13, D23: the red package goldens of §5.2 for P3-1 and the changed expected outputs first, the green `packages/dep-warnings-only` in its own commit; then `PKG015` (code, phrases, kinds, references, the row of the fixed table), its count and line in `core/src/levels.c`, the marks of a dependency's and a bundle's modules (`core/src/safety.c`); the lines of §9; the confirmation of §3.1 for P3-1 (S48–S56, S110) | its goldens fail at the parent and pass (but the green one); `G-CLI-TESTS`; `G-CORE-GOLDEN`; `G-BUNDLE-STABLE`; `G-CORE-DIAG-REGISTRY`; `G-CORE-DIAG-APPEND`; `G-STD-PHRASES`; `G-REND-TESTS`; `G-DOCS-REFERENCE`; `G-SC-SAME` with the lines of §9 |
| P3-2 | Phase gate, with `G-SC-KINDS` at Phase 2's kinds | `G-SC-PUSH`, `G-SC-SAME`, `G-SC-SURFACE`, `G-SC-KINDS`, `G-SC-CI` |

### Phase 4 — allergens and washing

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | D14: the red golden `wash/allergen-long-dirt` first; then the kinds held as indices (`core/src/sema.c`, `core/src/sema_int.h`, `core/src/plan.c`, `core/src/plan.h`, `core/src/plan_out.c`); the confirmation of §3.1 for P4-1 (S57–S59) | its golden fails at the parent and passes; `G-CORE-GOLDEN`; §5.2's greps; `G-SC-SAME` with no new line but the golden's |
| P4-2 | D15, D16: the red goldens of §5.2 for P4-2, the changed expected outputs and the cases of `scripts/test-rules-core.sh` first; then the lang item `allergen`, `leaves_marks` (`core/src/sema.c`), the seven lines of `stdlib/prelude.ozen` (eight at writing; `ChocolateSauce` left with plan G), `rules_core.py allergen-dirt` and the row `G-STD-ALLERGEN-DIRT` (`lint`), `reference/std.md`; the lines of §9; the confirmation of §3.1 for P4-2 (S60–S68, S101, S108) | its goldens and cases fail at the parent and pass; `G-STD-ALLERGEN-DIRT`; `G-CORE-LANG-ITEMS`; `G-STD-CHECK`; `G-STD-STATIC`; `G-STD-LISTS`; `G-CORE-GOLDEN`; `G-SAMPLE-CHECK`; `G-REND-OUTPUTS`; `G-SC-SAME` with the lines of §9 |
| P4-3 | D17: the red golden `wash/choose-bound` first, the green `wash/choose-bound-ingredient` in its own commit; then the make's range on `food`, `eval_make`, `eval_choose` and `ozni_sema_food_copy` (`core/src/sema.c`, `core/src/sema_int.h`); the lines of §9 (S69–S71) | its goldens fail at the parent and pass (but the green one); `G-CORE-GOLDEN`; `G-CORE-PROPS`; `G-SC-SAME` with the lines of §9 |
| P4-4 | D18, D19: the red goldens `safety/make-list-allergen` and `safety/plate-list-allergen` first; then `eval_make`, `ozni_sema_check_recipe_output` and `plate_allergens` (`core/src/sema.c`); the lines of §9 (S72–S76, S107) | its goldens fail at the parent and pass; `G-CORE-GOLDEN`; `G-SC-SAME` with the lines of §9 |
| P4-5 | D20: the red golden `args/food-arithmetic` and the changed expected outputs first, the green `args/quantity-arithmetic` in its own commit; then `TYP043` (code, phrases, kinds, references, the row of the fixed table) and `eval_binary` (`core/src/sema.c`); the lines of §9 (S77–S81, S91, S98) | its goldens fail at the parent and pass (but the green one); `G-CORE-GOLDEN`; `G-CORE-DIAG-REGISTRY`; `G-CORE-DIAG-APPEND`; `G-STD-PHRASES`; `G-REND-TESTS`; `G-DOCS-REFERENCE`; `G-SC-SAME` with the lines of §9 |
| P4-6 | Phase gate, with `G-SC-KINDS` at every kind | `G-SC-PUSH`, `G-SC-SAME`, `G-SC-SURFACE`, `G-SC-KINDS`, `G-SC-CI` |

### Phase 5 — the standing sweep, the audit, the release and the end

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | D21: run the sweep with every kind; for each silent mutant left, a golden that reproduces it is committed red, then the change that makes it pass, or, when the loss is outside U6 (§1 "Out of scope"), a line of `scripts/safety-sweep-exceptions.txt` with its reason; then the row `G-CORE-SAFETY-SWEEP` moves to `checks`; the sweep run once with `--kinds shadow:dirt,shadow:trait` and its count of silent losses written in §8's item of D12 (S82, S112) | `G-CORE-SAFETY-SWEEP` passes in `scripts/goals.sh --job checks`; each golden added fails at its parent; `G-REPO-EXCEPTIONS` |
| P5-2 | The documents: `reference/language.md` (the fixed diagnostics' section, with an example run by `G-DOCS-EXAMPLES`: S89; the dirt from the trait and `+`: S90), `reference/std.md` (S90) | `G-DOCS-EXAMPLES`; `G-DOCS-REFERENCE`; `G-DOCS-LINKS`; §5.2's greps |
| P5-3 | Audit: a subagent reads §1, §3, §4, §8, the goldens, cases and CLI cases written and the sweep's kinds, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each finding gets a row of §5.3 or a sentence at its end, and a fault it finds is fixed with its test first | the two commands of the end of §6 give nothing and 0; `G-SC-LIST-KINDS`; each finding is named at the end of §5.3; the goals of each fix |
| P5-4 | Last gate: `G-SC-PUSH`, `G-SC-SAME`, `G-SC-SURFACE`, `G-SC-KINDS` (every kind); push | the four goals; `G-SC-CI` |
| P5-5 | The release: `scripts/bump-version.sh 0.9.0`, the commit `Release 0.9.0`, push, `G-SC-CI` on it; the tag `v0.9.0` at it, pushed; the `release.yml` run read (S94–S96) | `G-SC-PUSH` before the tag; `G-REPO-EST-VERSION`; `G-SC-CI`; `G-SC-RELEASE`; the `release.yml` run of the tag succeeded (`gh run list --workflow release.yml --branch v0.9.0`) |
| P5-6 | The commit that records the end in §9, removes the lines of `scripts/red-first-exceptions.txt` the tag made dead, moves this file to a line of `plans/README.md` and removes the overview item; push (D24) | after it, `test ! -e plans/ozen-safety-closed.md`, `grep -c 'ozen-safety-closed' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-safety-closed.md' plans/README.md` is 1, `grep -c 'G-SC-\|plan:plans/ozen-safety-closed' ci/goals.tsv` is 0, `grep -cP '^G-CORE-SAFETY-SWEEP\tchecks\t' ci/goals.tsv` and `grep -cP '^G-STD-ALLERGEN-DIRT\tlint\t' ci/goals.tsv` each at least 1, `scripts/check-red-first.sh --lint` passes, `G-REPO-PUBLIC`, and `G-SC-CI` |

The coverage of this file is checked by two commands (P0-1, P5-3), which give nothing and 0:

```bash
# every S of §4 has a row in §5.3 (no output)
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-safety-closed.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-safety-closed.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
# every item of §8 has its reason (0)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-safety-closed.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `scripts/safety-sweep.py`, `scripts/test-safety-sweep.sh`, `scripts/selftests.txt`, `scripts/safety-sweep-exceptions.txt`, `scripts/check-gates.py` (the list's key), `ci/goals.tsv` (`G-CORE-SAFETY-SWEEP`), `docs/gates.md`, this file (§3) |
| P1-2 | P0-2 | `core/src/diag_fixed.def`, `core/src/levels.c`, `core/tests/unit/test_levels.c`, `core/tests/unit/tests.def`, `tests/golden/levels/stops-*`, `tests/golden/packages/dep-syntax-fixed/`, `tests/cli/sc-stops-fixed.sh`, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `tools/refgen/refgen.py`, `scripts/test-refgen.sh`, `reference/diagnostics.md`, `reference/ai-guide.md`, `scripts/red-first-exceptions.txt`, this file (§9) |
| P1-3 | P1-1, P1-2 | this file (§9) |
| P2-1 | P1-3 | `core/src/diag_codes.def`, `core/src/safety.c`, `core/src/safety.h`, `core/tests/unit/test_safety.c`, `core/tests/unit/tests.def`, `tests/cli/sc-safety-unknown.sh`, `core/src/resolve.h`, `core/src/run.c`, `core/src/sema.c`, `core/src/sema_int.h`, `core/CMakeLists.txt`, `core/README.md`, `scripts/layers.txt`, `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `renderers/test/sc-diag-kinds.test.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/safety/unknown-*`, `tests/golden/safety/unknown-cause-files/`, the expected outputs §3.1 lists, `scripts/red-first-exceptions.txt`, this file (§3, §4.16, §9) |
| P2-2 | P2-1 | `core/src/safety.c`, `core/src/sema.c`, `tests/golden/safety/options-diners-typo*`, `tests/golden/config/options-cooks-error.*`, the expected outputs of plan 7's diner goldens, `scripts/red-first-exceptions.txt`, this file (§9) |
| P2-3 | P2-2 (both change `core/src/sema.c`) | `core/src/defcheck.c`, `core/src/sema.c`, `core/src/state.c`, `tests/golden/safety/requirement-allergen.*`, `tests/golden/defs/trait-arg-not-enum.out`, this file (§9) |
| P2-4 | P2-1 (the fixed table's reader) | `core/src/resolve.c`, `core/src/diag_fixed.def`, `tests/golden/names/std-ingredient-reserved.*`, `tests/golden/names/reserved-fixed.*`, `tests/golden/packages/dep-shadow-std/`, `tests/golden/dish/ingredient-name.out`, `tests/golden/langitems/other-name-override.out`, `tests/golden/langitems/reserved-each-kind.out` (unchanged; read), `tests/golden/safety/allergen-bowl.*`, `tests/golden/safety/allergen-in-portion.*`, `reference/diagnostics.md`, `reference/ai-guide.md`, this file (§9) |
| P2-5 | P2-3, P2-4 | this file (§9) |
| P3-1 | P2-5 | `core/src/diag_codes.def`, `core/src/diag_fixed.def`, `core/src/levels.c`, `core/src/sema.c`, `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `renderers/test/sc-diag-kinds.test.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `core/src/safety.c`, `tests/golden/packages/dep-*`, `tests/golden/bundle/dep-error-bundled/`, `tests/cli/sc-dep-error-bundle.sh`, `scripts/red-first-exceptions.txt`, this file (§9) |
| P3-2 | P3-1 | this file (§9) |
| P4-1 | P3-2 | `core/src/sema.c`, `core/src/sema_int.h`, `core/src/plan.c`, `core/src/plan.h`, `core/src/plan_out.c`, `tests/golden/wash/allergen-long-dirt.*` |
| P4-2 | P4-1 | `core/src/lang_items.def`, `core/src/sema.c`, `stdlib/prelude.ozen`, `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `ci/goals.tsv` (`G-STD-ALLERGEN-DIRT`), `reference/std.md`, `tests/golden/wash/allergen-*`, `tests/golden/names/dirt-allergen-reserved.*`, the expected outputs §3.1 lists for P4-2, this file (§9) |
| P4-3 | P4-2 (both change `core/src/sema.c`) | `core/src/sema.c`, `core/src/sema_int.h`, `tests/golden/wash/choose-bound*`, `scripts/red-first-exceptions.txt`, this file (§9) |
| P4-4 | P4-3 (`eval_make`) | `core/src/sema.c`, `tests/golden/safety/make-list-allergen.*`, `tests/golden/safety/plate-list-allergen.*`, this file (§9) |
| P4-5 | P4-4 (`core/src/sema.c`) | `core/src/diag_codes.def`, `core/src/diag_fixed.def`, `core/src/sema.c`, `core/tests/diag-names.txt`, `phrases/en.ftl`, `phrases/ja.ftl`, `renderers/lib/names.mjs`, `renderers/test/sc-diag-kinds.test.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/args/food-arithmetic.*`, `tests/golden/args/quantity-arithmetic.*`, `tests/golden/args/range-reversed-size.out`, `tests/golden/diag/depth-exceeded.out`, `scripts/red-first-exceptions.txt`, this file (§9) |
| P4-6 | P4-5 | this file (§9) |
| P5-1 | P4-6 | `scripts/safety-sweep-exceptions.txt`, `ci/goals.tsv`; for a fault it finds, the files of the part it concerns and a golden |
| P5-2 | P4-6 | `reference/language.md`, `reference/std.md` |
| P5-3 | P5-1, P5-2 | this file; for its findings, the files of the part they concern |
| P5-4 | P5-3 | this file (§9) |
| P5-5 | P5-4 | `VERSION`, `stdlib/package.ozen`, `cli/README.md` (by `scripts/bump-version.sh`); the tag |
| P5-6 | P5-5 | this file, `scripts/red-first-exceptions.txt`, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

This file is the one file that tasks run beside each other share: each adds lines to its own section (P1-1 the
sweep's counts in §3, P1-2 and P2-2 to P2-4 their lines in §9), and the task that lands second rebases on the first.
P1-1 and P1-2 touch no other file in common and run beside each other, each in its own worktree. P2-4 runs beside P2-2 and
P2-3 (it touches `core/src/resolve.c` and the fixed table, not `core/src/sema.c` or `core/src/safety.c`), after
P2-1, which adds the first new code; P2-2 and P2-3 share `core/src/sema.c` and run in order. Every task of Phase 4
changes `core/src/sema.c` and runs after the one before it. P5-1 and P5-2 touch no file in common. Plan C, which
runs after this plan, changes the entry of `core/src/resolve.c`; P2-4 changes only `check_overrides`.

---

## 8. Handed to the user

- The tone of the words of `SAF008`, `PKG015` and `TYP043` in English and Japanese (D7, D13, D20), and whether a Japanese sentence that shows `diners` or a code reads well; their placeholders are `G-STD-PHRASES`'s — Reason a command cannot decide: whether a sentence reads well to a writer is a person's reading.
- Whether `SAF008` beside its cause (a `NAM001` and a `SAF008` for one misspelt type) reads as one fault to fix, or as two (R8.7's weakness); that the cause is in the same output is the sweep's (S111) — Reason a command cannot decide: whether a second error helps or distracts is a person's reading of the output.
- Whether D12's line holds: a declaration with a std ingredient's name is an error, while a project's `dirt rawMeat` or `trait Meat` that drops a safety trait stays an info `NAM006`; P5-1 found none: `--kinds shadow:dirt,shadow:trait` gives `safety_sweep: 530 cases, 57 mutants, 0 silent, 0 excused, 0 closed` (S112) — Reason a command cannot decide: the count is a command's, but where the language draws the line is a choice of scope that Q4 drew at ingredients.

- Whether an action belongs to D8's declarations: an action whose `leaves:` holds an error (`leavs:`, a misspelt resource or parameter), relaxed, drops the dirt it carries and the wash after it with `result ok` (`--kinds action-typo:leaves`: 7 mutants, 5 silent); the recommended answer is to make `action` a declaration of D8 and report `SAF008 [ACTION, CAUSE]` at each call of a broken action, which changes 37 goldens (P5-3's prototype) — Reason a command cannot decide: whether an action's own definition is safety material, and whether 37 more errors are worth it, is a choice of U6's scope, not a fact a run finds.
- Whether a name that does not resolve in a recipe or a menu (the recipe of a `make`, the name a plate or a step holds) closes as N8-3 did: relaxed by `--allow undefined` (and `--allow unended`), it drops the food it stood for and the food's judgements with `result ok` (`--kinds name-typo:make`: 212 mutants, 58 silent; `--kinds name-typo:plate`: 266 mutants, 31 silent); the choices are a fixed `undefined` inside a body, a `SAF008 [NAME, "NAM001"]` where the value is plated or made, or the class left as a relaxation the writer chose — Reason a command cannot decide: D8 left a recipe's own errors out, and where U6 ends inside a body is the owner's reading of the criterion.
- Whether a kitchen is safety material: a tool misspelt (`board: CutingBoard`), relaxed with `--allow undefined --allow requiresUnmet`, schedules the steps with no board and drops the wash between them (a probe of P5-3), as `--allow requiresUnmet` alone does — Reason a command cannot decide: whether relaxing an unmet kitchen is the writer's choice, as `--allow pickUnmatched` was judged (N8-14), is a reading of U6.

---

## 9. Record

Only five kinds of line: the range start, the goals not run on this machine, the phase gates, the changed outputs
(`- Changed output: CONTEXT | PATH | REASON`, the order `scripts/compare-outputs.py` reads, written by the task that
changes them) and the end. Facts found while working change §3, §4 and §5 directly.

- Range start: 55c5a21274c2dbc306d3d5bb350cde0c3a4291a5
- Not run on this machine (`G-SC-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0-2: push `98183067` (the start); ci.yml run 50132917697 and agents.yml run 50132917862 succeeded.
- Phase gate P1-3: the first `push-local` failed `G-CORE-CURRENT-SYNTAX` (an input of `levels/stops-fixed` gave `SYN018`, which only `tests/golden/removed` and `silent` may); `283d546b` moved it to `removed/stops-fixed`; then `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SC-SAME` `compare: 2697 contexts, 84965 runs, 0 differ, 501 allowed, 0 stale, 0.6% allowed`; `G-SC-SURFACE` `surface: 0 0 0`; `G-SC-KINDS` (Phase 1's kinds) `safety_sweep: 331 cases, 1150 mutants, 0 silent, 0 excused, 815 closed`; `G-SC-LIST-KINDS` `kinds: 0 differ`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `62dbbaae`; ci.yml run 50147637881 and agents.yml run 50147637871 succeeded.
- Phase gate P2-5: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SC-SAME` `compare: 2754 contexts, 86846 runs, 0 differ, 17975 allowed, 0 stale, 20.7% allowed`; `G-SC-SURFACE` `surface: 0 0 0`; `G-SC-KINDS` (Phase 2's kinds) `safety_sweep: 494 cases, 5356 mutants, 0 silent, 0 excused, 2294 closed` (37 `cause missing`, every one in a dependency's files, which P3-1 closes); `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `0e2d6053`; ci.yml run 50177849319 and agents.yml run 50177849346 succeeded.
- Phase gate P3-2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SC-SAME` `compare: 2838 contexts, 89022 runs, 0 differ, 19830 allowed, 0 stale, 22.3% allowed`; `G-SC-SURFACE` `surface: 0 0 0`; `G-SC-KINDS` (Phase 2's kinds) `safety_sweep: 517 cases, 5883 mutants, 0 silent, 0 excused, 2438 closed`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `b176a5f2`; ci.yml run 50198288478 and agents.yml run 50198288368 succeeded.
- Phase gate P4-6: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-SC-SAME` `compare: 2879 contexts, 90377 runs, 0 differ, 21043 allowed, 0 stale, 23.3% allowed`; `G-SC-SURFACE` `surface: 0 0 0`; `G-SC-LIST-KINDS` `kinds: 0 differ`; `G-SC-KINDS` (every kind) `safety_sweep: 530 cases, 6033 mutants, 0 silent, 0 excused, 2584 closed`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `be666fba`; ci.yml run 50216946003 and agents.yml run 50216946023 succeeded. P5-1's push `2f239627`: ci.yml run 50220579972 ran `G-CORE-SAFETY-SWEEP` in `checks` in 57 s.
- Phase gate P5-4 (after P5-1, P5-2 and the audit P5-3): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-SC-SAME` `compare: 2891 contexts, 90683 runs, 0 differ, 21314 allowed, 0 stale, 23.5% allowed`; `G-SC-SURFACE` `surface: 0 0 0`; `G-SC-LIST-KINDS` `kinds: 0 differ`; `G-SC-KINDS` (every kind) `safety_sweep: 537 cases, 6122 mutants, 0 silent, 0 excused, 2609 closed`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `aeb8d15a`; ci.yml run 50226338902 and agents.yml run 50226338858 succeeded.
- Release (P5-5): `Release 0.9.0` `3c0d5a06` (ci.yml run 50231221679 succeeded); its first tag's CI (run 50234850768) failed `G-REPO-RED-FIRST` and the Android golden run, and no release was made (§3, "Found by P5-5"); the mends `48cab308` and `8daa4b15` (ci.yml run 50241035557 succeeded on its re-run, `2654b79a`), and the tag `v0.9.0` made again at `2654b79a` with `--force-with-lease`; the tag's ci.yml run 50244056660 and release.yml run 50244056663 succeeded; the release was published on 2026-12-18 at 07:49 UTC with 4 assets; `G-SC-RELEASE` `release: ok`; `G-REPO-EST-VERSION` passed at the release commit (estimates `0.5.0` > `v0.8.0`'s `0.4.0`).
- End (2026-12-18): a food whose safety material does not resolve or carries an error is `SAF008 safetyUnknown`, a fixed error, at each use (an alias included); the `SYN` and `MAC` stops, `NAM024` for a name of the std's ingredients, `PKG015` for a dependency with errors and `TYP043` for arithmetic on a food are fixed; the options' diners and a requirement's `Allergen<k>` are judged; the allergen kinds are a set and the dirt `allergen` comes from the trait; a bound alternative of `choose`, a made or plated list keep their allergens; the safety sweep is the standing `G-CORE-SAFETY-SWEEP` at 0 silent losses of 6,122 mutants; v0.9.0 with the estimates 0.5.0. The lines of `scripts/red-first-exceptions.txt` the tag made dead leave in this commit.
- Changed output: tests/golden/levels/stops-fixed --allow SYN syntax.ozen | * | SYN is fixed (D6, S1, S7): --allow of the category keeps the syntax error, the result is error, and SAF002 is at the start of the file
- Changed output: tests/golden/levels/stops-fixed --allow unexpectedToken syntax.ozen | * | SYN is fixed (D6, S2): --allow by name keeps the syntax error and gives SAF002 at the start of the file
- Changed output: tests/golden/levels/stops-fixed --warn unexpectedToken syntax.ozen | * | SYN is fixed (D6, S2): --warn keeps the syntax error an error and gives SAF002 at the start of the file
- Changed output: tests/golden/levels/stops-fixed --allow SYN twice.ozen | * | SYN is fixed (D6, S1): two syntax errors relaxed by one flag are both kept, with one SAF002
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 --allow nodeLimit limits.ozen | * | MAC is fixed (D6, S4): the node limit relaxed by name stays an error, with SAF002
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 --allow MAC limits.ozen | * | MAC is fixed (D6, S4): the depth limit relaxed by the category stays an error, with SAF002
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 --allow MAC limits.ozen | * | MAC is fixed (D6, S4): the fuel limit relaxed by the category stays an error, with SAF002
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 --allow SYN limits.ozen | * | SYN is fixed (D6, S4): inputTooLarge relaxed by the category stays an error, with SAF002
- Changed output: tests/golden/removed/stops-fixed.ozen --allow removedSyntax | * | SYN is fixed (D6, S5): SYN018 removedSyntax relaxed by name stays an error, with SAF002, and gives SAF008 ["Scallop", "SYN018"] (D9, S17)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | * | MAC is fixed (D6, S6): MAC005 internalLimit relaxed by name stays an error, with SAF002
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | * | MAC is fixed (D6, S6): MAC005 internalLimit relaxed by the category stays an error, with SAF002
- Changed output: tests/golden/packages/dep-syntax-fixed --allow SYN | * | SYN is fixed (D6, S8): a dependency's syntax error relaxed by the category stays shown as an error, with SAF002
- Changed output: tests/golden/packages/dep-syntax-fixed --allow unexpectedToken | * | SYN is fixed (D6, S8): a dependency's syntax error relaxed by name stays shown as an error, with SAF002
- Changed output: tests/golden/actiondef/signature-until.ozen | * | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/api/local-not-listed.ozen | * | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/bundle/allergen-kind.ozen | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/bundle/local-import-rejected.ozen | * | gains SAF008 safetyUnknown ["HouseSalt", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/composite/convert-traits.ozen | * | gains SAF008 safetyUnknown ["Mayo", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | * | gains SAF008 safetyUnknown ["Foo", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/composite/undefined-leaf.ozen | * | gains SAF008 safetyUnknown ["Bar", "NAM001"], ["Foo", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/defs/annotation-forms.ozen | * | gains SAF008 safetyUnknown ["Taro", "TYP017"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/defs/kind-follow-vessel.ozen --kitchen home | * | gains SAF008 safetyUnknown ["Pot", "TYP029"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/defs/kind-food-type.ozen | * | gains SAF008 safetyUnknown ["Fatty", "TYP029"], ["Heat", "TYP029"], ["Pot", "TYP029"], ["Vegetable", "TYP029"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/defs/kind-untyped-line.ozen | * | gains SAF008 safetyUnknown ["Pot", "TYP029"], ["Vegetable", "TYP029"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/defs/value-slots.ozen | * | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/definitions.ozen | * | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/food-undefined.ozen | * | gains SAF008 safetyUnknown ["FlatPlate", "TYP029"], ["Nosuch", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/dish/ingredient-name.ozen | * | dish Onion gives NAM024 ["Onion"], an error, in place of NAM006 (D12, S99), and SAF008 safetyUnknown ["Onion", "TYP029"] at the use of the food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/dish/name-out-of-place.ozen | * | gains SAF008 safetyUnknown ["Soup", "TYP029"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/duplicates/bundle-refused | * | gains SAF008 safetyUnknown ["Clam", "NAM014"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/duplicates/read-first-doneness.ozen | * | gains SAF008 safetyUnknown ["Hamhock", "NAM014"], ["Hamshank", "NAM014"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/duplicates/records.ozen | * | gains SAF008 safetyUnknown ["Cod", "NAM014"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/duplicates/set-lists.ozen | * | gains SAF008 safetyUnknown ["Shallot", "NAM014"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/estimates/definitions-section.ozen | * | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/estimates/names-hidden | * | gains SAF008 safetyUnknown ["Taro", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/limits/internal-allergens-exact.ozen | * | gains SAF008 safetyUnknown ["Odd", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/limits/internal-allergens-over.ozen | * | gains SAF008 safetyUnknown ["Odd", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/limits/internal-allergens-twice.ozen | * | gains SAF008 safetyUnknown ["Odd", "TYP013"], ["Odder", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/limits/internal-combineItems-exact.ozen | * | gains SAF008 safetyUnknown ["W1", "NAM001"], ["W2", "NAM001"], ["W3", "NAM001"], ["W4", "NAM001"], ["W5", "NAM001"], ["W6", "NAM001"], ["W7", "NAM001"], ["W8", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/limits/internal-combineItems-over.ozen | * | gains SAF008 safetyUnknown ["W1", "NAM001"], ["W2", "NAM001"], ["W3", "NAM001"], ["W4", "NAM001"], ["W5", "NAM001"], ["W6", "NAM001"], ["W7", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/limits/internal-typeDepth-exact.ozen | * | gains SAF008 safetyUnknown ["Leaf", "TYP015"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/limits/internal-typeDepth-over.ozen | * | gains SAF008 safetyUnknown ["Leaf", "TYP015"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/modules/allergen-kind-dep | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/names/ingredient-type-omitted.ozen | * | gains SAF008 safetyUnknown ["MyRoot", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/names/std-removed-unused.ozen | * | gains SAF008 safetyUnknown ["ChocolateSauce", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/packages/dep-allergen-kind | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9); gains PKG015 dependencyErrors ["bakery", "1"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-allergen-kind --options wheatFree | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9); gains PKG015 dependencyErrors ["bakery", "1"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-allergen-kind --options wheatFree --allow axisValue | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9); gains PKG015 dependencyErrors ["bakery", "1"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/people/unpicked-checked-options.ozen --options two | * | gains SAF008 safetyUnknown ["Flour", "NAM001"], ["Nann", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/people/unpicked-checked.ozen | * | gains SAF008 safetyUnknown ["Flour", "NAM001"], ["Nann", "NAM001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/removed/allergen-paren.ozen | * | gains SAF008 safetyUnknown ["Fu", "SYN018"], ["UdonC", "SYN018"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options lax | * | gains SAF008 safetyUnknown ["Bar", "TYP013"], ["Roll", "NAM012"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options wheatFree --allow TYP --allow NAM | * | gains SAF008 safetyUnknown ["Bar", "TYP013"], ["Roll", "NAM012"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options wheatFree --allow axisValue | * | gains SAF008 safetyUnknown ["Bar", "TYP013"], ["Roll", "NAM012"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-kept-flags.ozen --options wheatFree --warn axisValue | * | gains SAF008 safetyUnknown ["Bar", "TYP013"], ["Roll", "NAM012"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-kept.ozen --options wheatFree | * | gains SAF008 safetyUnknown ["Bar", "TYP013"], ["Roll", "NAM012"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-local-enum.ozen --options wheatFree | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-missing.ozen --options wheatFree | * | gains SAF008 safetyUnknown ["Bar", "NAM012"], ["Roll", "NAM012"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-other-enum.ozen | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/allergen-kind-unknown.ozen --options wheatFree | * | gains SAF008 safetyUnknown ["Bar", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/derived-hazard.ozen | * | gains SAF008 safetyUnknown ["Tartare", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/trait-angle-other.ozen | * | gains SAF008 safetyUnknown ["Yam", "TYP035"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/safety/unknown-cause-files | * | new golden: causes in two modules give SAF008 with the cause of the first module loaded, NAM001 of a.ozen (D7, S109)
- Changed output: tests/golden/safety/unknown-cause-files --allow NAM --allow TYP | * | new golden: causes in two modules give SAF008 with the cause of the first module loaded, NAM001 of a.ozen (D7, S109)
- Changed output: tests/golden/safety/unknown-dirt.ozen | * | new golden: an error inside a dirt declaration gives SAF008 ["Mussel", "NAM001"] for the food that leaves it (D8, S20)
- Changed output: tests/golden/safety/unknown-dirt.ozen --allow undefined | * | new golden: an error inside a dirt declaration gives SAF008 ["Mussel", "NAM001"] for the food that leaves it (D8, S20)
- Changed output: tests/golden/safety/unknown-fields.ozen | * | new golden: a misspelt field, value or dirt, a dirt that is no dirt and a field written twice give SAF008 with the causes NAM023, TYP013, NAM001, TYP029 and NAM014, relaxed or not (D8, S17)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry dirtMisspelt --allow undefined | * | new golden: a misspelt field, value or dirt, a dirt that is no dirt and a field written twice give SAF008 with the causes NAM023, TYP013, NAM001, TYP029 and NAM014, relaxed or not (D8, S17)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry dirtNotDirt --allow declarationKind | * | new golden: a misspelt field, value or dirt, a dirt that is no dirt and a field written twice give SAF008 with the causes NAM023, TYP013, NAM001, TYP029 and NAM014, relaxed or not (D8, S17)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry fieldMisspelt --allow unknownField | * | new golden: a misspelt field, value or dirt, a dirt that is no dirt and a field written twice give SAF008 with the causes NAM023, TYP013, NAM001, TYP029 and NAM014, relaxed or not (D8, S17)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry fieldTwice --allow duplicateArgument | * | new golden: a misspelt field, value or dirt, a dirt that is no dirt and a field written twice give SAF008 with the causes NAM023, TYP013, NAM001, TYP029 and NAM014, relaxed or not (D8, S17)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry leavesMisspelt --allow unknownField | * | new golden: a misspelt field, value or dirt, a dirt that is no dirt and a field written twice give SAF008 with the causes NAM023, TYP013, NAM001, TYP029 and NAM014, relaxed or not (D8, S17)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry valueMisspelt --allow axisValue | * | new golden: a misspelt field, value or dirt, a dirt that is no dirt and a field written twice give SAF008 with the causes NAM023, TYP013, NAM001, TYP029 and NAM014, relaxed or not (D8, S17)
- Changed output: tests/golden/safety/unknown-first-cause.ozen | * | new golden: a declaration with two errors gives SAF008 with the first by position, NAM001 (D7, S31)
- Changed output: tests/golden/safety/unknown-first-cause.ozen --allow NAM --allow TYP | * | new golden: a declaration with two errors gives SAF008 with the first by position, NAM001 (D7, S31)
- Changed output: tests/golden/safety/unknown-parent.ozen --options wheatFree | * | new golden: a parent misspelt in an ingredient or in a trait it descends from gives SAF008 ["FOOD", "NAM001"] at each ingredients line that holds the food, relaxed or not (D8, D9, S16, S19)
- Changed output: tests/golden/safety/unknown-parent.ozen --options wheatFree --allow NAM | * | new golden: a parent misspelt in an ingredient or in a trait it descends from gives SAF008 ["FOOD", "NAM001"] at each ingredients line that holds the food, relaxed or not (D8, D9, S16, S19)
- Changed output: tests/golden/safety/unknown-redeclared.ozen --options wheatFree | * | new golden: an ingredient declared twice gives SAF008 ["Roll", "NAM004"] for the kept first declaration, relaxed or not (D8, S18)
- Changed output: tests/golden/safety/unknown-redeclared.ozen --options wheatFree --allow duplicateDefinition | * | new golden: an ingredient declared twice gives SAF008 ["Roll", "NAM004"] for the kept first declaration, relaxed or not (D8, S18)
- Changed output: tests/golden/safety/unknown-still-judged.ozen | * | new golden: a broken food keeps its SAF001 beside SAF008 ["Ham", "NAM023"] (D9, S25)
- Changed output: tests/golden/safety/unknown-still-judged.ozen --allow NAM | * | new golden: a broken food keeps its SAF001 beside SAF008 ["Ham", "NAM023"] (D9, S25)
- Changed output: tests/golden/safety/unknown-type.ozen | * | new golden: Prok written as a type, as an implicit type and in a buy gives SAF008 ["Prok", "NAM001"] once per ingredients line and at the buy, relaxed or not; an error inside an estimates section marks nothing (D7, D8, D9, S12-S14, S24, S26, S97, S102)
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM | * | new golden: Prok written as a type, as an implicit type and in a buy gives SAF008 ["Prok", "NAM001"] once per ingredients line and at the buy, relaxed or not; an error inside an estimates section marks nothing (D7, D8, D9, S12-S14, S24, S26, S97, S102)
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM --allow SAF | * | new golden: Prok written as a type, as an implicit type and in a buy gives SAF008 ["Prok", "NAM001"] once per ingredients line and at the buy, relaxed or not; an error inside an estimates section marks nothing (D7, D8, D9, S12-S14, S24, S26, S97, S102)
- Changed output: tests/golden/safety/unknown-type.ozen --allow undefined | * | new golden: Prok written as a type, as an implicit type and in a buy gives SAF008 ["Prok", "NAM001"] once per ingredients line and at the buy, relaxed or not; an error inside an estimates section marks nothing (D7, D8, D9, S12-S14, S24, S26, S97, S102)
- Changed output: tests/golden/silent/ingredient-type-kind.ozen | * | gains SAF008 safetyUnknown ["Heat", "TYP029"], ["Vegetable", "TYP029"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/state/whole-size-field.ozen | * | gains SAF008 safetyUnknown ["Turnip", "TYP001"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: tests/golden/wash/soil-no-surface.ozen | * | gains SAF008 safetyUnknown ["Clay", "TYP013"] at the use of each food whose safety material the named error leaves unknown (D7, D8, D9)
- Changed output: * | check.emit-definitions | mask ,\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\},|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|"(?:status|errors)":(?:"[a-z]+"|[0-9]+)|"module":"std\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the definitions list the diagnostics SAF008 safetyUnknown (D7, S29), PKG015 dependencyErrors (D13, S91) and TYP043 foodArithmetic (D20, S91), and the std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves (D15, S68); the mask leaves out the SAF008, PKG015 and TYP043 diagnostics, the status and the count of errors, which the lines of their contexts give, the index of the std's file, which differs by context, and the lines of a via span into std/prelude.ozen, which move up a line after Naan
- Changed output: * | check.emit-all | mask ,\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\},|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|"(?:status|errors)":(?:"[a-z]+"|[0-9]+)|"module":"std\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the definitions list the diagnostics SAF008 safetyUnknown (D7, S29), PKG015 dependencyErrors (D13, S91) and TYP043 foodArithmetic (D20, S91), and the std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves (D15, S68); the mask leaves out the SAF008, PKG015 and TYP043 diagnostics, the status and the count of errors, which the lines of their contexts give, the index of the std's file, which differs by context, and the lines of a via span into std/prelude.ozen, which move up a line after Naan
- Changed output: * | check.mask-bindings | mask ,\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\},|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|"(?:status|errors)":(?:"[a-z]+"|[0-9]+)|"module":"std\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the definitions list the diagnostics SAF008 safetyUnknown (D7, S29), PKG015 dependencyErrors (D13, S91) and TYP043 foodArithmetic (D20, S91), and the std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves (D15, S68); the mask leaves out the SAF008, PKG015 and TYP043 diagnostics, the status and the count of errors, which the lines of their contexts give, the index of the std's file, which differs by context, and the lines of a via span into std/prelude.ozen, which move up a line after Naan
- Changed output: * | check.mask-bindings-types | mask ,\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\},|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|"(?:status|errors)":(?:"[a-z]+"|[0-9]+)|"module":"std\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the definitions list the diagnostics SAF008 safetyUnknown (D7, S29), PKG015 dependencyErrors (D13, S91) and TYP043 foodArithmetic (D20, S91), and the std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves (D15, S68); the mask leaves out the SAF008, PKG015 and TYP043 diagnostics, the status and the count of errors, which the lines of their contexts give, the index of the std's file, which differs by context, and the lines of a via span into std/prelude.ozen, which move up a line after Naan
- Changed output: * | check.mask-golden-json | mask ,\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\},|\{"code":"(?:SAF008|PKG015|TYP043)","name":"(?:safetyUnknown|dependencyErrors|foodArithmetic)","category".*?"fixes":\[\]\}|"(?:status|errors)":(?:"[a-z]+"|[0-9]+)|"module":"std\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the definitions list the diagnostics SAF008 safetyUnknown (D7, S29), PKG015 dependencyErrors (D13, S91) and TYP043 foodArithmetic (D20, S91), and the std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves (D15, S68); the mask leaves out the SAF008, PKG015 and TYP043 diagnostics, the status and the count of errors, which the lines of their contexts give, the index of the std's file, which differs by context, and the lines of a via span into std/prelude.ozen, which move up a line after Naan
- Changed output: * | debug.definitions | mask "module":"std\.prelude","file":[0-9]+: same-diff: the definitions list the diagnostics SAF008 safetyUnknown (D7, S29), PKG015 dependencyErrors (D13, S91) and TYP043 foodArithmetic (D20, S91), and the std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves (D15, S68); the mask leaves out the index of the std's file, which differs by context
- Changed output: * | render | mask "module":"std\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the renderer's input holds the definitions, where the definitions list the diagnostics SAF008 safetyUnknown (D7, S29), PKG015 dependencyErrors (D13, S91) and TYP043 foodArithmetic (D20, S91), and the std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves (D15, S68); the mask leaves out the index of the std's file, which differs by context, and the lines of a via span into std/prelude.ozen, which move up a line after Naan
- Changed output: tests/golden/levels/stops-fixed --allow SYN syntax.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN syntax.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN syntax.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN syntax.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN syntax.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow unexpectedToken syntax.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow unexpectedToken syntax.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow unexpectedToken syntax.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow unexpectedToken syntax.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow unexpectedToken syntax.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --warn unexpectedToken syntax.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --warn unexpectedToken syntax.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --warn unexpectedToken syntax.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --warn unexpectedToken syntax.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --warn unexpectedToken syntax.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 --allow nodeLimit limits.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 --allow nodeLimit limits.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 --allow nodeLimit limits.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 --allow nodeLimit limits.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 --allow nodeLimit limits.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 --allow MAC limits.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 --allow MAC limits.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 --allow MAC limits.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 --allow MAC limits.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 --allow MAC limits.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 --allow MAC limits.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 --allow MAC limits.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 --allow MAC limits.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 --allow MAC limits.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 --allow MAC limits.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 --allow SYN limits.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 --allow SYN limits.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 --allow SYN limits.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 --allow SYN limits.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 --allow SYN limits.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN twice.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN twice.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN twice.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN twice.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/levels/stops-fixed --allow SYN twice.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow SYN | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow SYN | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow SYN | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow SYN | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow SYN | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow unexpectedToken | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow unexpectedToken | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow unexpectedToken | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow unexpectedToken | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-syntax-fixed --allow unexpectedToken | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/removed/stops-fixed.ozen --allow removedSyntax | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/removed/stops-fixed.ozen --allow removedSyntax | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/removed/stops-fixed.ozen --allow removedSyntax | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/removed/stops-fixed.ozen --allow removedSyntax | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/removed/stops-fixed.ozen --allow removedSyntax | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-cause-files --allow NAM --allow TYP | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-cause-files --allow NAM --allow TYP | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-cause-files --allow NAM --allow TYP | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-cause-files --allow NAM --allow TYP | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-cause-files --allow NAM --allow TYP | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-dirt.ozen --allow undefined | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-dirt.ozen --allow undefined | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-dirt.ozen --allow undefined | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-dirt.ozen --allow undefined | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-dirt.ozen --allow undefined | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-fields.ozen --entry fieldMisspelt --allow unknownField | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-fields.ozen --entry valueMisspelt --allow axisValue | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-fields.ozen --entry leavesMisspelt --allow unknownField | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-fields.ozen --entry dirtMisspelt --allow undefined | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-fields.ozen --entry dirtNotDirt --allow declarationKind | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-fields.ozen --entry fieldTwice --allow duplicateArgument | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-redeclared.ozen --options wheatFree --allow duplicateDefinition | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-redeclared.ozen --options wheatFree --allow duplicateDefinition | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-redeclared.ozen --options wheatFree --allow duplicateDefinition | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-redeclared.ozen --options wheatFree --allow duplicateDefinition | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-redeclared.ozen --options wheatFree --allow duplicateDefinition | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM --allow SAF | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM --allow SAF | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM --allow SAF | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM --allow SAF | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM --allow SAF | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/options-bad-field.ozen --options today | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-kitchen-same-name.ozen --options today | * | gains SAF008 safetyUnknown ["diners", "NAM004"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-sort-diner-items.ozen --entry dinner --options today | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-sort-lists.ozen --entry dinner --options today | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-sort-names.ozen --options today | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-sort-scalars.ozen --options today | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-typed.ozen --entry gohan --options today | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-untyped.ozen --entry gohan --options today | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen --entry gohan --options today -c 0 | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/typed-options-servings.ozen --entry gohan --options today -s 5 | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | * | a dish's food: Allergen<wheet> reads wheet as a value of AllergenKind and gives TYP013 axisValue, kept when relaxed, and result error (D11, S36)
- Changed output: tests/golden/duplicates/constructs.ozen --options lunch | * | gains SAF008 safetyUnknown ["diners", "NAM014"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/duplicates/diner-records.ozen --options lunch | * | gains SAF008 safetyUnknown ["diners", "NAM014"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/duplicates/options --options opts.ozen --cooks 2 tea.ozen | * | gains SAF008 safetyUnknown ["diners", "NAM014"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/duplicates/options --options opts.ozen tea.ozen | * | gains SAF008 safetyUnknown ["diners", "NAM014"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicFirst | * | gains SAF008 safetyUnknown ["diners", "NAM014"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicSecond | * | gains SAF008 safetyUnknown ["diners", "NAM014"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/kitchen/unknown-field.ozen --kitchen home --options today | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/packages/dep-diner-allergy --options bare | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options misnamed | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt --allow axisValue | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options named | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options record | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options single | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options unstated | * | gains SAF008 safetyUnknown ["diners", "TYP024"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "2"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options vague | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10); gains PKG015 dependencyErrors ["bakery", "3"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/people/allergy-undefined-record-fields.ozen --entry dinner --options today | * | gains SAF008 safetyUnknown ["diners", "NAM001"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/people/diner-allergies-not-list.ozen --entry dinner --options today | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/people/diner-picks-sorts.ozen --entry dinner --options today | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/people/diner-type.ozen --entry dinner --options today | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/people/pick-kind.ozen --entry lunch --options today | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/people/pick-undefined.ozen --entry lunch --options today | * | gains SAF008 safetyUnknown ["diners", "NAM001"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/people/picks-estimates-name.ozen --entry lunch --options today | * | gains SAF008 safetyUnknown ["diners", "NAM001"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow TYP | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow type | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow NAM | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow unknownArgument | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockAllow main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockExpect main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockWarn main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldAllow main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldExpect main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldWarn main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemAllow main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemExpect main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemWarn main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options lax.ozen main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options laxAllow main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options laxWarn main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow TYP main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow axisValue main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow hush main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --warn axisValue main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-kept --options today main.ozen | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options misnamed --allow unknownArgument | * | gains SAF008 safetyUnknown ["diners", "NAM013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo --allow axisValue | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo | * | gains SAF008 safetyUnknown ["diners", "TYP013"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow TYP | * | gains SAF008 safetyUnknown ["diners", "TYP024"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow unstatedPlace | * | gains SAF008 safetyUnknown ["diners", "TYP024"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated | * | gains SAF008 safetyUnknown ["diners", "TYP024"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague --allow type | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options counted --allow TYP | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named --allow type | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single --allow type | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single | * | gains SAF008 safetyUnknown ["diners", "TYP015"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | * | new golden: an unknown field diner: or a Diner's unknown field gives SAF008 safetyUnknown ["diners", "NAM013"] once at the options block's name, relaxed or not, for a block of the project, of a program's options type and of a file given to --options (D10, S32, S34, S35)
- Changed output: tests/golden/safety/options-diners-typo --options misnamed --allow unknownArgument main.ozen | * | new golden: an unknown field diner: or a Diner's unknown field gives SAF008 safetyUnknown ["diners", "NAM013"] once at the options block's name, relaxed or not, for a block of the project, of a program's options type and of a file given to --options (D10, S32, S34, S35)
- Changed output: tests/golden/safety/options-diners-typo --options misnamed main.ozen | * | new golden: an unknown field diner: or a Diner's unknown field gives SAF008 safetyUnknown ["diners", "NAM013"] once at the options block's name, relaxed or not, for a block of the project, of a program's options type and of a file given to --options (D10, S32, S34, S35)
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | * | new golden: an unknown field diner: or a Diner's unknown field gives SAF008 safetyUnknown ["diners", "NAM013"] once at the options block's name, relaxed or not, for a block of the project, of a program's options type and of a file given to --options (D10, S32, S34, S35)
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | * | new golden: an unknown field diner: or a Diner's unknown field gives SAF008 safetyUnknown ["diners", "NAM013"] once at the options block's name, relaxed or not, for a block of the project, of a program's options type and of a file given to --options (D10, S32, S34, S35)
- Changed output: tests/golden/safety/options-diners-typo --options misspelt main.ozen | * | new golden: an unknown field diner: or a Diner's unknown field gives SAF008 safetyUnknown ["diners", "NAM013"] once at the options block's name, relaxed or not, for a block of the project, of a program's options type and of a file given to --options (D10, S32, S34, S35)
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | * | new golden: an unknown field diner: or a Diner's unknown field gives SAF008 safetyUnknown ["diners", "NAM013"] once at the options block's name, relaxed or not, for a block of the project, of a program's options type and of a file given to --options (D10, S32, S34, S35)
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | * | new golden: a requirement's Allergen<k> reads k as an allergen kind; Allergen<wheet> gives TYP013, Allergen<egg> given Naan, Allergen given Cabbage and -> Allergen<egg> given Naan give TYP019, a mixture of Naan matches Allergen<wheat> (D11, S36 to S41)
- Changed output: tests/golden/safety/requirement-allergen.ozen | * | new golden: a requirement's Allergen<k> reads k as an allergen kind; Allergen<wheet> gives TYP013, Allergen<egg> given Naan, Allergen given Cabbage and -> Allergen<egg> given Naan give TYP019, a mixture of Naan matches Allergen<wheat> (D11, S36 to S41)
- Changed output: tests/golden/silent/picks-undefined.ozen --entry lunch --options today | * | gains SAF008 safetyUnknown ["diners", "NAM001"] at the options block's name: an error inside the block but outside the fields its type knows, or inside diners, makes the run's diners unknown (D10)
- Changed output: tests/golden/config/options-bad-field.ozen --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/options-sort-diner-items.ozen --entry dinner --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/options-sort-lists.ozen --entry dinner --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/options-sort-names.ozen --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/options-sort-scalars.ozen --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/options-typed.ozen --entry gohan --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/options-untyped.ozen --entry gohan --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen --entry gohan --options today -c 0 | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/config/typed-options-servings.ozen --entry gohan --options today -s 5 | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | debug.definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/defs/trait-arg-not-enum.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicFirst | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicSecond | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options bare | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options misnamed | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt --allow axisValue | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options named | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options record | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options single | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options unstated | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options vague | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/people/allergy-undefined-record-fields.ozen --entry dinner --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/people/diner-allergies-not-list.ozen --entry dinner --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/people/diner-picks-sorts.ozen --entry dinner --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/people/diner-type.ozen --entry dinner --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/people/pick-kind.ozen --entry lunch --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/people/pick-undefined.ozen --entry lunch --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/people/picks-estimates-name.ozen --entry lunch --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow TYP | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow type | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow NAM | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow unknownArgument | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options blockAllow main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options blockExpect main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options blockWarn main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldAllow main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldExpect main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldWarn main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options itemAllow main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options itemExpect main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options itemWarn main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options lax.ozen main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options laxAllow main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options laxWarn main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow TYP main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow axisValue main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow hush main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options today --warn axisValue main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-kept --options today main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options misnamed --allow unknownArgument | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo --allow axisValue | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow TYP | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow unstatedPlace | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague --allow type | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options counted --allow TYP | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named --allow type | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single --allow type | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misnamed --allow unknownArgument main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misnamed main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options misspelt main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | debug.definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen | check.emit-all | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen | check.emit-definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen | check.mask-bindings | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen | check.mask-bindings-types | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen | check.mask-golden-json | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen | debug.definitions | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/safety/requirement-allergen.ozen | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/silent/picks-undefined.ozen --entry lunch --options today | render | the definitions list the diagnostic SAF008 safetyUnknown (D7, S29) beside the change that the line of this context gives
- Changed output: tests/golden/decl/axis-shape-user.ozen | * | the folder's decl/ingredient.ozen declares ingredient Pork, a std ingredient's name, so NAM024 ["Pork"] joins the diagnostics of the build and the render of the folder (D12, S42)
- Changed output: tests/golden/decl/axis-shape-user.ozen | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/ingredient.ozen | * | the input's ingredient Pork takes a std ingredient's name: NAM024 ["Pork"], an error, in place of NAM006 in every path but its debug ast (D12, S42)
- Changed output: tests/golden/decl/ingredient.ozen | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/ingredient.ozen | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/ingredient.ozen | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/ingredient.ozen | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/ingredient.ozen | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/ingredient.ozen | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/menu.ozen | * | the folder's decl/ingredient.ozen declares ingredient Pork, a std ingredient's name, so NAM024 ["Pork"] joins the diagnostics of the build and the render of the folder (D12, S42)
- Changed output: tests/golden/decl/menu.ozen | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/decl/recipe.ozen | * | the folder's decl/ingredient.ozen declares ingredient Pork, a std ingredient's name, so NAM024 ["Pork"] joins the diagnostics of the build and the render of the folder (D12, S42)
- Changed output: tests/golden/decl/recipe.ozen | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/ingredient-name.ozen | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/ingredient-name.ozen | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/ingredient-name.ozen | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/ingredient-name.ozen | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/ingredient-name.ozen | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/ingredient-name.ozen | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/dish/ingredient-name.ozen | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/langitems/other-name-override.ozen | * | the project's ingredient Onion gives NAM024 ["Onion"], an error, in place of NAM006 and SAF008 ["Onion", "NAM024"] at its use; peel and Fatty keep NAM006 (D12, S42, S46)
- Changed output: tests/golden/langitems/other-name-override.ozen | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/langitems/other-name-override.ozen | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/langitems/other-name-override.ozen | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/langitems/other-name-override.ozen | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/langitems/other-name-override.ozen | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/langitems/other-name-override.ozen | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/langitems/other-name-override.ozen | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/reserved-fixed.ozen --allow reservedName | * | new golden: enum AllergenKind relaxed by --allow reservedName keeps its NAM024, now fixed, with SAF002 (D12, S47)
- Changed output: tests/golden/names/reserved-fixed.ozen --allow reservedName | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/reserved-fixed.ozen --allow reservedName | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/reserved-fixed.ozen --allow reservedName | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/reserved-fixed.ozen --allow reservedName | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/reserved-fixed.ozen --allow reservedName | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | * | new golden: a project's ingredient Carrot gives NAM024 ["Carrot"] at the declaration, kept with SAF002 when relaxed by name or by NAM, and SAF008 ["Carrot", "NAM024"] at its use; extend ingredient Carrot gives none (D12, S42, S43, S45)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | * | new golden: a project's ingredient Carrot gives NAM024 ["Carrot"] at the declaration, kept with SAF002 when relaxed by name or by NAM, and SAF008 ["Carrot", "NAM024"] at its use; extend ingredient Carrot gives none (D12, S42, S43, S45)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow reservedName | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | * | new golden: a project's ingredient Carrot gives NAM024 ["Carrot"] at the declaration, kept with SAF002 when relaxed by name or by NAM, and SAF008 ["Carrot", "NAM024"] at its use; extend ingredient Carrot gives none (D12, S42, S43, S45)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/names/std-ingredient-reserved.ozen --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/packages/dep-shadow-std | * | new golden: a dependency's ingredient Pork without Hazard gives NAM024 ["Pork"] in the dependency and SAF008 ["Pork", "NAM024"] at the user's make of its recipe, kept when relaxed (D12, S44); gains PKG015 dependencyErrors ["butcher", "2"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-shadow-std | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | * | new golden: a dependency's ingredient Pork without Hazard gives NAM024 ["Pork"] in the dependency and SAF008 ["Pork", "NAM024"] at the user's make of its recipe, kept when relaxed (D12, S44); gains PKG015 dependencyErrors ["butcher", "2"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | * | new golden: a dependency's ingredient Pork without Hazard gives NAM024 ["Pork"] in the dependency and SAF008 ["Pork", "NAM024"] at the user's make of its recipe, kept when relaxed (D12, S44); gains PKG015 dependencyErrors ["butcher", "2"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | * | the input's Egg is renamed HouseEgg, since a std ingredient's name is now NAM024 and the golden checks the allergen bowl, not the override; its NAM006 line leaves (D12, S105)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-bowl.ozen --entry lunch --kitchen home --options today | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-bowl.ozen | * | the input's Egg is renamed HouseEgg, since a std ingredient's name is now NAM024 and the golden checks the allergen bowl, not the override; its NAM006 line leaves (D12, S105)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | * | the input's Egg is renamed HouseEgg, since a std ingredient's name is now NAM024 and the golden checks the allergen bowl, not the override; its NAM006 line leaves (D12, S105)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29)
- Changed output: tests/golden/safety/allergen-in-portion.ozen | * | the input's Egg is renamed HouseEgg, since a std ingredient's name is now NAM024 and the golden checks the allergen bowl, not the override; its NAM006 line leaves (D12, S105)
- Changed output: tests/golden/packages/dep-diag-suppressed | * | gains PKG015 dependencyErrors ["dashi", "1"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-diner-allergy --options wheatFree | * | gains PKG015 dependencyErrors ["bakery", "1"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-saf-shown | * | gains PKG015 dependencyErrors ["dashi", "1"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dependency-duplicate | * | gains PKG015 dependencyErrors ["dashi", "1"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/record/none-default-package | * | gains PKG015 dependencyErrors ["pot", "2"] at the user's requires entry: a dependency with errors, counted as its own annotations leave them, makes the user's result an error (D13, S48, S51)
- Changed output: tests/golden/packages/dep-error-line | * | new golden: a dependency with an error gives PKG015 at its requires entry, one reached only through another dependency at the start of package.ozen, one line per package however it is reached, each package counting its own errors; the user's --allow, options, --deny and --strict keep the line and its count, a relaxation of PKG015 adding SAF002 (D13, S48, S49, S52, S53)
- Changed output: tests/golden/packages/dep-error-line --allow dependencyErrors | * | new golden: a dependency with an error gives PKG015 at its requires entry, one reached only through another dependency at the start of package.ozen, one line per package however it is reached, each package counting its own errors; the user's --allow, options, --deny and --strict keep the line and its count, a relaxation of PKG015 adding SAF002 (D13, S48, S49, S52, S53)
- Changed output: tests/golden/packages/dep-error-line --allow PKG | * | new golden: a dependency with an error gives PKG015 at its requires entry, one reached only through another dependency at the start of package.ozen, one line per package however it is reached, each package counting its own errors; the user's --allow, options, --deny and --strict keep the line and its count, a relaxation of PKG015 adding SAF002 (D13, S48, S49, S52, S53)
- Changed output: tests/golden/packages/dep-error-line --options lax | * | new golden: a dependency with an error gives PKG015 at its requires entry, one reached only through another dependency at the start of package.ozen, one line per package however it is reached, each package counting its own errors; the user's --allow, options, --deny and --strict keep the line and its count, a relaxation of PKG015 adding SAF002 (D13, S48, S49, S52, S53)
- Changed output: tests/golden/packages/dep-error-line --allow unended | * | new golden: a dependency with an error gives PKG015 at its requires entry, one reached only through another dependency at the start of package.ozen, one line per package however it is reached, each package counting its own errors; the user's --allow, options, --deny and --strict keep the line and its count, a relaxation of PKG015 adding SAF002 (D13, S48, S49, S52, S53)
- Changed output: tests/golden/packages/dep-error-line --deny vagueAmount | * | new golden: a dependency with an error gives PKG015 at its requires entry, one reached only through another dependency at the start of package.ozen, one line per package however it is reached, each package counting its own errors; the user's --allow, options, --deny and --strict keep the line and its count, a relaxation of PKG015 adding SAF002 (D13, S48, S49, S52, S53)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-make | * | new golden: a dependency's recipe with a broken food gives SAF008 at its own ingredients line and none at the user's make, beside the dependency's PKG015 (D9, D13, S54)
- Changed output: tests/golden/packages/dep-error-make --allow NAM | * | new golden: a dependency's recipe with a broken food gives SAF008 at its own ingredients line and none at the user's make, beside the dependency's PKG015 (D9, D13, S54)
- Changed output: tests/golden/packages/dep-error-make --allow SAF | * | new golden: a dependency's recipe with a broken food gives SAF008 at its own ingredients line and none at the user's make, beside the dependency's PKG015 (D9, D13, S54)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen | * | new golden: a bundle file's dependency module with a broken ingredient gives SAF008 at its use, kept by --allow NAM (D9, S110)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen --allow NAM | * | new golden: a bundle file's dependency module with a broken ingredient gives SAF008 at its use, kept by --allow NAM (D9, S110)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/estimates/wait-limit | * | NAM009 ambiguousEntry of a bundle with no entry, reported at the start of the first file, a dependency's module here, is shown as the project's error where the range start hid it and printed result ok (D13)
- Changed output: tests/golden/packages/dep-diag-suppressed | check.emit-definitions | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diag-suppressed | check.emit-all | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diag-suppressed | check.mask-bindings | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diag-suppressed | check.mask-bindings-types | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diag-suppressed | check.mask-golden-json | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy --options wheatFree | render | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-diner-allergy | * | NAM009 ambiguousEntry of a bundle with no entry, reported at the start of the first file, a dependency's module here, is shown as the project's error where the range start hid it and printed result ok (D13)
- Changed output: tests/golden/packages/dep-error-line | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow dependencyErrors | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow dependencyErrors | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow dependencyErrors | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow dependencyErrors | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow dependencyErrors | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow PKG | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow PKG | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow PKG | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow PKG | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow PKG | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --options lax | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --options lax | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --options lax | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --options lax | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --options lax | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow unended | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow unended | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow unended | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow unended | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --allow unended | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --deny vagueAmount | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --deny vagueAmount | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --deny vagueAmount | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --deny vagueAmount | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-line --deny vagueAmount | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow SAF | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow SAF | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow SAF | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow SAF | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-make --allow SAF | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | debug.definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety | * | new golden: D23's table, each dependency's error by the safety forms and the relaxations, gives the dependency's PKG015 and SAF008 and never ends ok (D23, S55)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | * | new golden: the dependency broken's syntax error stops the checks of every safety form and is kept fixed by --allow SYN, with SAF002 (D6, D23, S55)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | * | new golden: the dependency broken's syntax error stops the checks of every safety form and is kept fixed by --allow SYN, with SAF002 (D6, D23, S55)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | * | new golden: the dependency broken's syntax error stops the checks of every safety form and is kept fixed by --allow SYN, with SAF002 (D6, D23, S55)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | check.emit-definitions | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | check.emit-all | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | check.mask-bindings-types | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | check.mask-golden-json | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | render | the change of this context's line of every path, beside the definitions that list SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91)
- Changed output: tests/golden/record/none-default-package | check.emit-definitions | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/record/none-default-package | check.emit-all | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/record/none-default-package | check.mask-bindings | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/record/none-default-package | check.mask-bindings-types | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/record/none-default-package | check.mask-golden-json | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/record/none-default-package | render | the definitions list the diagnostics SAF008 safetyUnknown (D7, S29) and PKG015 dependencyErrors (D13, S91) beside the change that the line of this context gives
- Changed output: tests/golden/packages/dep-first-file-entry | * | new golden: a diagnostic with no place, reported at the start of a dependency's file, stays the project's: shown, and no PKG015 (D13)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | * | new golden: an allergen dirt of 252 characters is washed for, with its SCH006, as one of 251 is, since the kinds are held as kinds and composed with no buffer (D14, S57); its eggs also leave allergen(egg) after the long dirt they write (D15)
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.emit-definitions | new golden: the run of the dirt of 252 characters gains its wash and SCH006 (D14, S57) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.emit-all | new golden: the run of the dirt of 252 characters gains its wash and SCH006 (D14, S57) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.mask-bindings | new golden: the run of the dirt of 252 characters gains its wash and SCH006 (D14, S57) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.mask-bindings-types | new golden: the run of the dirt of 252 characters gains its wash and SCH006 (D14, S57) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | check.mask-golden-json | new golden: the run of the dirt of 252 characters gains its wash and SCH006 (D14, S57) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchLong --kitchen home --options today | render | new golden: the run of the dirt of 252 characters gains its wash and SCH006 (D14, S57) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | * | new golden: the eggs leave allergen(egg) on the bowl after the dirt of 251 characters they write, so the schedule's JSON lists the dirt and its rule cases (D15)
- Changed output: <global> | debug.embedded-std | the embedded std's ingredients SteamedNoodles, Naan, Egg, CurryRoux, VanillaIce, Cream and Milk no longer write allergen in leaves, Naan's line with it (D15, S68)
- Changed output: tests/golden/actiondef/duplicate.ozen | * | the duplicate action's via span points at std's mix, which moves from std/prelude.ozen:782 to :781 once Naan's line leaves: allergen leaves the prelude (D15)
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | * | the egg mixture simmered in pot#2 now leaves allergen(egg) there, so the egg-allergic diner's toriDon simmers in pot#3 and the schedule's JSON lists the dirt (D16)
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | * | the mixture with egg mixed in the bowl now leaves allergen(egg) on it, so the schedule's JSON lists the mark (D16)
- Changed output: samples/menuE --kitchen home --entry juiceTime | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/menuB --kitchen home --entry curryRice | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/curryRice --kitchen home --entry curryRice | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/T3a --kitchen noCooker --entry dinner | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/T3b --kitchen withDishwasher --entry dinner --cleanup afterMeal | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: samples/T3b --kitchen withDishwasher --cleanup afterMeal --entry dinner | * | a mixture of a food with allergens (the roux, milk or an egg) now leaves its allergen dirts on the tools that hold it, so the schedule's JSON lists the marks and their rule cases (D16)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | * | new golden: Bread with Allergen<wheat> and no leaves: gets the board and the knife washed after allergen(wheat) before the wheat-allergic diner's cabbage (D15, S60)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | * | new golden: a food whose allergen comes from the trait Gluten : Allergen<wheat> leaves allergen(wheat) (D16, S66)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | * | new golden: a part of Bread leaves allergen(wheat) (D16, S108)
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | * | new golden: an ingredient that contains Naan leaves allergen(wheat) and allergen(milk) (D16, S108)
- Changed output: tests/golden/wash/allergen-mixture.ozen --entry naanLunch --kitchen home --options wheatFree | * | new golden: a mixture of Naan and lettuce gets the bowl washed before the wheat-allergic diner's food, as Naan alone does (D16, S65)
- Changed output: tests/golden/wash/allergen-order.ozen --entry dessertLunch --kitchen home --options milkFree | * | new golden: VanillaIce leaves starch, then allergen(milk), in the schedule's JSON (D15, S101)
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | * | new golden: a dirt, a recipe and an options block named allergen are each NAM024 reservedName (D15, S64)
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | * | new golden: a dirt, a recipe and an options block named allergen are each NAM024 reservedName, kept with SAF002 (D15, S64)
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | check.emit-definitions | new golden: the declarations named allergen are NAM024 (D15, S64) beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | check.emit-all | new golden: the declarations named allergen are NAM024 (D15, S64) beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | check.mask-bindings | new golden: the declarations named allergen are NAM024 (D15, S64) beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | check.mask-bindings-types | new golden: the declarations named allergen are NAM024 (D15, S64) beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | check.mask-golden-json | new golden: the declarations named allergen are NAM024 (D15, S64) beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | debug.definitions | new golden: the declarations named allergen are NAM024 (D15, S64) beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | render | new golden: the declarations named allergen are NAM024 (D15, S64) beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | check.emit-definitions | new golden: the declarations named allergen are NAM024, kept with SAF002 (D15, S64), beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | check.emit-all | new golden: the declarations named allergen are NAM024, kept with SAF002 (D15, S64), beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | check.mask-bindings | new golden: the declarations named allergen are NAM024, kept with SAF002 (D15, S64), beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | check.mask-bindings-types | new golden: the declarations named allergen are NAM024, kept with SAF002 (D15, S64), beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | check.mask-golden-json | new golden: the declarations named allergen are NAM024, kept with SAF002 (D15, S64), beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | debug.definitions | new golden: the declarations named allergen are NAM024, kept with SAF002 (D15, S64), beside the definitions' changes
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | render | new golden: the declarations named allergen are NAM024, kept with SAF002 (D15, S64), beside the definitions' changes
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/sched/pull-forward-fallback.ozen --kitchen home --options family --entry dinner | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.emit-definitions | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.emit-all | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.mask-bindings | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.mask-bindings-types | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | check.mask-golden-json | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry breadLunch --kitchen home --options wheatFree | render | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.emit-definitions | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.emit-all | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.mask-bindings | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.mask-bindings-types | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | check.mask-golden-json | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry glutenLunch --kitchen home --options wheatFree | render | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.emit-definitions | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.emit-all | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.mask-bindings | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.mask-bindings-types | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | check.mask-golden-json | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry crustLunch --kitchen home --options wheatFree | render | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.emit-definitions | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.emit-all | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.mask-bindings | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.mask-bindings-types | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | check.mask-golden-json | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-from-trait.ozen --entry wrapLunch --kitchen home --options wheatFree | render | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/wash/allergen-long-dirt.ozen --entry lunchShort --kitchen home --options today | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/wash/allergen-mixture.ozen --entry naanLunch --kitchen home --options wheatFree | check.emit-definitions | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-mixture.ozen --entry naanLunch --kitchen home --options wheatFree | check.emit-all | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-mixture.ozen --entry naanLunch --kitchen home --options wheatFree | check.mask-bindings | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-mixture.ozen --entry naanLunch --kitchen home --options wheatFree | check.mask-bindings-types | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-mixture.ozen --entry naanLunch --kitchen home --options wheatFree | check.mask-golden-json | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-mixture.ozen --entry naanLunch --kitchen home --options wheatFree | render | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-order.ozen --entry dessertLunch --kitchen home --options milkFree | check.emit-all | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-order.ozen --entry dessertLunch --kitchen home --options milkFree | check.mask-bindings | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-order.ozen --entry dessertLunch --kitchen home --options milkFree | check.mask-bindings-types | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-order.ozen --entry dessertLunch --kitchen home --options milkFree | check.mask-golden-json | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: tests/golden/wash/allergen-order.ozen --entry dessertLunch --kitchen home --options milkFree | render | new golden: the schedule gains the marks of the dirt allergen from the trait (D15, D16) beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options family --entry dinner | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options family --entry dinner | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --entry curryRice | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --entry curryRice | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --entry curryRice | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --entry curryRice | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --entry curryRice | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --entry curryRice | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --entry curryRice | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --entry curryRice | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --entry curryRice | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --entry curryRice | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --entry juiceTime | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --entry juiceTime | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --entry juiceTime | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --entry juiceTime | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --entry juiceTime | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | check.emit-all | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | check.mask-bindings | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | check.mask-bindings-types | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | check.mask-golden-json | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | render | the schedule gains the marks of the dirt allergen from the trait (D15, D16), which the line of this context gives, beside the definitions' changes
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchBound --kitchen home --options wheatFree | * | new golden: alternatives of choose bound by an earlier let schedule as makes written in the choose; the wheat-allergic diner's cabbage gets allergicPerson(wheat) and is cut before the Naan (D17, S69, S71)
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchThree --kitchen home --options threeDiners | * | new golden: of three bound alternatives only the one the wheat-allergic diner picks gets allergicPerson(wheat), and it is cut before the Naan (D17, S69, S71)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | * | new golden: make of a recipe that ends in a list gives a list whose items carry Naan's allergens, so the plate gives SAF004 beside its TYP015 ["Food", "List"] (D18, S72)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | * | new golden: --allow type lowers the plate's TYP015 and keeps the SAF004 of the made list's Naan, so the result is error (D18, S73)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | * | new golden: -> Food on a recipe that ends in a list gives TYP019 naming the list's type, beside the plate's SAF004 and TYP015 (D18, S74)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | * | new golden: --allow type lowers TYP015 and keeps TYP019 with the list's type and the SAF004 (D18, S73, S74)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | * | new golden: the items of a made list carry the allergens of every food their recipe used, so a list of cabbage and cucumber cut beside Naan gives SAF004 when plated, kept by --allow type (D18, S73)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | * | new golden: a list plated judges the allergens of the foods it holds, SAF004 beside the TYP015 ["Food", "List"] (D19, S75)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | * | new golden: --allow type lowers the list's TYP015 and keeps its SAF004, so the result is error (D19, S75)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | * | new golden: a tuple plated judges the allergens of the foods it holds, SAF004 beside the TYP015 ["Food", "Tuple"] (D19, S107)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | * | new golden: --allow type lowers the tuple's TYP015 and keeps its SAF004, so the result is error (D19, S107)
- Changed output: tests/golden/args/food-arithmetic.ozen | * | new golden: +, -, *, /, ==, < and and with a food, a list or a choice operand give TYP043 foodArithmetic with the operator and the kind, and no LIN006 (D20, S77, S79, S98)
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | * | new golden: TYP043 relaxed by name stays an error, with SAF002 at the start of the file (D20, S78)
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | * | new golden: TYP043 relaxed by its category stays an error, with SAF002 at the start of the file (D20, S78)
- Changed output: tests/golden/args/range-reversed-size.ozen | * | mix(diced + carrotDice) gains TYP043 ["+", "Food"] beside its TYP033 (D20, S81)
- Changed output: tests/golden/control/condition-on-an-error.ozen | * | rice == pork and bad == 2, with a food operand, give TYP043 ["==", "Food"] in place of the condition's TYP015 ["Bool", "Value"] (D20, S98)
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | * | rice / result, a food divided by Nothing, gives TYP043 ["/", "Food"] in place of TYP015 ["Quantity", "Nothing"] (D20)
- Changed output: tests/golden/stages/make-no-result.ozen | * | rice / result gives TYP043 ["/", "Food"] in place of TYP015 ["Quantity", "Nothing"], and rice / nope, a food divided by an undefined name, gains TYP043 beside its NAM001 (D20)
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/food-arithmetic.ozen | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/args/range-reversed-size.ozen | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/condition-on-an-error.ozen | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/condition-on-an-error.ozen | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/condition-on-an-error.ozen | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/condition-on-an-error.ozen | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/condition-on-an-error.ozen | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/stages/make-no-result.ozen | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/stages/make-no-result.ozen | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/stages/make-no-result.ozen | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/stages/make-no-result.ozen | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/stages/make-no-result.ozen | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchBound --kitchen home --options wheatFree | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchBound --kitchen home --options wheatFree | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchBound --kitchen home --options wheatFree | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchBound --kitchen home --options wheatFree | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchBound --kitchen home --options wheatFree | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchBound --kitchen home --options wheatFree | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchThree --kitchen home --options threeDiners | check.emit-all | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchThree --kitchen home --options threeDiners | check.emit-definitions | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchThree --kitchen home --options threeDiners | check.mask-bindings | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchThree --kitchen home --options threeDiners | check.mask-bindings-types | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchThree --kitchen home --options threeDiners | check.mask-golden-json | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/wash/choose-bound.ozen --entry lunchThree --kitchen home --options threeDiners | render | the output shows the change that the line of this context gives, beside the definitions' TYP043 foodArithmetic (D20, S91), which the mask of every context does not reach here
- Changed output: tests/golden/packages/dep-own-allow | * | new golden: a dependency's own @allow(unended) and @allow(undefined) lower its errors, so PKG015 counts only its SAF008, which the annotation cannot lower, with and without the user's --allow unended (D13, S52); at the range start the dependency's misspelt type was hidden and the run ended result ok
- Changed output: tests/golden/packages/dep-own-allow --allow unended | * | new golden: a dependency's own @allow(unended) and @allow(undefined) lower its errors, so PKG015 counts only its SAF008, which the annotation cannot lower, with and without the user's --allow unended (D13, S52); at the range start the dependency's misspelt type was hidden and the run ended result ok
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry | * | new golden: an alias whose member does not resolve gives SAF008 [ALIAS, "NAM001"] where a recipe or a menu takes it, relaxed or not, as a misspelt ingredient type does (D8, D9, S113)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | * | new golden: an alias whose member does not resolve gives SAF008 [ALIAS, "NAM001"] where a recipe or a menu takes it, relaxed or not, as a misspelt ingredient type does (D8, D9, S113)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | * | new golden: an alias whose member does not resolve gives SAF008 [ALIAS, "NAM001"] where a recipe or a menu takes it, relaxed or not, as a misspelt ingredient type does (D8, D9, S113)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | * | new golden: an alias whose member does not resolve gives SAF008 [ALIAS, "NAM001"] where a recipe or a menu takes it, relaxed or not, as a misspelt ingredient type does (D8, D9, S113)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | * | new golden: an alias whose member does not resolve gives SAF008 [ALIAS, "NAM001"] where a recipe or a menu takes it, relaxed or not, as a misspelt ingredient type does (D8, D9, S113)
- Changed output: tests/golden/packages/dep-own-allow --allow unended | check.emit-all | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow --allow unended | check.emit-definitions | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow --allow unended | check.mask-bindings | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow --allow unended | check.mask-bindings-types | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow --allow unended | check.mask-golden-json | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow | check.emit-all | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow | check.emit-definitions | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow | check.mask-bindings | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow | check.mask-bindings-types | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/packages/dep-own-allow | check.mask-golden-json | new golden: PKG015 counts the dependency's SAF008 only, its own annotations lowering the rest (D13, S52), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | check.emit-all | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | check.emit-definitions | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | check.mask-bindings | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | check.mask-bindings-types | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | check.mask-golden-json | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | render | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | check.emit-all | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | check.emit-definitions | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | check.mask-bindings | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | check.mask-bindings-types | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | check.mask-golden-json | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | render | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | check.emit-all | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | check.emit-definitions | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | check.mask-bindings | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | check.mask-bindings-types | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | check.mask-golden-json | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | render | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | check.emit-all | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | check.emit-definitions | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | check.mask-bindings | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | check.mask-bindings-types | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | check.mask-golden-json | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | render | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry | render | new golden: an alias whose member does not resolve gives SAF008 at its use (D8, D9, S113), beside the definitions' changes

---

## 10. Risks

- **R1. Errors grow by one**: a misspelt type or field now gives its own error and a `SAF008` (R8.7). Each `SAF008`
  names its cause (D7), one per food and run (S24), and a declaration nobody uses gives none (S21).
- **R2. The sweep's time in CI**: the review's sweep ran 2,678 mutants with up to six runs each; P1-1 measures the wall
  time on the `checks` runner (§3.1). If it exceeds 10 minutes, P1-1 gives the goal a job of its own in
  `ci/jobs.txt` and `.github/workflows/ci.yml` (a `safety` job of the push class), as the overview's rule allows, and
  says so in §5.1.
- **R3. A marked declaration from an unrelated error**: D8 marks a declaration on any error inside it, so an error
  that does not touch safety (a misspelt `unitWeight`'s unit) still gives `SAF008` at its uses. It is the closed
  side Q1 chose; the error names its cause, and fixing that error removes both.
- **R4. A dependency's author sees nothing new**: `PKG015` is shown to the user, not in the dependency's own check,
  which already shows its errors; no change there.
- **R5. Plans A and B1 carried out otherwise**: their decisions were taken as recommended (2026-12-17), and this plan
  rests on A's line forms and B1's fixed table as built; P0-1 reads both (§3.1) and corrects §2, §4 and §5 before the
  range starts.
- **R6. The sweep's reach**: the kinds are text patterns; a safety material written in a form no kind matches is
  held by the goldens alone. A new syntax of a safety material adds a kind to `scripts/safety-sweep.py` (R8.7);
  P5-3's audit reads the kinds against `core/src/fields.def`'s safety fields.
- **R7. The allergen dirt reaches more steps**: D15 and D16 add marks where the std's eight foods did not need them
  (mixtures, project foods without `leaves: allergen`), so a schedule gains washes. Each is a changed output of §9
  with its reason, and the samples are compared (`G-SAMPLE-CHECK`, `G-SC-SAME`).
- **R8. A release with plan B1's behaviour**: `0.9.0` carries B1's `NAM014` and this plan's fixed errors; a project
  that relaxed a `SYN`, `MAC` or `NAM014` error or redeclared a std ingredient fails after it. Both are written in
  `reference/language.md` (S89), and the version is a minor one under `0.x` (D2).
