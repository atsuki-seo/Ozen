# The documents in one place: the reasons in concept, the rules in reference, the ended files out (plan G)

- Written: 2026-12-17
- Source: revision 8 of the owner's structure review (the campaign's design notes, outside the repository), plan G of
  its split, with the owner's answers Q1 to Q14 of 2026-12-17 (all as recommended): Q9 removes, moves and merges the
  eleven rows of its list; Q13 leaves the support layer to a later plan and gives the stale sections of the candidates
  file to this plan; Q14 runs this plan beside plan A (`plans/ozen-gate-exceptions.md`) on `main`, before plan B1.
  Facts of the campaign outside the repository are cited as "findings" (`D8-n`: documents and outputs; `I8-n`: the
  implementation; `C1` to `C28`: the state of the candidates); inputs written for this plan are cited as "probe
  `NAME`", kept in a scratch folder, not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`, after plan 8 and its release `0.8.0` (`7afe2769`).
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, releases), the criteria of the review: **U3** (one fact,
  one place; the norm of a rule of the language is written only in `reference/`), **U5** (nothing written is
  dropped in silence), **G7** (an exception is narrow, and a line that excepts nothing more fails). The standing goals
  of the earlier plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes documents, removes what has ended, and removes four definitions nothing uses. It changes no
  verdict of a recipe that does not name a removed thing. The outputs that do change (the definitions printed, the
  inputs rewritten, a phrase, an annotation's target) are `- Changed output:` lines of §9 with their reasons, and
  nothing else differs (`G-DX-SAME`); the folders the plan does not touch are listed in `G-DX-SURFACE`.
- It has three parts, ordered by what they depend on (D4). **Out and moved** (Phase 1): the two ended documents, the
  frozen vocabulary with its tools and goals, the template of `ozen init` into `cli/`, one list of retired codes, the
  estimates' README and the prior work (D6 to D10). **Unused definitions** (Phase 2): the std's `ChocolateSauce` and
  `beforeMelts`, `@group` on an ingredient line, the estimates' `Hardness`, `nominalCutSize`, `EST010` and `EST012`,
  and the phrase of `NAM020` (D11 to D13, D18, D21). **The documents** (Phase 3): `docs/concept.md` cut to its
  reasons with its rules carried to `reference/`, a lint that keeps it so, the fixes of the reference and the
  READMEs, and the candidates file brought up to date (D14 to D19). Phase 4 audits, raises the estimates' version to
  `0.5.0` after the last comparison (D20) and ends.
- Each task ends in a command whose result decides it. The goals `G-DX-*` (§5) check only what the plan reaches; they
  run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1).
- The 22 decisions of §2 are decided, each with its reason: nineteen by the repository's rules, the owner's answers or
  what the facts allow, and D10 (the prior work), D15 (the examples kept in `docs/concept.md`) and D20 (the
  estimates' version) by the owner, as recommended, on 2026-12-17. P0-1 checks them again against the facts at the
  range start.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **reason** is a sentence that says why the language is as it is; a **rule** says what a recipe may write
  and what the compiler does with it. The **concept** is `docs/concept.md`; **START** is the range start of §9.

---

## 1. Goal and scope

**Goal.** A reader finds each rule of the language in one place, `reference/`, whose examples the gates run; the
concept says only why. What has ended leaves the tree (it stays readable at the tag `v0.8.0`), and nothing the
compiler holds is held for no reader. A check at commit time keeps the concept from growing rules again.

### In scope

- **`docs/concept.md`** (1,771 lines) to its reasons, about 300 lines; its rules carried to `reference/` and
  `cli/README.md`; its old roadmap and open questions (§12 to §14) out; the lists of its §12 and the check of its §4.8
  moved off it (D14, D15, D17). The stale import example (findings D8-9), API example (D8-10), the claim that
  `--strict` is `--deny strict` (D8-13) and the lines I8-16 names (`docs/concept.md:205`, `:737`) leave with it.
- **Out** (Q9): `docs/prototype-report.md`, `docs/record-requirements.md`; `spec/vocab`, `spec/schema`,
  `spec/fixtures`, `spec/samples`, `tools/vocabcheck`, `tools/fct`, `tools/std-from-vocab`, the goals `G-VOCAB-CHECK`,
  `G-VOCAB-CHECK-FAST` and `G-VOCAB-FROZEN` (D6); the std's `ChocolateSauce` and `beforeMelts` (D11); `@group` on an
  ingredient line (D12, findings L7); the estimates' `Hardness`, `nominalCutSize` and its codes `EST010`, `EST012`,
  retired by the rule of retired codes (D13).
- **Moved and merged**: `reference/agents-template.md` to `cli/agents-template.md` (D7); the two lists of retired codes
  to one (D8); the rule of the estimates' names to `reference/estimates.md` only (D9); `spec/notes/prior-work*` and the
  concept's §11 (D10).
- **Documents that disagree** (D18): `renderers/README.md`'s book (D8-7); `NAM020`'s phrase that names macros (D8-8);
  `--strict` told two ways (D8-13); the reserved words (`core/src/lex.c:7` against `reference/language.md:2042`); no
  user's description of `--emit`, `--fixes` and `--max-*`; the three meanings of `level` (I8-16).
- **The candidates file** `plans/ozen-authoring-support.md`: its stale §2 and §3 corrected and the state of C1 to C28
  written, in English (D19).
- **The estimates' version**: `0.4.0` to `0.5.0`, since D13 changes the package's definitions; the release `0.9.0` of
  plan B2 carries it (D20).
- **Gates** (the review's gate table, R8.4.3): the check of the documents' examples reaches the concept, and a lint
  keeps the norm in `reference/` (D16).

### Out of scope (why)

- **`--fail-alloc-at` out of `--help`**, **`ozen bundle [ENTRY]` in `--help` against `cli/README.md`'s `[ENTRY|DIR]`**
  (D8-11), **the schema of `out/index.json` and the key `schedules` of `--emit schedule`** (D8-14), and **the flags
  ignored in silence** (D8-12): changes of the command, plan C's (`plans/ozen-cli-entries.md`). This plan documents
  the flags as they are; the lint of D16 makes plan C keep `cli/README.md` in step.
- **A `--kind book`** for `renderers/lib/book.mjs` (D8-7's alternative): a new output, not a document; this plan
  corrects the README (D18).
- **`@deny` on a schedule that rests on an estimate** (D8-6): no plan of the review takes it, and
  `reference/estimates.md:80` already states the rule; a sentence in `reference/language.md` is left for the plan that
  next writes the annotations.
- **The duplicate example of `README.md` and `renderers/README.md`**: both are run by `G-DOCS-EXAMPLES`, so they
  cannot drift; not a rule of the language.
- **`paper/28-C/`**: not tracked (`.git/info/exclude`); the owner moves it.
- **`spec/sources/search-log.yaml`**: kept as written (overview, Language); its entries that cover a removed
  definition stay as history (§3).
- **`data/mext-fct-2023/`**: kept, with its attribution (D6).
- **The support layer and the candidates themselves** (Q13): only the file's facts are corrected.
- **`docs/gates.md`**: plan A's.

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push before
  the next phase. Expected outputs and the code that produces them are separate commits (`G-REPO-SEPARATION`); a new
  test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`); a new golden that is green when
  added is a commit of its own, named in `scripts/red-first-exceptions.txt` in a later commit, in the form that file
  has at that time (plan A rewrites its reasons, Q11). (2026-12-17, settled by the repository's rules and plan 8's D1.)

### D2. Versions and release [decided]

- **Decision:** `VERSION` and `stdlib/package.ozen` stay `0.8.0` through the range; the plan makes no release. The
  std loses two definitions (D11) and an annotation a target (D12), which the next minor version says; Q7 publishes
  `0.9.0` at the end of plan B2, after this plan, and that release carries them. `schemas` and `bindings` do not
  change. The estimates' version goes to `0.5.0` in this plan, and `0.9.0` carries it (D20). (Decided by the owner's
  Q7 and Q14, 2026-12-17: this plan runs before B1 and B2, and the next release is B2's.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-DX-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan (P0-2), recorded in §9. `G-DX-SAME` compares the range start's build on the inputs of a worktree of
  the range start with `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file
  (D21 for their form). `G-DX-DEFS` compares the definitions of the two builds. `G-DX-SURFACE` wants no change in the
  folders neither this plan nor plan A touches. The plan's goals run by hand at the tasks and the phase gates; none is
  a row of `ci/goals.tsv`, and they leave with this file. No `G-DX-TIME`: no task changes a code path but by removing
  a check of data no estimate reads (D13), and plan A makes the comparison of times a standing CI goal (Q12).
  (Decided by recommendation, 2026-12-17; reason: the form of plans 7 and 8, which ran green through their gates.)

### D4. Order of the stages [decided]

- **Decision:** out and moved (Phase 1: D6 to D10) → unused definitions (Phase 2: D11 to D13, D18's phrase, D21) →
  the documents (Phase 3: D14 to D19) → the audit and the end (Phase 4: D20, D22). Each phase ends at a gate (D1).
  (Decided by recommendation, 2026-12-17; reason: Phase 1 changes no product output, so its gate shows
  `G-DX-SAME` with no line of §9 and checks the build of a range start whose template moved (D7) before any output
  differs; Phase 2's removals come before the concept and the reference are rewritten, so that Phase 3 does not
  describe `ChocolateSauce`, `@group` on an ingredient or `nominalCutSize` only to remove them; the lint of D16 comes
  after the concept it checks.)

### D5. Beside plan A [decided]

- **Decision:** plan A (`plans/ozen-gate-exceptions.md`) runs at the same time on `main` (Q14). Both change rows of
  `ci/goals.tsv` and lines of `scripts/`: this plan changes only the rows and lines §4.10 names, finds a row by its
  goal ID and command, never by its line number, and rebases on `origin/main` before each push; a conflict keeps both
  sides' rows, and `scripts/goals.sh --lint` runs again after it. Where plan A changes a file this plan also changes
  (`scripts/red-first-exceptions.txt`, `scripts/selftest-exceptions.txt`, `scripts/compare-outputs.py`,
  `scripts/rules_docs.py`), a task of this plan writes its lines in the form that file has at `HEAD` when the task
  starts. `G-DX-SURFACE` leaves out `scripts/`, `ci/`, `.githooks/`, `.github/` and `docs/gates.md`, which plan A
  changes. (Decided by the owner's Q14 and the review's note that A and G share only `ci/goals.tsv`; the rest by
  recommendation, 2026-12-17.)

### D6. The frozen vocabulary and what it leaves [decided]

- **Decision:** `spec/vocab`, `spec/schema`, `spec/fixtures`, `spec/samples`, `tools/vocabcheck`, `tools/fct`,
  `tools/std-from-vocab`, `scripts/vocab-frozen.txt`, the subcommands `vocab-check`, `vocab-check-fast` and
  `vocab-frozen` of `scripts/rules_build.py`, the rows of `G-VOCAB-CHECK`, `G-VOCAB-CHECK-FAST` and `G-VOCAB-FROZEN`,
  and every line that served only them (§4.1, S5) leave in one commit. `scripts/test-priorwork.sh` and
  `tools/vocabcheck/priorwork.py` leave with them (D10). `data/mext-fct-2023/` stays: the std cites its source
  `mextFct2023` 14 times (§3) and the attribution is MEXT's; its README says the file was extracted by
  `tools/fct/extract.py` at the tag `v0.8.0` (`git show v0.8.0:tools/fct/extract.py`) and keeps its Japanese line.
  The one check that read `refuse.csv`, `tools/vocabcheck/vocabcheck.py`'s `--fct` (`:1463`), leaves with the
  vocabulary, so `tools/stdcheck/static.py` (`G-STD-STATIC`) gains it for the std: each `fct(mextFct2023, food: "N")`
  of the std names a row of `refuse.csv` (S61); otherwise the folder would have no reader.
  `spec/README.md` is rewritten for `spec/coverage` and `spec/sources`, which stay. The pin `openpyxl`
  (`toolchain.txt`, `.github/workflows/ci.yml`'s five installs, `scripts/check-tools.sh`) leaves: nothing else imports
  it (§3); these are the "necessary lines" of D5 in plan A's folders. The overview's language exception that names
  `spec/vocab/sources.yaml` loses that name, and the agent files are generated again. (Decided by the owner's Q9,
  2026-12-17; the details by recommendation: a pin no goal needs is a dead line (G7), and `data/` is outside Q9.)

### D7. The template of `ozen init` [decided]

- **Decision:** `reference/agents-template.md` moves to `cli/agents-template.md` with `git mv`; `cli/CMakeLists.txt`,
  the comment written by `cli/src/embed-template.cmake`, `scripts/build-configs.sh`, `tests/cli/init-rebuild.sh`,
  `scripts/test-build-configs.sh`, `scripts/test-compare-outputs.sh` and the names of `rules_docs.py structure`
  follow. `scripts/build-plain.sh REV DIR` takes the template from whichever of the two paths the commit `REV` holds,
  so that `G-DX-SAME`, plan A's comparisons and every later plan can build a commit before the move; a self-test case
  builds a commit of each kind. (Decided by Q9 and by recommendation, 2026-12-17: `build-plain.sh` archives a fixed
  list of paths (`scripts/build-plain.sh:23`), so the move would break every comparison against a range start before
  it.)

### D8. One list of retired codes [decided]

- **Decision:** `core/src/diag_retired.def` is the one list; `core/tests/diag-retired.txt` leaves. Each reader of the
  text file reads the codes of `OZNI_DIAG_RETIRED(...)` from the `.def` instead: `scripts/check-diag-registry.sh`,
  `scripts/rules_core.py diag-registry` (whose comparison of the two lists leaves), `scripts/rules_docs.py reference`
  and `estimates-docs`, and `tools/refgen/refgen.py` (its header names its sources). `scripts/separation-rules.txt`'s
  note that the `.def` repeats the text file goes. (Decided by Q9 and by recommendation, 2026-12-17: the `.def` is the
  one the compiler includes (`core/src/diag.c:63`), so making it the source needs no generator in CMake,
  `build-configs.sh` and `build-plain.sh`; the readers are Python and parse a macro line as they parse
  `diag_codes.def`.)

### D9. The rule of the estimates' names [decided]

- **Decision:** the paragraph of `estimates/README.md` that repeats `reference/estimates.md`'s rule of where the
  package's names are seen (`estimates/README.md:26`–`:35` against `reference/estimates.md:87`–`:101`) becomes one
  sentence that links to `reference/estimates.md#the-data`; the README keeps the package's files, its version and
  where its values come from. The lint of D16 wants no diagnostic code in `estimates/README.md`. (Decided by Q9,
  2026-12-17.)

### D10. The prior work [decided]

- **Decision:** the prior work is one document, `docs/prior-work.md`: the concept's §11 (the comparison, what seems
  new, the cautions, the references) and the mapping table of `spec/notes/prior-work.md`, its "Basis" column pointing
  to sections of `reference/` instead of the concept's numbers, and its "No counterpart" rows kept as candidates. The
  YAML `spec/notes/prior-work-elements.yaml` leaves with `spec/notes/` (its page numbers stay readable at `v0.8.0`);
  the concept keeps one paragraph on what is new and links there. (Decided by the owner, as recommended, 2026-12-17.)
- Reason: `spec/notes/prior-work.md` (121 lines: the elements of four papers' models and Ozen's counterpart, citing
  sections of the concept) and `prior-work-elements.yaml` (534 lines, checked only by `tools/vocabcheck/priorwork.py`,
  which D6 removes) cover the concept's §11; the prior work is the reason the language exists, but it is 40 lines of
  the concept and 655 of notes; one document under `docs/` is found where the design is, and the concept stays near
  300 lines.
- Not taken: the concept's §11 kept as it is and `spec/notes/` removed whole (the "No counterpart" candidates lost
  from the tree); `spec/notes/` kept with its YAML, unchecked once `priorwork.py` leaves (two places, U3).

### D11. The std's unused definitions [decided]

- **Decision:** `ingredient ChocolateSauce` (`stdlib/prelude.ozen:630`) and `property beforeMelts` (`:927`) leave the
  std, with their phrases (`ingredient-chocolate-sauce`, `property-before-melts` of both phrase files), the row of
  `stdlib/README.md:36`'s table, the entry of the coverage list (`spec/coverage/concept-lists.yaml:114`), the name in
  `reference/language.md:2009`, and the fixture of `scripts/test-stdcheck.sh:37`, `:277`, which takes another
  ingredient. A recipe that names either now gets what any unknown name gets (S19). (Decided by the owner's Q9,
  2026-12-17: nothing in the std, the core, the samples or the tests uses them (registry `std.tsv`, §3).)

### D12. `@group` on an ingredient line [decided]

- **Decision:** `@group` keeps one target, `let`; `ON_INGREDIENT` leaves its row of `core/src/annotations.def:29`, so
  `@group` on an ingredient line is `TYP017 annotationTarget`, the error every annotation on a target it does not take
  gets. `reference/language.md:1986` names `let` only. The goldens that wrote `@group` on an ingredient line to test
  something else (`decl/recipe`, `defs/annotation-targets`, `record/continuation`, `record/continuation-ast`,
  `record/continuation-one-line`) write `@warn(vagueAmount)` there, which every target takes, so that each keeps what
  it pins; a new golden pins the error (S22). (Decided by the owner's Q9, 2026-12-17: it was read and did nothing
  (`reference/language.md:1986`, probe `p07-group` of the findings), which U5 refuses; no plan uses it for the
  shopping list. Plan B1 moves only `TYP017`'s duplicates to `NAM014` (Q2), so `annotationTarget` stays `TYP017`.)

### D13. The estimates' unused data and codes [decided]

- **Decision:** `enum Hardness` and `property nominalCutSize` leave `estimates/prelude.ozen`; the lang items
  `nominalCutSize` and `CutStyle` (which exists only for the keys of `nominalCutSize`) leave
  `core/src/estimate_items.def`; the checks of `core/src/estimate_check.c` that read them (`:304`, `:327`, `:459` and
  `sizes_of`) leave; `EST010 cutSizeValue` and `EST012 cutSizeKey` are retired by the repository's rule: they stay in
  `core/src/diag_codes.def`, join `core/src/diag_retired.def`, keep their names in `core/tests/diag-names.txt` and
  `renderers/lib/names.mjs` and their phrases (to read old outputs), and leave `reference/estimates.md`'s table; the
  phrase `property-nominal-cut-size` leaves. The goldens `estimates/cut-size-*` that pinned the two codes become one
  golden that pins their absence (S27); the goldens that named `Hardness` or `nominalCutSize` as an example of a name
  of the package hidden outside the estimates' places (`decl/enum`, `estimates/names-hidden`,
  `estimates/nominal-name`, `estimates/package-visible`, `estimates/rise-not-heat`, `modules/estimates-import`,
  `bundle/estimates-nominal`) name `riseTime` or `waitLimit` instead and keep their codes (S28). The fake packages of
  `scripts/test-check-estimates-layer.sh`, `test-check-estimates-separate.sh`, `test-check-lang-items.sh`,
  `test-es-oracle.sh` and `test-rules-core.sh` that use the two names take another. (Decided by the owner's Q9,
  2026-12-17: no estimate reads them (`core/src/estimate_items.def:2`, `estimates/README.md:7`–`:14`).)

### D14. What the concept keeps and where its rules go [decided]

- **Decision:** the concept keeps, near 300 lines (at most 400, `G-DX-CONCEPT`): what Ozen is and for whom; the
  settled policies as reasons; the note that the compiler's "compilation" and a cook's are two things; why the
  language has dimension, state and linear types, why the kitchen and the
  conditions are given apart from the recipe and deepen the check, why the steps are a graph scheduled by the core,
  why a dish is a type, why the estimates are outside the language, why the core ends at the IR and the text is the
  renderer's, why one C core runs on each platform, why a recipe from a stranger is safe to check; the prior work
  (D10); the risks. Each part links to the sections of `reference/` or `cli/README.md` that hold its rules. A rule the
  concept holds and the reference does not is written into `reference/language.md` (or `cli/README.md` for the
  command), with an example the gates run where an output shows it; a statement the implementation contradicts is
  dropped and named in §4.8. The license section leaves (the README's table and the license files hold it); the
  check levels and the build commands leave for `cli/README.md` (`docs/concept.md` §5.1, §5.2); the phrases'
  Japanese example leaves with §7.1's rules (the renderer's), so the concept has no Japanese and its line of
  `scripts/japanese-allowed.txt` and `scripts/check-english.sh`'s rule for it (`:66`–`:67`, with its two self-test
  cases) leave; §12's lists stay only in `spec/coverage` (D17); §12's scope and non-goals become two short paragraphs;
  §13 and §14 leave. (Decided by U3 and the owner's Q9, 2026-12-17: the review's inventory finds the rules of
  `§4.1`–`§4.7`, `§5.1`, `§5.2`, `§6.1` (about 1,100 lines) in `reference/language.md`, `cli/README.md` and
  `reference/diagnostics.md`, and none of the concept's 30 blocks run at a gate (findings `d01`, `d02`).)

### D15. Examples in the concept [decided]

- **Decision:** the concept keeps a few examples, each a checked example (`<!-- file: -->`, an `ozen` block,
  `<!-- run: -->` and the `text` of its output), at most one per reason that an output shows: a unit error (dimension
  types), a missing state (state types), a value used twice (linear types), raw pork served (safety), a schedule with
  a kitchen (levels). A row of `G-DOCS-EXAMPLES` runs them (`readme: N examples, 0 mismatches`, with `N` fixed in the
  row). (Decided by the owner, as recommended, 2026-12-17.)
- Reason: the concept explains reasons and is read first; a reader who sees one error the compiler gives believes the
  reason, and a checked example cannot go stale as `import std.units` did (D8-9).
- Not taken: no example, the concept linking to the reference's examples and the lint of D16 refusing any code block
  in it (shorter and nothing to run, but the reasons stand without a demonstration).

### D16. The guard of "rules only in reference" [decided]

- **Decision:** a new lint goal `G-DOCS-ONE-PLACE`, two subcommands of `scripts/rules_docs.py`, no build and no
  network:
  - `one-place-concept`: in `docs/concept.md`, no Markdown table; no indented fence and no `~~~` fence; every fenced
    block opens with a line that is exactly `` ```ozen `` or `` ```text ``, and each `ozen` block (or group of `<!-- file: -->` blocks) is followed by a `text` block before the
    next heading, so `scripts/check-readme-example.sh` runs it; no diagnostic code (`[A-Z]{3}[0-9]{3}`) outside a
    `text` block; in `estimates/README.md`, no diagnostic code (D9). Each part fails on an empty file.
  - `one-place-names`: the reserved words listed in `reference/language.md`'s section of them equal the strings of
    `reserved[]` in `core/src/lex.c`, both ways; each flag of `flag_rows` in `cli/src/main.c` and each value of
    `core/src/emit.def` (with its JSON key) is named in `cli/README.md`; each `--kind` value of `main.c` is named in
    `renderers/README.md`.
  The examples themselves run in the job `checks`, where the build is: a row of `G-DOCS-EXAMPLES` for
  `docs/concept.md` (D15), and `cli/README.md`'s count raised by the examples D18 adds. The check of the concept's
  §4.8 in `scripts/check-tables.py:215`–`:219` (with `scripts/test-check-tables.sh`'s cases `concept-*`) leaves:
  `one-place-concept` refuses any table there. (Decided by recommendation, 2026-12-17: the review asked whether the
  guard can be made; it can, as file reads that take well under a second (S58, within Q12's 10 seconds); running the
  examples needs the build, so that part cannot be a commit-time lint, as R8.4.3's "lint" assumed, and stays in
  `checks` beside the five rows it already has.)

### D17. The coverage lists after the concept's §12 [decided]

- **Decision:** `spec/coverage/concept-lists.yaml` and `std-lists.yaml` become one `spec/coverage/lists.yaml`, and
  `concept-relations.yaml` and `std-relations.yaml` one `spec/coverage/relations.yaml`, each with a comment that it
  lists what the std must define; `G-STD-LISTS`'s rows that read the lists (`ci/goals.tsv:93`–`:95`) read the two files (the first two become one,
  `--unlisted` reads `lists.yaml`), and the merged row fixes its counts (S45), since a dropped value or relation
  passes a row that wants only at least one, and `scripts/test-stdcheck.sh:190` follows. The counts the rows print are the sums
  of START's two rows, less `ChocolateSauce` (D11). (Decided by recommendation, 2026-12-17: the split existed because
  the frozen `tools/vocabcheck` read `concept-lists.yaml` as the vocabulary had it (`spec/coverage/std-lists.yaml:2`–`:3`),
  and D6 removes that reader; the name "concept" would point to a list the concept no longer has.)

### D18. The fixes of the reference and the READMEs [decided]

- **Decision:**
  - **Reserved words**: `reference/language.md` gains a short section listing every reserved word of
    `core/src/lex.c:7`, and says which are reserved because they are removed syntax (`:2042`'s sentence); the lint of
    D16 keeps the two in step.
  - **`level`**: `reference/language.md` says, in one paragraph of its checking section, that `level` names three
    things: the kind of an axis (`axis temp : level`), the depth of a check (level 0, 1 and 2 of `cli/README.md`), and
    never a diagnostic's weight, which is its **severity**; `reference/estimates.md:81` and `:353` say "severity".
  - **`--strict`** (D8-13): the row `strict` of `reference/language.md:1228` says both effects (the group `strict`
    becomes errors, and a judged `possible` info becomes a warning), and a checked example shows that `@deny(strict)`
    and `--deny strict` raise only the group.
  - **The flags** (D8-12's documentation part): `cli/README.md` gains a section on the output flags: `--emit` with each
    value and the JSON key it adds (`schedule` adds `schedules`, `core/src/emit.def:3`), that `--emit` and `--fixes`
    act on `check` only, `--fixes` with an example the gates run, the four `--max-*` limits with their defaults, and
    `--fail-alloc-at` as a hook for tests. It describes the command as it is; plan C changes it with its lint (D16).
  - **The book** (D8-7): `renderers/README.md` says the kinds `ozen render --kind` gives and that
    `renderers/tools/render-all.mjs` also writes a book of all entries.
  - **`NAM020`** (D8-8): `diag-not-callable` is reported by a call of a name that is no action and by `make` of a
    name that is no recipe (`core/src/sema.c:5664`, `:7395`; `tests/golden/silent/make-not-recipe.out`, `args=["peel",
    "action"]`), so its text covers both: "{ $arg1 } is a { $arg2 }: only an action can be called, and only a recipe
    can be made with make", and the Japanese says the same; `reference/diagnostics.md` and `reference/ai-guide.md` are
    generated again.
  (Decided by recommendation, 2026-12-17: each is a document that disagrees with the code, and the code is right.)

### D19. The candidates file [decided]

- **Decision:** `plans/ozen-authoring-support.md` keeps its Japanese text (overview, Language); the stale facts are
  replaced by English text: the count of `diag-*` in §2 (170, §3), §2's references to the concept's sections (to
  `reference/` and `cli/README.md`), and §3's example, which becomes a checked example (`<!-- file: a.ozen -->`,
  `<!-- run: ozen check a.ozen -->`) with `HEAD`'s output (the `water` is now `LIN006 unended`, an error, so there are
  three errors), with §3's list of stumbles corrected where it says otherwise. A new English section, "State at
  0.8.0", has one row for each of C1 to C28 with its state (done, partly done, applies, decided not to make) and its
  evidence, from the findings' table of the candidates, taken again at `HEAD` by P3-3. (Decided by the overview's
  Language rule and the owner's Q13, 2026-12-17.)

### D20. The estimates' version [decided]

- **Decision:** the package `estimates` goes from `0.4.0` to the next minor, `0.5.0`, in this plan: one commit (P4-3)
  after the last `G-DX-SAME` (P4-2) raises `estimates/package.ozen` with the three lines `estimates version=` of
  `reference/estimates.md` and the bundle header of `cli/README.md` (`estimates: "0.4.0"`), as plan 8's P4-3 did.
  `G-DX-EST-VERSION` (§5) holds it as plan 8's `G-LE-EST-VERSION` did: the next minor of START's version, since the
  package's definitions differ (S34). Plan A's `G-REPO-EST-VERSION` (A's D14), once landed, passes through this plan
  (`VERSION` stays the tag's, so no release is prepared) and, at plan B2's commit `Release 0.9.0`, wants the
  estimates' version greater than `v0.8.0`'s, which `0.5.0` is. `0.9.0` (the end of plan B2) carries estimates
  `0.5.0`; plan F's `0.10.0` carries estimates `0.6.0` (the cross-plan decision X1 of the review). (Decided by the
  owner, as recommended, 2026-12-17.)
- Reason: removing `Hardness` and `nominalCutSize` (D13) changes the package's definitions, and its README raises
  the version "whenever a model or a value changes, so that an estimate can be traced to the data that gave it"
  (`estimates/README.md`, Version); the release that first carries the removal then names a version of its own, and
  `G-REPO-EST-VERSION` at `Release 0.9.0` would refuse `0.4.0` with definitions that differ from `v0.8.0`'s. Raising
  it after the last comparison keeps `G-DX-SAME` from listing every output that prints the version (plan 8's D2).
- Not taken: leaving `0.4.0` for plan F's next version to cover (keeps Q7's numbers, but `0.9.0` would carry changed
  definitions under an old version); leaving the removal of the estimates' data and codes to plan F (this plan would
  keep only the documents of D9).

### D21. Accepting the removals in the comparison [decided]

- **Decision:** the lines of §9 for the definitions removed are path lines (`* | debug.definitions | REASON` and the
  other paths that print the std's or the estimates' definitions, or the embedded sources), as plan 8's were; a
  removal leaves later spans of `stdlib/prelude.ozen` and `estimates/prelude.ozen` moved, so no narrower line can name
  what differs (`except` accepts only text the second build adds, `scripts/compare-outputs.py:390`–`:402`). Each such
  line is backed by `G-DX-DEFS`, which compares the two builds' definitions without their file, span and
  annotations and wants them to differ by exactly the removed names. If plan A's refusal of a path line without a
  pattern (findings K8-9) lands before Phase 2, the lines take the form plan A's plan leaves for a change of this kind;
  P2-1 reads it at its start. The rewritten inputs (D12, D13) are exact `CONTEXT | * | REASON` lines. (Decided by
  recommendation, 2026-12-17: a new reason of the tool for removed text would still fail on the moved spans, and a
  plan-time oracle of the definitions states the one change exactly.)

### D22. The end [decided]

- **Decision:** at the end, §9 records the result; the plan's goals leave (none is a row of `ci/goals.tsv`); the
  standing goals of §5.1 stay; the file leaves `plans/` for a line of `plans/README.md` in the form that file has
  then (plan A rewrites its table), and its overview item leaves. (Decided by the overview's Plans rule, 2026-12-17.)

---

## 3. Facts (2026-12-17, at writing; taken again by P0-2 at the range start)

- At writing, `HEAD` was `7afe2769` (plan 8's end, `ozen 0.8.0`, estimates `0.4.0`), with no plan in progress; the
  facts were taken with `scripts/build-core.sh --only core-gcc-release` of `7afe2769` in this plan's worktree.
- **The concept**: `docs/concept.md` has 1,771 lines; its sections by lines: §1–§3 57 (with the license, `:45`–`:56`, and the note on two kinds of compilation, `:57`–`:65`), §4.1 175, §4.2 339, §4.3 58,
  §4.4 135, §4.5 119, §4.6 73, §4.7 104, §4.8 6, §5 111, §6 93, §7 100, §8 32, §9 24, §10 12, §11 53, §12 206, §13 16,
  §14 36, §15 12. It has 177 table lines; 60 fences at the start of a line (one `` ```c ``, 59 bare) and 36 indented ones
  (findings `d02`); `scripts/check-readme-example.sh:30` takes a fence as an example only when the whole line is
  `` ```ozen `` or `` ```text ``, and names 66 distinct diagnostic codes. `scripts/check-readme-example.sh --readme docs/concept.md` prints
  `readme: 0 examples, 0 mismatches` and exits 1. Its import example (`:1006`–`:1008`, `import std.units`,
  `import std.units.{cup, tbsp}`) gives `NAM007 unknownModule ["std.units"]` twice (probe `b.ozen`); its API example
  (`:1398`–`:1401`, `recipe_build(src_utf8, kitchen_utf8, options_utf8)`) is not `core/include/ozen.h:41`–`:43`; it
  says `ozen build --strict` "is the same as `--deny strict`" (`:74`). §12 (`:1502`–`:1707`) holds the lists
  `spec/coverage/concept-lists.yaml` and `concept-relations.yaml` copy; §13 is a roadmap of the first prototype and
  §14 its open questions; §7.1 holds a Japanese phrase example (`:1340`, `:1365`), the reason of
  `scripts/japanese-allowed.txt:27` (`docs/concept.md ja-example`).
- **Who reads the concept**: `CONTRIBUTING.md:57` (a link); `scripts/check-tables.py:215`–`:219` (its §4.8 links to
  `reference/language.md#removed-syntax` and has no table; `scripts/test-check-tables.sh:85`, `:161`–`:162`);
  `scripts/check-english.sh:66`–`:67` (only as `ja-example`; `scripts/test-check-english.sh:77`–`:81`);
  `scripts/rules_docs.py:116` (README may not name it), `:222` (`no-old-forms`), `:303` (`std-check-codes`);
  `spec/notes/prior-work.md` (its "Basis" column); `docs/record-requirements.md:112`;
  `core/tests/severity-examples.txt:1` (a header `example (concept §6.1)`).
- **Names of the concept outside the reference**: of the 105 names of the form `@name`, `--flag` or a code in the
  concept, five are named in no file of `reference/` and not in `cli/README.md`: `--cap-lints` (rustc's, in §11.4),
  `--kit` (said to be absent), `--cooks`, `--kitchen`, `--serve-at` (flags of the command that `cli/README.md` names
  only by their short forms).
- **The examples the gates run** (`scripts/check-readme-example.sh`): `README.md` 1, `cli/README.md` 2,
  `renderers/README.md` 1, `reference/language.md` 44, `reference/estimates.md` 3; the rows of `G-DOCS-EXAMPLES`
  (`ci/goals.tsv:15`–`:19`) are in the job `checks` and need `build/core-gcc-release/ozen`. Every lint row
  (`GATES` `lint`) runs without a build.
- **`--strict`** (D8-13): on `reference/language.md`'s concentration example (`:545`–`:566`), `ozen check` gives the
  `possible` `TYP041` as an info, `--strict` as a warning, and `--deny strict` as an info (probe `soup2.ozen`): the
  option `--strict` sets `set->strict`, which raises a `possible` info (`core/src/levels.c:336`) and denies the group
  (`:338`); `--deny strict` only denies the group. `reference/language.md:1228` names only the group; `:537`, `:697`,
  `:1184` name the raise.
- **Reserved words**: `core/src/lex.c:7`–`:12` lists 34 words; `reference/language.md:2042`–`:2043` names the seven
  that stay reserved as removed syntax; no document lists the 34 (`reservedWord` is `SYN009`).
- **`level`**: the kind of an axis (`reference/language.md:1732`), the depth of a check (`cli/README.md:42`,
  `reference/language.md:1121`), and a diagnostic's weight (`reference/estimates.md:81`, `:353`; `core/src/levels.c`).
- **The flags**: `cli/src/main.c:214`–`:240` (`flag_rows`) has 27 rows; `--help` and `--version` are not among them; `--emit`'s values are the seven of
  `core/src/emit.def` (`schedule` adds the key `schedules`); `cli/README.md` names `--emit` only as `--emit record`
  (`:32`) and no `--max-*`; `reference/language.md:779` is the one example of `--fixes`.
- **The book** (D8-7): `renderers/README.md:4` says the renderer gives "a book of all entries"; the kinds of
  `renderers/lib/render.mjs:12`–`:18` and of `--kind` (`cli/src/main.c:236`) are `recipe`, `schedule`, `shopping`,
  `html`, `settings`; `renderBook` is called only by `renderers/tools/render-all.mjs`.
- **`NAM020`** (D8-8): `phrases/en.ftl:323` and `phrases/ja.ftl:334` say "only actions and macros can"; the text is in
  `reference/diagnostics.md:594`.
- **The frozen vocabulary**: `git ls-files` gives `spec/vocab` 11 files, `spec/schema` 2, `spec/fixtures` 737,
  `spec/samples` 1, `spec/notes` 2, `tools/vocabcheck` 7, `tools/fct` 3, `tools/std-from-vocab` 1. The rows of
  `G-VOCAB-CHECK` (`ci/goals.tsv:106`–`:111`, `checks`), `G-VOCAB-CHECK-FAST` (`:112`–`:117`, `lint2,checks`) and
  `G-VOCAB-FROZEN` (`:118`, `lint`); `scripts/rules_build.py:22`–`:23` (`FROZEN`), `:438`–`:519`;
  `scripts/vocab-frozen.txt` (767 lines). Other lines that name them: `scripts/check-red-first.sh:54`–`:55`, `:82`;
  `scripts/check-spdx.sh:41`–`:43`; `scripts/japanese-allowed.txt:12`, `:14`, `:22`, `:24`;
  `scripts/selftests.txt:7`–`:9`, `:12`; `scripts/selftest-exceptions.txt:22`, `:24`–`:28`;
  `scripts/separation-rules.txt:5`; `scripts/plan-deps-exceptions.txt:13`–`:14`; `scripts/rules_repo.py:132`–`:133`
  and `README.md:58`, `:67`, `:69` (the license table); `spec/README.md`; `spec/coverage/std-lists.yaml:2`–`:3`,
  `std-relations.yaml:2`; `data/mext-fct-2023/README.md:7`; `.rulesync/rules/overview.md:23`; and the self-tests
  `scripts/test-check-red-first.sh`, `test-check-commit-separation.sh`, `test-check-spdx.sh`, `test-priorwork.sh`,
  `test-rules-build.sh`, `test-rules-repo.sh`. `openpyxl` is imported only by `tools/fct/` and named by
  `toolchain.txt:9`, the tools of `G-REPO-SELFTESTS` (`ci/goals.tsv:49`), `.github/workflows/ci.yml:72`, `:220`, `:281`, `:343`, `:398`, `scripts/check-tools.sh`,
  `scripts/rules_build.py` and `scripts/test-rules-build.sh`; `jsonschema` is also used by
  `scripts/check-ir-invariant.py` and stays. `stdlib/` cites `mextFct2023` 14 times; nothing but `tools/fct` reads
  `data/mext-fct-2023/refuse.csv`. `spec/sources/search-log.yaml` names no removed path; two of its searches cover
  `ingredients.ChocolateSauce.props.density` (`:111`, `:391`) and others `property.nominalCutSize` (`:482`, `:509`,
  `:681`–`:683`), which `tools/stdcheck/sources.py` does not refuse.
- **The two ended documents**: `docs/prototype-report.md` (117 lines) is named only by `scripts/rules_docs.py:116`;
  `docs/record-requirements.md` (180 lines) by no tracked file.
- **The template**: `reference/agents-template.md` is read by `cli/CMakeLists.txt:2`, `scripts/build-configs.sh:59`–`:60`,
  `scripts/build-plain.sh:23`, `:59`–`:60` (it archives the path from the commit it builds),
  `scripts/test-compare-outputs.sh:364`, `scripts/test-build-configs.sh:37`, `tests/cli/init-basic.sh:14`,
  `tests/cli/init-rebuild.sh:8`, `:11`, and named by `reference/README.md:13` and `scripts/rules_docs.py:171`.
- **The retired codes**: `core/src/diag_retired.def` and `core/tests/diag-retired.txt` list the same 12 codes;
  the `.def` is included by `core/src/diag.c:63`; the text file is read by `scripts/check-diag-registry.sh:9`,
  `scripts/rules_core.py:96`, `scripts/rules_docs.py:190`, `:316` and `tools/refgen/refgen.py:166`, `:228`;
  `scripts/rules_core.py:107`–`:110` compares the two.
- **The std's unused definitions** (registry `std.tsv`): `ChocolateSauce` (`stdlib/prelude.ozen:630`–`:638`) and
  `beforeMelts` (`:927`) are named by no input of the std, the core, the samples or the tests; they are printed by
  every output of the definitions, named by `phrases/*.ftl` (`en.ftl:151`, `:207`; `ja.ftl:162`, `:218`),
  `stdlib/README.md:36`, `spec/coverage/concept-lists.yaml:114`, `reference/language.md:2009`, `docs/concept.md:841`,
  `scripts/test-stdcheck.sh:37`, `:277` and the frozen files.
- **`@group`**: `core/src/annotations.def:29` takes `ON_LET, ON_INGREDIENT`; on an ingredient line it changes nothing
  (`reference/language.md:1986`). Five inputs write it there (`tests/golden/decl/recipe.ozen:7`,
  `defs/annotation-targets.ozen:39`, `record/continuation.ozen:7`, `record/continuation-ast.ozen:6`,
  `record/continuation-one-line.ozen:4`); `TYP017 annotationTarget` is an error (`core/src/diag_codes.def:80`).
- **The estimates' unused data**: `estimates/prelude.ozen:2`–`:3`; `core/src/estimate_items.def:2`, `:6`;
  `core/src/estimate_check.c:304`, `:327`, `:459`; `EST010` (`diag_codes.def:149`), `EST012` (`:156`); 13 inputs name
  `Hardness` or `nominalCutSize` (`tests/golden/decl/enum.ozen`, `estimates/cut-size-bounds`, `cut-size-keys`,
  `cut-size-not-property`, `cut-size-not-record`, `cut-size-values`, `estimates/names-hidden/main.ozen`, `own.ozen`,
  `estimates/nominal-name`, `estimates/package-visible`, `estimates/rise-not-heat`, `modules/estimates-import`,
  `bundle/estimates-nominal/recipes/soup.ozen`); `reference/estimates.md:26`, `:28`, `:95`, `:144`–`:161`;
  `estimates/README.md:7`–`:14`, `:60`; the phrases `property-nominal-cut-size` (`en.ftl:210`) and
  `diag-cut-size-*` (`:377`, `:383`); `renderers/lib/names.mjs:191`, `:294` and
  `renderers/test/jc-diag-kinds.test.mjs:23` name the two codes, as they name the other retired ones.
- **The estimates' version**: `estimates/package.ozen:3` is `0.4.0`; it is printed by the three lines
  `estimates version=0.4.0 sources=provisional` of `reference/estimates.md` (`:63`, `:220`, `:325`) and the bundle
  header of `cli/README.md` (`:167`, `estimates: "0.4.0"`); `core/src/estimate.c:62` prints it in each code of
  `EST`.
- **The candidates file**: its §2 says `diag-*` are "about 110" (both phrase files have 170, and
  `core/src/diag_codes.def` 170 rows); its §3's example, checked at `HEAD`, gives `info SCH009`, `error LIN006 unended`
  for `water`, `error TYP006`, `error NAM001` and `result error errors=3 warnings=0 infos=1` (probe `a.ozen`), not
  `warning LIN005 unusedValue`; it cites "concept §6.1" and "concept §12".
- **Gates touched**: `scripts/rules_docs.py:13`–`:14` (`DOCS`, which names `spec/README.md`), `G-DOCS-EMPTY-PARENS`
  (`ci/goals.tsv:52`, 10 sources including `spec/README.md`), `G-STD-LISTS` (`:92`–`:95`), `G-CORE-TABLES` (`:10`,
  `tables: 10 tables`), `G-CORE-DIAG-REGISTRY` (`:121`–`:122`), `G-DOCS-ESTIMATES` (`:60`).

- **At the range start** (P0-2, `1a7eebf2`): plan A ended before this plan started (the campaign runs A, then G), so
  D5's rules for a plan A in progress do not apply; plan A changed only the gates, and every fact above outside
  `scripts/`, `ci/`, `.githooks/`, `.github/` and `docs/gates.md` holds. What moved with plan A: the rows of
  `ci/goals.tsv` (found by goal ID; `G-VOCAB-CHECK` now at `:113`–`:118`, `G-VOCAB-CHECK-FAST` at `:119`–`:124`,
  `G-CORE-DIAG-REGISTRY` one row, `rules_core.py diag-registry`, which runs `check-diag-registry.sh` once); every
  subcommand ends `NAME: N items, F failed` and a `want` over a collection takes `of=` (`G-REPO-RULES-COUNT`;
  `vocab-frozen` has `of=len(files)`); `scripts/red-first-exceptions.txt` is empty and a line is
  `SHA cannot fail first because REASON` (40 digits, at least 6 words), and a line naming a commit that adds no
  expectation is dead; a line of every exception list that excuses nothing fails, and `G-REPO-EXCEPTIONS` keeps the
  list of lists (so a removal that makes a line dead removes the line in the same commit); a reason of
  `selftest-exceptions.txt` has at least 3 words; `G-DOCS-EMPTY-PARENS` no longer passes `empty-parens-exceptions.txt`;
  `scripts/compare-outputs.py` refuses a `--changed` line of context `*` whose reason is not `except REGEX:`,
  `info-only CODES:`, `same-diff:` or `mask REGEX:` (so D21's path lines take `same-diff:` or
  `mask REGEX: same-diff:`, and `docs/gates.md` describes them); `G-REPO-EST-VERSION` is a lint
  (`est-version: N items, 0 failed`, the `ok` line saying `no release prepared` while `VERSION` is `v0.8.0`'s);
  `plans/README.md` is one table, which `G-REPO-PLANS-INDEX` holds; the pre-push hook runs the gate `prepush`
  (`G-REPO-NOREPLY`, `G-REPO-NO-THIRD-PARTY`, `G-REPO-PUBLIC`).

- **Found by P1-2.** `tools/__init__.py` served only the removed unit tests and left with them; `check-red-first.sh`
  lost its kinds `fixture` and `vocab-sample`; `vocab-check`'s check of no PDF in the repository is also
  `G-STD-SOURCES`' (`0 pdf in repo`), so no check is lost; `test-rules-build.sh`'s plain `empty-input` case was
  vocab-frozen's, and `rend-tests-empty-input` was renamed `empty-input`. `tools/stdcheck/static.py` checks each `fct`
  food number of the std against `data/mext-fct-2023/refuse.csv` (`fct-unknown`), which `tools/fct` did before.
  `data/mext-fct-2023/README.md` points to `v0.8.0`'s extractor (`--xlsx` is required). `spec/README.md` describes
  `spec/coverage` and `spec/sources` only, until P1-5 adds `docs/prior-work.md`.

- **Found by P1-5.** `G-DOCS-LINKS` (`rules_docs.py links`) reads only the READMEs and `CONTRIBUTING.md` (`DOCS`)
  and cuts a link at `#`, so it checks neither the links inside `docs/` nor any anchor, though §5.1 gives it S17 and
  S47. P3-2, which rewrites the concept and its links, also makes `links` read `docs/*.md` and check each anchor
  against the headings of its target (its case first). The old mapping of `spec/notes/prior-work.md` described
  removed syntax (`parallel { branch }`, the axes `shape` and `prep`, `--serve-at`); `docs/prior-work.md` describes the
  current language, and its rows on the scheduler's ties, longest-path priority and inserted washing point to
  `reference/language.md`'s kitchens until P3-2 carries those rules from the concept's §4.2.

- **Found by P1-3 and P1-4.** The template is `cli/agents-template.md`; the release archive holds it at its top (the
  self-test `test-make-release.sh` `linux-contents` pins it; inside `reference/` it would fail `linux-shared-files`),
  and `cli/README.md`'s paragraph on `ozen init` links it, since `reference/README.md` no longer names it. The readers
  of the retired codes read the `OZNI_DIAG_RETIRED(...)` lines of `core/src/diag_retired.def`; `reference/diagnostics.md`
  differs from START only in its first line (the source's name).

- **Found by P2-1.** Plan A's refusal of a plain line of every context had landed: §9's lines of context `*` take
  `mask REGEX: same-diff:` or `same-diff:`. The std's file has another index (`"file":N`) by context, so the lines mask
  it, and the via spans into `std/prelude.ozen` move up nine lines after `ChocolateSauce`; `render` differs too (1,213
  contexts), `check.emit-signatures` only in `actiondef/duplicate`, `debug.std-check` not at all; `debug definitions`
  prints no span. The new golden ends in an error and prints no definitions, so its seven paths are exact lines.
  `reference/std.md` and `reference/ai-guide.md` list no std ingredient or property, so `refgen` changed neither.
  No gate holds that `reference/language.md` no longer names a removed definition (S21); `G-STD-MIN-DONENESS-TABLE`
  reads `stdlib/README.md` and `G-STD-LISTS` the coverage entries. P3-1's `one-place-names` or the audit P4-1 closes it.

- **Found by P2-2.** `ON_INGREDIENT` out of `annotations.def` alone gives `TYP017` (`defcheck.c`'s `target_of()` and
  `allows()` read the table; `sema.c`'s `group_of()` reads `@group` on statements only), so no core line outside
  §4.10 changed. The five inputs write `@warn(vagueAmount)` instead; `defs/annotation-targets.out` did not change.
  No gate holds S24's row of `reference/language.md` (`reference-names` checks the names, not the targets); with S21's
  row it is left to P3-1's `one-place-names` or the audit P4-1.

- **Found by P2-3 and P2-4.** `CutStyle` out of the estimates' lang items touched no line of
  `lang-items-allow.txt`. `EST010` and `EST012` are retired in a commit after the code (as `LIN003` and `LIN005`
  were): `G-CORE-DIAG-REGISTRY` is a lint, so the goldens that show a live code cannot leave before the code stops
  reporting it, and the `.out` removal cannot share the code's commit (`G-REPO-SEPARATION`). Keeping `CutStyle` in
  `estimate_items.def` broke nothing until `rules_core.py lang-items` also wanted each row of the table read as
  `ITEM_NAME` by a file of `core/src` (added with four cases). The rewritten inputs use `chopSize`
  (`bundle/estimates-nominal`, so the bundle still drops a property the estimates do not read), `evaporationRate`,
  a project's own `riseTime` and `enum Firmness`; `decl/enum`'s rename takes `EST007` out of the same project's
  `decl/menu`, `axis-shape-user` and `recipe` too. `ozni_sema_length` is now called by nothing and
  `ozni_estimate_check_sizes` checks no size; both are in `core/src/sema.c` outside §4.10 and are left to plan D.
  No output prints `NAM020`'s phrase. Plan B1 was written with `EST012` and `nominalCutSize` live; its P0-1 takes
  that again.

- **Found by P3-1.** `--emit` acts on `check --format json` only; `--fixes` on `check` and on the text of the `debug`
  modes that print diagnostics (JSON and SARIF carry fixes always); `ozen build --format sarif` also writes
  `diagnostics.sarif`; `cli/README.md` says so. `one-place-names` (`G-DOCS-ONE-PLACE`) also holds that each `@NAME` of
  `reference/language.md` is a built-in annotation or a declared property (S21) and that the annotation table names no
  target `annotations.def` refuses (S24). Two examples were added (`--deny strict` beside `--strict`), so
  `reference/language.md` has 46. `reference/estimates.md` says severity for a diagnostic's weight everywhere (the
  column and a heading too). `G-DX-KEPT` sees `--serve-at` in START's concept while the concept still names it, so it
  catches a lost flag only after P3-2; `@name` became `@NAME` in the reference, so P3-2 adds `@name` to §4.8 as a
  placeholder, not a name.

- **Found by P3-2.** The concept has 382 lines and six examples (a kitchen's example runs with no kitchen and with
  `-k home`); `reference/language.md` has 62 examples; `G-STD-LISTS` is three rows with fixed counts (296, 20, 56).
  `one-place-concept` also refuses an indented closing fence and a diagnostic code in `estimates/README.md`;
  `links` reads `docs/*.md` and checks each anchor against its target's headings (GitHub's slugs). Two errors of the
  documents were mended on the way: `import jp` with `jp.cup` (it is `NAM007`; the module is `std.units.jp`) and the
  schedule's number in parentheses, an earliest end, not a latest start. Behaviour that disagreed with START's concept
  and stayed as it is (the product does not change here): with `--entry`, `ASM006 firstVariant` names the first
  candidate while `SCH003` chooses the earliest end; `records` says a dish gets no schedule (`SCH012`) while
  `debug schedule` prints one of 0 s; a counter's `workSpots` and a floor's `capacity` do not bind the schedule (the
  reference now says only units count); `cooks` cannot be read in a recipe (`NAM001`). They are in the campaign's
  findings for the plans that own those checks. Naming conventions are not enforced, so they were dropped as no rule.

- **Found by P4-1.** The audit read START's concept in four parts and compared about 375 rules with `reference/`,
  `cli/README.md` and `renderers/README.md`, running each it did not find; about 260 had reached a document. 52 were
  written: 40 in `reference/language.md` with 21 checked examples (83 in all), 6 in `cli/README.md` with 3 (6 in all),
  4 in `renderers/README.md` without examples, since `rules_docs.py`'s `ozen_example` compares every `ozen` block of
  that README with `README.md`'s recipe; four sentences of `reference/language.md` that disagreed with `ozen` were
  matched to it (`-k` and `--options` look in the whole package for a module target, `serve after` is at least
  `TIME`, an entry with `@vessel` is plated, `@allow`/`@warn`/`@deny`/`@expect` take no `package` or `import`). The
  dishwasher's cleanup, the std's vocabulary of equipment (`reference/std.md` is generated) and `unended` through
  `make` were not written. Behaviour that disagreed with START's concept and stays as it is: a menu's `people` does
  not reach a recipe without `servings` (`TYP020`), a held food's tool is taken by another step, a fridge has a
  capacity, a folder `std/` in a package is dropped in silence, a program's `property strict` adds to the std's group
  with no `NAM006`, `finer` is not resolved, `unended` is lost in `make`'s arguments and in `repeat`, a diagnostic in
  `steps` has no `via`, a recipe's serving annotation is not printed, and `render` ignores a bundle's `entry:`; they
  are in the campaign's findings. Three holes of the gates were closed with their cases first: `links` reads
  `reference/*.md`, `one-place-concept` takes a delimiter row without outer pipes as a table and an `ozen` block left
  open at the end as unrun. 24 live codes that START's concept named are shown by no example of the documents (§8).

### 3.1 To confirm at the start of a phase

- P0-2: the facts above at the range start (line numbers, counts), and the form plan A has given by then to
  `scripts/red-first-exceptions.txt` and `scripts/compare-outputs.py`; this section and §4 are corrected where they
  moved.
- P2-1: whether plan A's refusal of a path line without a pattern has landed (D21), and the exact paths whose output
  differs once the two std definitions leave (`signatures` and `render` may not print them), which become §9's lines.
  (`ozen debug std-check` prints one line `result ok ...` and counts no definitions, so it does not change.)
- P2-2: whether `ON_INGREDIENT`'s removal from `annotations.def` alone gives `TYP017` (a table-driven check), or a
  line of the core outside §4.10 must change; if so, §4.10 and `G-DX-SURFACE` are corrected in that task.
- P2-3: whether removing `CutStyle` from the estimates' lang items touches `scripts/lang-items-allow.txt`. (The
  list of diagnostics the definitions print has all 170 codes, the retired ones included, so retiring `EST010` and
  `EST012` does not change it.)
- P4-3: the lines that print the estimates' version (`git grep -n '0\.4\.0' -- ':!plans'`), and whether plan A's
  `G-REPO-EST-VERSION` has landed (it then runs in `G-DX-PUSH`).

---

## 4. Behaviour

### 4.1 Out: the ended documents and the frozen vocabulary (D6)

- **S1** `docs/prototype-report.md` and `docs/record-requirements.md` are not tracked.
- **S2** `spec/vocab`, `spec/schema`, `spec/fixtures`, `spec/samples`, `tools/vocabcheck`, `tools/fct`,
  `tools/std-from-vocab` and `scripts/vocab-frozen.txt` are not tracked.
- **S3** `ci/goals.tsv` has no row of `G-VOCAB-CHECK`, `G-VOCAB-CHECK-FAST` or `G-VOCAB-FROZEN`, and
  `scripts/rules_build.py` has no subcommand `vocab-check`, `vocab-check-fast` or `vocab-frozen`.
- **S4** No tracked file outside `plans/` names a removed path, but `data/mext-fct-2023/README.md` (S6) and
  `scripts/build-plain.sh` with its self-test (S11).
- **S5** Each line that served only the removed files is gone, and each checker that read those lines passes:
  `G-DOCS-ENGLISH` (no dead line of `scripts/japanese-allowed.txt`), `G-REPO-SELFTESTS` and
  `G-REPO-SELFTEST-COVERAGE` (no line of `selftests.txt` or `selftest-exceptions.txt` for a removed checker),
  `G-REPO-SPDX`, `G-REPO-RED-FIRST`, `G-REPO-SEPARATION`, `G-REPO-README-LICENSE` (the README's table without the four
  removed folders), `G-REPO-NO-PLAN-DEPS`, `G-REPO-TOOLS` (no `openpyxl`), and no row of `ci/goals.tsv` needs
  `py:openpyxl` (`scripts/goals.py:209`–`:215` fails a row whose tool is missing, and CI refuses `--skip-missing`).
- **S6** `data/mext-fct-2023/` keeps `refuse.csv` and its README's attribution line, and the README names the
  extractor at the tag `v0.8.0`.
- **S61** Each value `fct(mextFct2023, food: "N")` of the std names a food number that is a row of
  `data/mext-fct-2023/refuse.csv`, and `tools/stdcheck/static.py` reports one that is not (`fct-unknown`).
- **S7** `spec/README.md` describes `spec/coverage` and `spec/sources` and names no removed path.
- **S8** The overview's language exception names no `spec/vocab` path, and the generated agent files equal what
  `scripts/rulesync.sh generate` writes.

### 4.2 Moved and merged (D7 to D10)

- **S9** The template is `cli/agents-template.md`; `reference/` has no `agents-template.md`, and `reference/README.md`
  does not name it.
- **S10** `ozen init` writes an `AGENTS.md` equal to `cli/agents-template.md` with `@VERSION@` replaced
  (`tests/cli/init-basic.sh`), and a change of the template reaches a rebuilt `ozen` (`tests/cli/init-rebuild.sh`).
- **S11** `scripts/build-plain.sh REV DIR` builds a commit whose template is at `reference/agents-template.md` and one
  whose template is at `cli/agents-template.md`, and the two `ozen init` write their own template.
- **S12** `scripts/build-configs.sh` and `cli/CMakeLists.txt` read `cli/agents-template.md`; the four configurations
  build (`G-CORE-BUILD` in CI) and `G-PLAT-WASM`'s build finds it; the release archive still holds the template
  (`scripts/make-release.sh:50` copies `reference/` whole, so the task copies `cli/agents-template.md` beside it).
- **S13** `core/src/diag_retired.def` is the one list of retired codes; `core/tests/diag-retired.txt` is not tracked.
- **S14** A code written only in `diag_retired.def` is retired for `check-diag-registry.sh`, `rules_core.py
  diag-registry`, `rules_docs.py reference`, `rules_docs.py estimates-docs` and `refgen.py`; a code not written there
  is live for each.
- **S15** At P1-4, `reference/diagnostics.md` differs from START's only in its first line (its sources); later it
  differs also by the two entries D13 retires (P2-3) and `NAM020`'s message (P2-4).
- **S16** `estimates/README.md` names no diagnostic code and links `reference/estimates.md#the-data` for where the
  package's names are seen.
- **S17** The prior work is one document, `docs/prior-work.md`, and `spec/notes/` is not tracked (D10); no tracked
  file names a section of the concept by its number in a place the concept no longer has.

### 4.3 Unused definitions (D11 to D13, D18's phrase)

- **S18** `ozen debug definitions` lists no `ChocolateSauce` and no `beforeMelts`.
- **S19** A recipe that writes `ChocolateSauce 100 g` gets `NAM001 undefined ["ChocolateSauce"]`, and a plate that
  writes `@beforeMelts` gets what an unknown annotation gets (`NAM022 unknownAnnotation`).
- **S20** Neither phrase file has `ingredient-chocolate-sauce` or `property-before-melts`, and `G-STD-PHRASES`
  passes.
- **S21** `stdlib/README.md`, `spec/coverage` and `reference/language.md` do not name them, and
  `G-STD-MIN-DONENESS-TABLE` and `G-STD-LISTS` pass.
- **S22** `@group(NAME)` on an ingredient line is `TYP017 annotationTarget`, an error.
- **S23** `@group(NAME)` on a `let` is unchanged: `renderers/test/group-annotation.test.mjs` and
  `tests/golden/ir/group-display-only` pass with their expected outputs unchanged.
- **S24** `reference/language.md`'s row of `@group` names `let` as its only target, and `ozen debug annotations`
  prints `group` with the target `let` only.
- **S25** The five goldens that wrote `@group` on an ingredient line write `@warn(vagueAmount)` there, and their
  expected outputs differ from START's only in the annotation's text and its effect (no `vagueAmount` there).
- **S26** `estimates/prelude.ozen` has no `Hardness` and no `nominalCutSize`; `core/src/estimate_items.def` has no
  `nominalCutSize` and no `CutStyle`; `EST010` and `EST012` are in `core/src/diag_retired.def`.
- **S27** A project's own `property nominalCutSize` with a key that is no cut style and a value that is not a length
  gets no `EST010` and no `EST012`, and a project's own `enum Hardness` is a plain definition with no diagnostic (no
  `EST007`, since the package no longer declares it), with the estimates on and off (golden
  `estimates/cut-size-retired`).
- **S28** The goldens that named `Hardness` or `nominalCutSize` as a name of the package hidden outside the estimates'
  places name `riseTime` or `waitLimit`, and keep the same codes (`NAM001`, `NAM007`) at the same kind of place.
- **S29** `reference/estimates.md` has no row of `EST010` or `EST012` and does not name `Hardness` or
  `nominalCutSize`; `G-DOCS-ESTIMATES` passes.
- **S30** The phrase `property-nominal-cut-size` is gone; `diag-cut-size-value` and `diag-cut-size-key` stay, and
  `renderers/lib/names.mjs` is unchanged.
- **S31** `diag-not-callable` names no macro in either language, and its text holds for both of `NAM020`'s places:
  a call of a name that is no action, and `make` of a name that is no recipe (`args` `["peel", "action"]`).
- **S32** `VERSION` and `stdlib/package.ozen` are START's (`0.8.0`) through the range.
- **S64** `estimates/package.ozen` is START's (`0.4.0`) until P4-3 and then `0.5.0`, the next minor of START's, since
  the package's definitions differ (S34); `reference/estimates.md`'s lines `estimates version=` and `cli/README.md`'s
  bundle header print the same version (D20).
- **S33** Every output that differs between START and `HEAD` is named by a `- Changed output:` line of §9, and no
  line is stale.
- **S34** The definitions of START's build and `HEAD`'s, without `file`, `span` and `annotations`, differ by exactly
  `ChocolateSauce`, `beforeMelts`, `Hardness` and `nominalCutSize`, each present at START only.

### 4.4 The concept (D14, D15, D17)

- **S35** `docs/concept.md` has at most 400 lines.
- **S36** It has no Markdown table: no line that starts with a pipe and no delimiter row, with or without outer pipes.
- **S37** It names no diagnostic code outside a `text` block.
- **S38** Every fenced block in it opens with a line that is exactly `` ```ozen `` or `` ```text `` (no indented fence,
  no `~~~`), and each `ozen` group is followed by a `text` block before the next heading.
- **S39** `scripts/check-readme-example.sh --readme docs/concept.md` runs its examples with 0 mismatches, and a row of
  `G-DOCS-EXAMPLES` names their count (D15).
- **S40** It has no section of a roadmap, open questions or the first prototype's scope (no heading
  `Development roadmap`, `Open questions`, `Scope`).
- **S41** It has none of the stale statements: `import std.units` alone or with `{`, `recipe_build(`,
  `recipe_free_string`, "same as `--deny strict`".
- **S42** Each name of the form `@name`, `--flag` or a diagnostic code in START's concept is named in a file of
  `reference/`, in `cli/README.md` or in `HEAD`'s concept, or is a dropped name of §4.8.
- **S43** Each rule of START's concept that `reference/` and `cli/README.md` did not hold is written there; where an
  output shows it, with an example the gates run (P4-1 wrote 52, §3).
- **S62** §4.11 maps each of START's concept sections `§4.1`–`§4.7`, `§5.1`, `§5.2`, `§6.1` to sections of `reference/`
  or `cli/README.md` whose headings exist.
- **S63** The concept's `text` blocks show `TYP001` (a unit error), `TYP006` (a missing
  state), `LIN001` (a value used twice) and `SAF001` (raw meat served), and one of its runs gives `-k`.
- **S44** `scripts/check-tables.py` reads no `docs/concept.md`, and `G-CORE-TABLES` passes with `tables: 10 tables`.
- **S45** `spec/coverage` holds `lists.yaml` and `relations.yaml` only; `G-STD-LISTS` reads them, and its counts are
  START's sums less `ChocolateSauce`.
- **S46** `scripts/japanese-allowed.txt` has no line for `docs/concept.md`, and `scripts/check-english.sh` has no rule
  for it.
- **S47** Every link of the READMEs, `CONTRIBUTING.md`, `docs/*.md` and `reference/*.md` reaches a tracked file and its
  anchor a heading of it (`G-DOCS-LINKS`), and `CONTRIBUTING.md` links each file of `docs/`.

### 4.5 The reference and the READMEs (D18)

- **S48** `reference/language.md` lists the reserved words, and the list equals `core/src/lex.c`'s `reserved[]` both
  ways.
- **S49** `reference/language.md` says the two meanings of `level` (a kind of axis, the depth of a check) and that a
  diagnostic's weight is its severity, not a level; `reference/estimates.md` calls it severity.
- **S50** The row `strict` of `reference/language.md`'s options says both effects (for `--strict` and for
  `strict: on` of an options block, which raises a `possible` `TYP041` to a warning too), and a checked example shows
  `--deny strict` leaving a `possible` `TYP041` an info where `--strict` makes it a warning.
- **S51** `cli/README.md` names each flag of `flag_rows` and each value of `core/src/emit.def` with its JSON key.
- **S52** `cli/README.md` has a checked example of `--fixes`, and `G-DOCS-EXAMPLES`'s row for it names 3 examples.
- **S53** `renderers/README.md` names each `--kind` value, and says the book is written by
  `renderers/tools/render-all.mjs`, not by `ozen render`.

### 4.6 The candidates file (D19)

- **S54** The example of its §3 is a checked example, and `scripts/check-readme-example.sh --readme
  plans/ozen-authoring-support.md` prints `readme: 1 examples, 0 mismatches`.
- **S55** Its section "State at 0.8.0" has exactly one row for each of `C1` to `C28`, whose second cell is one of
  `done`, `partly done`, `applies`, `decided not to make`.
- **S56** It names no section of the concept by its number (no `concept §N`), and the one line that counts the
  phrases of diagnostics writes `` `diag-*` `` before the count, which is the count of `^diag-` lines of
  `phrases/en.ftl`.

### 4.7 Gates and process (D3, D5, D16)

- **S57** `G-DOCS-ONE-PLACE` is a lint goal of two rows; each subcommand fails on the self-test case of each of its
  rules (`scripts/test-rules-docs.sh`).
- **S58** `scripts/goals.sh G-DOCS-ONE-PLACE` takes less than 1 second.
- **S59** The folders neither this plan nor plan A touches do not change (of `renderers/`, only `renderers/README.md`
  changes), and in `core/` only the files of §4.10.
- **S60** No commit message of the range and no line it adds outside `plans/` holds a personal path.

### 4.8 Dropped names of the concept

The names S42 accepts as dropped, each with its reason (P3-2 adds a name it drops):

- Dropped name: `--cap-lints` — rustc's flag, cited by §11.4 as prior art of the diagnostics; it stays in the prior
  work (D10).
- Dropped name: `--kit` — the concept said Ozen has no such flag; `cli/README.md` now names it as a long option
  that may not be shortened (`--kit` exits 2), so the name is kept there too.
- Dropped name: `@name` — START's concept wrote `@name` or `@name(args)` as the form of an annotation, a
  placeholder and not an annotation; the reference writes the placeholder `@NAME`.

### 4.9 The changed outputs (predicted; §9 holds the lines)

- Phase 1: none (D4).
- P2-1: the paths that print the std's definitions or its source: `debug.definitions`, `check.emit-definitions`,
  `check.emit-all`, `check.mask-bindings`, `check.mask-bindings-types`, `check.mask-golden-json`,
  `debug.embedded-std`, `render` if the renderer's input moves its
  output, and each command a golden writes that prints them (`as-written: debug definitions`, `as-written: check
  --format json --emit definitions`); a diagnostic that points into `stdlib/prelude.ozen` after `:630`
  (`actiondef/duplicate`'s `std/prelude.ozen:791`) moves by nine lines. The new golden of S19.
- P2-2: `debug.annotations` (S24); the five inputs of S25 and the new golden of S22, by context.
- P2-3: the same paths as P2-1 for the estimates' definitions and `debug.embedded-estimates`; the 13 inputs of S27
  and S28, by context (the `cut-size-*` goldens removed are `removed` unless a line names them as a context).
- P2-4: the outputs of `render` that print `NAM020`'s phrase, if any input renders one.
- Phase 3: none: it changes documents, the coverage lists and gate scripts.
- P4-3: every output that prints the estimates' version (`estimates version=`, the bundle's `estimates:`); it comes
  after the last `G-DX-SAME` (P4-2), so §9 has no line for it (D20, as plan 8's P4-3).

### 4.10 Where the changes go

| Part | Files |
| --- | --- |
| Out (D6) | the removed paths of S1, S2; `ci/goals.tsv` (the rows of the three goals, and `py:openpyxl` of `G-REPO-SELFTESTS`' tools, `:49`); `README.md:58`, `stdlib/README.md:44`–`:46`, `data/mext-fct-2023/README.md:6` and `scripts/rules_build.py:2`, which name "the vocabulary table"; `scripts/rules_build.py`, `scripts/test-rules-build.sh`; `scripts/check-red-first.sh`, `scripts/test-check-red-first.sh`; `scripts/check-spdx.sh`, `scripts/test-check-spdx.sh`; `scripts/japanese-allowed.txt`; `scripts/selftests.txt`, `scripts/selftest-exceptions.txt`; `scripts/separation-rules.txt`, `scripts/test-check-commit-separation.sh`; `scripts/plan-deps-exceptions.txt`; `scripts/rules_repo.py`, `scripts/test-rules-repo.sh`; `scripts/check-tools.sh`; `scripts/test-priorwork.sh`; `toolchain.txt`; `.github/workflows/ci.yml` (the five `pip install` lines); `README.md`; `spec/README.md`; `spec/coverage/std-lists.yaml`, `std-relations.yaml` (comments); `data/mext-fct-2023/README.md`; `tools/stdcheck/static.py`, `scripts/test-stdcheck.sh` and `G-STD-STATIC`'s row (S61); `scripts/rules_docs.py:116`; `.rulesync/rules/overview.md` and the generated agent files |
| The template (D7) | `cli/agents-template.md`; `cli/CMakeLists.txt`; `cli/src/embed-template.cmake` (its comment); `scripts/build-configs.sh`, `scripts/test-build-configs.sh`; `scripts/build-plain.sh` and its self-test; `scripts/test-compare-outputs.sh:364`; `tests/cli/init-basic.sh`, `tests/cli/init-rebuild.sh`; `reference/README.md`; `scripts/rules_docs.py` (`structure`); `scripts/selftests.txt` (the new self-test, and the line of `scripts/build-plain.sh`); `scripts/make-release.sh` (S12) |
| Retired codes (D8, D13) | `core/tests/diag-retired.txt` (removed); `core/src/diag_retired.def`; `scripts/check-diag-registry.sh`, `scripts/test-check-diag-registry.sh` (its retired lists written as `.def` lines, `:17`, `:67`–`:78`); `scripts/test-refgen.sh` (`:38`, `:81`); `scripts/rules_core.py`, `scripts/test-rules-core.sh`; `scripts/rules_docs.py` (`reference`, `estimates-docs`), `scripts/test-rules-docs.sh`; `tools/refgen/refgen.py`; `scripts/separation-rules.txt`; `reference/diagnostics.md` |
| The std (D11) | `stdlib/prelude.ozen`, `stdlib/README.md`, `phrases/en.ftl`, `phrases/ja.ftl`, `spec/coverage`, `reference/language.md` (`:2009`), `scripts/test-stdcheck.sh`, the goldens that print definitions, a new golden in `tests/golden/names/` |
| `@group` (D12) | `core/src/annotations.def`; `reference/language.md` (`:1986`); the five inputs and their expected outputs; a new golden in `tests/golden/defs/` |
| The estimates (D13) | `estimates/prelude.ozen`, `estimates/README.md`; `core/src/estimate_items.def`, `core/src/estimate_check.c`, `core/src/diag_retired.def`; `phrases/en.ftl`, `phrases/ja.ftl` (`property-nominal-cut-size`); `reference/estimates.md`; the 13 inputs and their expected outputs; `scripts/rules_core.py` (the `estimates-separate` rule's names) and the self-tests D13 names; `scripts/red-first-exceptions.txt` |
| The concept (D14 to D17) | `docs/concept.md`; `docs/prior-work.md` (D10); `spec/notes/` (D10); `reference/language.md`, `reference/estimates.md`, `cli/README.md` (the rules carried); `reference/ai-guide.md`, `reference/std.md`, `reference/diagnostics.md` (generated); `spec/coverage/lists.yaml`, `relations.yaml`; `ci/goals.tsv` (`G-STD-LISTS`, `G-DOCS-EXAMPLES`, `G-DOCS-ONE-PLACE`); `scripts/test-stdcheck.sh:190`; `scripts/check-tables.py`, `scripts/test-check-tables.sh`; `scripts/check-english.sh`, `scripts/test-check-english.sh`, `scripts/japanese-allowed.txt`; `scripts/rules_docs.py`, `scripts/test-rules-docs.sh`; `CONTRIBUTING.md` |
| The fixes (D18) | `reference/language.md`, `reference/estimates.md`, `cli/README.md`, `renderers/README.md`, `phrases/en.ftl`, `phrases/ja.ftl` (`diag-not-callable`) |
| The candidates (D19) | `plans/ozen-authoring-support.md` |
| The estimates' version (D20) | `estimates/package.ozen`, `reference/estimates.md` (the three lines `estimates version=`), `cli/README.md` (the bundle header) |

`core/` changes only in `core/src/annotations.def`, `core/src/estimate_items.def`, `core/src/estimate_check.c`,
`core/src/diag_retired.def`, `core/tests/diag-retired.txt` (removed) and the header of
`core/tests/severity-examples.txt`, which cites "concept §6.1".

### 4.11 The concept map

P3-2 writes here one line for each section of START's concept that held rules (`§4.1` to `§4.7`, `§5.1`, `§5.2`,
`§6.1`): `- Moved: §N → PATH#ANCHOR[, PATH#ANCHOR...]`, naming the sections of `reference/` or `cli/README.md` that hold
its rules after the plan. `G-DX-MAP` wants a line for each of the ten sections and each anchor to be a heading of its
file (S62).

- Moved: §4.1 → `reference/language.md#steps-and-states`, `reference/language.md#ending-values`, `reference/language.md#serving-safely`, `reference/language.md#result-types`, `reference/language.md#definitions`
- Moved: §4.2 → `reference/language.md#kitchens-and-schedules`, `reference/language.md#planning-the-schedule`, `reference/language.md#capacities`, `reference/language.md#options-and-diners`
- Moved: §4.3 → `reference/language.md#defining-actions`, `reference/language.md#definitions`, `reference/language.md#conditions-and-repeats`, `reference/language.md#built-in-functions`, `cli/README.md#output-flags`
- Moved: §4.4 → `reference/language.md#quick-syntax`, `reference/language.md#statements-and-calls`, `reference/language.md#recipes-and-ingredients`, `reference/language.md#reserved-words`
- Moved: §4.5 → `reference/language.md#menus-and-serving`, `reference/language.md#result-types`, `reference/language.md#dishes`
- Moved: §4.6 → `reference/language.md#files-packages-and-imports`, `reference/language.md#checking`
- Moved: §4.7 → `reference/language.md#files-packages-and-imports`, `cli/README.md#bundles`
- Moved: §5.1 → `cli/README.md#check-levels`, `reference/language.md#checking`, `reference/language.md#options-and-diners`
- Moved: §5.2 → `cli/README.md#commands`, `cli/README.md#check-levels`, `cli/README.md#output-flags`
- Moved: §6.1 → `reference/language.md#annotations`, `reference/language.md#options-and-diners`, `reference/language.md#checking`

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates of
§6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-DX-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-DX-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those §9 records |
| `G-DX-CI` | the fourth block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-DX-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale`, and no line `removed:`, `stale:`, `changed:`, `path table` or `entries` (S33); `K` is 0 before Phase 2 |
| `G-DX-DEFS` | the first block below | `defs: ok` (S18, S26, S34); before P2-1, a line that begins `defs: 0 removed, 0 added, 0 changed` |
| `G-DX-SURFACE` | the second block below | `surface: 0 0` (S59) |
| `G-DX-GONE` | the third block below | `gone: 0 0` (S1–S4, S9, S13) |
| `G-DX-KEPT` | the third block below | `kept: N names, 0 lost` (S42) |
| `G-DX-MAP` | the third block below | `map: 10 sections, 0 missing, 0 bad anchors` (S62); from P3-2 on |
| `G-DX-CONCEPT` | the third block below | `concept: ok` (S35, S40, S41, S63) |
| `G-DX-CANDIDATES` | the third block below | `candidates: 28 rows, 0 sections, ok` and `readme: 1 examples, 0 mismatches` (S54–S56) |
| `G-DX-PUBLIC` | the fourth block below | `public: 0 0` (S60) |
| `G-DX-EST-VERSION` | the fifth block below | `est-version: ok` (S64); from P4-3 on (before it, `est-version: 0.4.0, want 0.5.0` once P2-3 is in) |

```bash
DX=plans/ozen-docs-one-place.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DX")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-DX-SAME (S33): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$DX" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare|changed|path table|entries)'

# G-DX-DEFS (S34): the definitions without file, span and annotations differ by exactly the four removed names
for b in base new; do (cd "$w" && "$w/$b/ozen" debug definitions) > "$w/$b.json"; done
python3 -B -c 'import json, sys
def keep(v):
    if isinstance(v, dict):
        return {k: keep(x) for k, x in v.items() if k not in ("annotations", "file", "span")}
    return [keep(x) for x in v] if isinstance(v, list) else v
def load(p):
    return {(d["kind"], d["module"], d["name"]): json.dumps(keep(d), sort_keys=True)
            for d in json.load(open(p))["definitions"]}
a, b = load(sys.argv[1]), load(sys.argv[2])
gone = sorted(k[2] for k in a if k not in b)
new = sorted(k[2] for k in b if k not in a)
changed = sorted(k[2] for k in a if k in b and a[k] != b[k])
want = ["ChocolateSauce", "Hardness", "beforeMelts", "nominalCutSize"]
if gone == want and not new and not changed:
    print("defs: ok")
else:
    print("defs: %d removed, %d added, %d changed: %s %s %s" % (len(gone), len(new), len(changed), gone, new, changed))
' "$w/base.json" "$w/new.json"
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
# G-DX-SURFACE (S59): the folders neither this plan nor plan A touches, and core/ outside §4.10's files
DX=plans/ozen-docs-one-place.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DX")
a=$(git diff --name-only "$START" HEAD -- cli/src ':!cli/src/embed-template.cmake' renderers ':!renderers/README.md' bindings schemas \
  samples site stdlib/sources.ozen estimates/ingredients.ozen estimates/sources.ozen tests/props | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/src/annotations.def' ':!core/src/estimate_items.def' \
  ':!core/src/estimate_check.c' ':!core/src/diag_retired.def' ':!core/tests/diag-retired.txt' \
  ':!core/tests/severity-examples.txt' | wc -l)
echo "surface: $a $b"
```

```bash
# G-DX-GONE, G-DX-KEPT, G-DX-MAP, G-DX-CONCEPT, G-DX-CANDIDATES
DX=plans/ozen-docs-one-place.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DX")
# G-DX-GONE (S1-S4, S9, S13): the removed paths are not tracked, and no tracked file outside plans/ names one
g1=$(git ls-files docs/prototype-report.md docs/record-requirements.md spec/vocab spec/schema spec/fixtures \
  spec/samples tools/vocabcheck tools/fct tools/std-from-vocab scripts/vocab-frozen.txt \
  scripts/test-priorwork.sh reference/agents-template.md core/tests/diag-retired.txt | wc -l)
g2=$(git grep -lE 'prototype-report|record-requirements|spec/(vocab|schema|fixtures|samples)|tools/(vocabcheck|fct|std-from-vocab)|vocab-frozen|vocab-check|G-VOCAB-|priorwork|openpyxl|vocabulary table|reference/agents-template|diag-retired\.txt' \
  -- ':!plans' ':!scripts/build-plain.sh' ':!scripts/test-build-plain.sh' ':!data/mext-fct-2023/README.md' | wc -l)
echo "gone: $g1 $g2"
# G-DX-KEPT (S42): each @name, --flag and code of START's concept is in reference/, cli/README.md, the concept, or §4.8
git show "$START:docs/concept.md" | python3 -B -c 'import glob, re, sys
old = sys.stdin.read()
pat = r"(?<![\w@-])(@[a-z][A-Za-z]*|--[a-z][a-z-]*[a-z]|[A-Z]{3}[0-9]{3})\b"
names = sorted(set(re.findall(pat, old)))
text = "".join(open(f, encoding="utf-8").read() for f in sorted(glob.glob("reference/*.md")) + ["cli/README.md", "docs/concept.md"])
dropped = set(re.findall(r"^- Dropped name: `([^`]+)` — ", open(sys.argv[1], encoding="utf-8").read(), re.M))
lost = [n for n in names if n not in dropped and not re.search(r"(?<![\w@-])" + re.escape(n) + r"\b", text)]
print("kept: %d names, %d lost%s" % (len(names), len(lost), (": " + " ".join(lost)) if lost else ""))' "$DX"
# G-DX-MAP (S62): each START section that held rules is mapped to headings that exist
python3 -B -c 'import re, sys
t = open(sys.argv[1], encoding="utf-8").read()
want = ["4.1", "4.2", "4.3", "4.4", "4.5", "4.6", "4.7", "5.1", "5.2", "6.1"]
moved = dict(re.findall(r"^- Moved: §([0-9.]+) → (.+)$", t, re.M))
def slug(h):
    return re.sub(r"[^a-z0-9 -]", "", h.strip().lower()).replace(" ", "-")
bad = 0
for s, dests in moved.items():
    for d in [x.strip().strip("`") for x in dests.split(",")]:
        path, _, anchor = d.partition("#")
        try:
            heads = [slug(l.lstrip("#")) for l in open(path, encoding="utf-8") if l.startswith("#")]
        except OSError:
            heads = []
        bad += anchor not in heads
print("map: %d sections, %d missing, %d bad anchors" % (len(want), len([s for s in want if s not in moved]), bad))' "$DX"
# G-DX-CONCEPT (S35, S40, S41, S63): the concept's size, no roadmap, no stale statement, the examples' codes
c=docs/concept.md
n=$(wc -l < "$c")
h=$(grep -cE '^#+ .*(Development roadmap|Open questions)|^#+ ([0-9.]+ )?Scope$' "$c")
s=$(grep -cE 'import std\.units( |\.\{|$)|recipe_build\(|recipe_free_string|same as `--deny strict`' "$c")
e=0; for k in TYP001 TYP006 LIN001 SAF001; do grep -q "^[a-z]* $k " "$c" || e=$((e + 1)); done  # D15
[ "$n" -le 400 ] && [ "$h" -eq 0 ] && [ "$s" -eq 0 ] && [ "$e" -eq 0 ] && echo "concept: ok" ||
  echo "concept: $n lines, $h headings, $s stale, $e codes missing"
# G-DX-CANDIDATES (S54-S56): the state table, no concept section by number, the count of diag-*, the example runs
f=plans/ozen-authoring-support.md
python3 -B -c 'import re, sys
t = open(sys.argv[1], encoding="utf-8").read()
part = t.split("## State at 0.8.0", 1)[1] if "## State at 0.8.0" in t else ""
part = part.split("\n## ", 1)[0]
rows = re.findall(r"^\| (C[0-9]+) \|", part, re.M)
states = re.findall(r"^\| C[0-9]+ \| ([^|]+?) \|", part, re.M)
words = sum(s not in ("done", "partly done", "applies", "decided not to make") for s in states)
want = ["C%d" % i for i in range(1, 29)]
sections = len(re.findall(r"concept §[0-9]", t))
n = sum(1 for l in open("phrases/en.ftl", encoding="utf-8") if l.startswith("diag-"))
count = str(n) in re.findall(r"`diag-\*`[^|\n]*?([0-9]+)", t)
print("candidates: %d rows, %d sections, %s" % (len(rows), sections, "ok" if sorted(rows, key=lambda c: int(c[1:])) == want and count and not words else "rows, states or count wrong"))' "$f"
scripts/check-readme-example.sh --readme "$f" --ozen build/core-gcc-release/ozen
```

```bash
# G-DX-CI, G-DX-PUBLIC
DX=plans/ozen-docs-one-place.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DX")
# G-DX-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
r=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json databaseId -q '.[0].databaseId')
[ -n "$r" ] && gh run watch "$r" >/dev/null 2>&1
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-DX-PUBLIC (S60): no personal path in a commit message or in a line the range adds outside plans/
p1=$(git log "$START..HEAD" --format=%B | grep -cE '/hom[e]/|ipsj[8]9')
p2=$(git diff "$START" HEAD -- ':!plans' | grep '^+' | grep -cE '/hom[e]/|ipsj[8]9')
echo "public: $p1 $p2"
```

```bash
# G-DX-EST-VERSION (S64): the package's version is the next minor of START's when its definitions differ, else START's
DX=plans/ozen-docs-one-place.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$DX")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
for b in base new; do (cd "$w" && "$w/$b/ozen" debug definitions) | python3 -B -c 'import json, sys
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

`G-DX-SAME` runs the range start's build with `HEAD`'s `scripts/build-plain.sh`, which builds a commit before the
template moved (S11); without S11 the first block fails at its first line. `G-DX-DEFS` reads both kinds of
definitions, the std's and the estimates' (`debug definitions` prints both). `G-DX-GONE` leaves out
`scripts/build-plain.sh` and its self-test, which name the template's old path to build an old commit (D7);
`data/mext-fct-2023/README.md`, which names the extractor at the tag `v0.8.0` (S6), is left out too. `G-DX-CANDIDATES` reads
the candidates file, which is a document of the repository and not this plan. `G-DX-EST-VERSION` is plan 8's
`G-LE-EST-VERSION` with this plan's `START`: it compares the package's definitions without their `source`
declarations and annotations, which D13 makes differ, so it wants `0.5.0`; plan A's `G-REPO-EST-VERSION` holds the
same version at plan B2's release commit (D20). Before P0-2 records the range start, the blocks have no `START` and
are not run.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-DOCS-ONE-PLACE` (new) | `lint` | S36–S38, S16, S48, S51, S53: `rules_docs.py one-place-concept` and `one-place-names` (P3-1, P3-2) |
| `G-DOCS-EXAMPLES` | `checks` | S39: a row for `docs/concept.md` (D15); S50: `reference/language.md`'s new example; S52: `cli/README.md` at 6 (after P4-1) |
| `G-DOCS-STRUCTURE` | `lint` | S9: the names of `reference/` without `agents-template.md` |
| `G-DOCS-REFERENCE` | `checks` | S13–S15, S31: the reference generated from the one list of retired codes and the new phrase |
| `G-DOCS-ESTIMATES` | `lint` | S29: no row of `EST010` or `EST012`; the properties without `nominalCutSize` |
| `G-DOCS-ENGLISH` | `lint` | S5, S46: no dead line of `scripts/japanese-allowed.txt` |
| `G-DOCS-LINKS` | `lint` | S17, S47: the links of the READMEs, `docs/` and `reference/`, with their anchors |
| `G-DOCS-EMPTY-PARENS` | `lint` | S7: `spec/README.md` stays one of its 10 sources |
| `G-CORE-TABLES` | `lint` | S44: without the concept's §4.8 |
| `G-CORE-DIAG-REGISTRY` | `lint` | S13, S14, S26: the one list; `EST010`, `EST012` retired and shown by no golden |
| `G-CORE-GOLDEN` | `linux` | S19, S22, S25, S27, S28: the new and rewritten goldens |
| `G-CLI-TESTS` | `linux` | S10: `tests/cli/init-basic.sh`, `init-rebuild.sh` |
| `G-CORE-LANG-ITEMS`, `G-CORE-ESTIMATES-SEPARATE` | `lint` | S26: no `nominalCutSize`, no `CutStyle` |
| `G-STD-LISTS` | `checks` | S45: two files, START's sums less `ChocolateSauce` |
| `G-STD-PHRASES`; `G-STD-MIN-DONENESS-TABLE` | `checks`; `lint` | S20, S21, S30 |
| `G-REND-TESTS`, `G-REND-OUTPUTS` | `checks` | S23: the group test and the rendered outputs unchanged |
| `G-API-ESTIMATES-LAYER`, `G-EST-ORACLE` | `checks` | S26–S28: the estimates' layer without the two names |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | S5, S11, S14, S57: no line for a removed checker; the new cases |
| `G-REPO-TOOLS` | CI | S5: no `openpyxl` |
| `G-STD-STATIC` | `checks` | S61: the std's `fct(...)` food numbers are rows of `refuse.csv` |
| `G-REPO-VERSION`; `G-REPO-EST-VERSION` (plan A's D14, once landed) | `checks`; `lint` | S64: the versions in step; the estimates' `0.5.0` at plan B2's release commit |
| `G-VOCAB-CHECK`, `G-VOCAB-CHECK-FAST`, `G-VOCAB-FROZEN` | removed | S3 |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a golden
green when added is a commit of its own (D1). Each golden's expected output is written by hand from §4.

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-build-plain.sh` (new, in `scripts/selftests.txt`): a repository of two commits, one with `reference/agents-template.md` and one with `cli/agents-template.md`; `build-plain.sh` builds each and its `ozen init` writes its own template's text (S11) | red at the parent: the second commit fails to archive | P1-3 |
| `tests/cli/init-basic.sh`, `init-rebuild.sh` with the new path (S10) | `G-CLI-TESTS` | P1-3 |
| `scripts/test-rules-core.sh`, `test-rules-docs.sh`, `test-refgen.sh`, `test-check-diag-registry.sh`: a code only in `diag_retired.def` is retired, and one not there is live, for `diag-registry`, `reference`, `estimates-docs`, `refgen.py` and `check-diag-registry.sh` (S14) | red at the parent: they read the text file | P1-4 |
| red golden `names/std-removed-unused` (`ChocolateSauce 100 g` in a recipe, `@beforeMelts` on a plate; S19) | `G-CORE-GOLDEN` | P2-1 |
| red golden `defs/group-ingredient-line` (`@group(prep)` on an ingredient line and on a `let`; S22, S23) | `G-CORE-GOLDEN` | P2-2 |
| red golden `estimates/cut-size-retired` (a project's `property nominalCutSize = { dice: -3 mm, nosuch: 30 mm }` and its own `enum Hardness { soft, hard }` used as a field's type, with the estimates on and off: no `EST010`, no `EST012`, no `EST007` for either name; S27) | `G-CORE-GOLDEN`; `G-CORE-DIAG-REGISTRY` | P2-3 |
| the 13 inputs of S28 and the 5 of S25, rewritten, with their expected outputs written by hand | `G-CORE-GOLDEN` | P2-2, P2-3 |
| `scripts/test-rules-docs.sh` cases of `one-place-names`: `reserved-missing`, `reserved-extra`, `flag-missing`, `emit-missing`, `kind-missing`, and `names-empty` (an empty `lex.c` list fails) (S48, S51, S53, S57) | red at the parent: no subcommand | P3-1 |
| `scripts/test-rules-docs.sh` cases of `one-place-concept`: `concept-table`, `concept-bare-fence`, `concept-indented-fence`, `concept-unrun-ozen`, `concept-code`, `estimates-readme-code`, `concept-empty` (S36–S38, S16, S57) | red at the parent | P3-2 |
| `reference/language.md`'s example of `--deny strict` (S50); `cli/README.md`'s example of `--fixes` (S52) | `G-DOCS-EXAMPLES` | P3-1 |
| the concept's examples (S39, D15) | `G-DOCS-EXAMPLES` | P3-2 |

The machine checks cover what leaves, what moves, the definitions, the comparison, the concept's form, the names the
documents must hold and the candidates file; §8 holds what a person reads: whether the concept's reasons read well,
whether each rule the concept held reached the reference in sense, and the wording of the new sections.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `G-DX-GONE` | restore `docs/prototype-report.md` | P1-1 |
| S2 | normal | `G-DX-GONE` | restore `tools/fct/extract.py` | P1-2 |
| S3 | data | `G-DX-GONE` (`G-VOCAB-` in `ci/goals.tsv`); `scripts/goals.sh --lint` (the lint2 row fails without its tools) | keep one row of `G-VOCAB-CHECK-FAST` | P1-2 |
| S3 | path | `scripts/goals.sh --list` names no `G-VOCAB-` | keep the subcommand `vocab-frozen` and its row | P1-2 |
| S4 | data | `G-DX-GONE`'s second number | leave `spec/README.md`'s line `tools/vocabcheck` | P1-2 |
| S5 | data | `G-DOCS-ENGLISH` | keep `scripts/japanese-allowed.txt`'s line `spec/fixtures/*` (dead line: `matches no tracked file`) | P1-2 |
| S5 | data | `G-REPO-SELFTEST-COVERAGE`, `G-REPO-SELFTESTS` | keep `scripts/selftests.txt`'s line of `tools/fct/extract.py` | P1-2 |
| S5 | data | `G-REPO-README-LICENSE` | keep the README's row `spec/vocab/` and drop the check's | P1-2 |
| S5 | path | `G-REPO-TOOLS` in CI; `G-DX-CI` | keep the pin `openpyxl` and drop the install | P1-2 |
| S5 | path | `grep -c openpyxl ci/goals.tsv` is 0; `G-DX-CI` (the job `checks`) | keep `py:openpyxl` in `G-REPO-SELFTESTS`' tools and drop the install | P1-2 |
| S4 | data | `G-DX-GONE` (`vocabulary table` in its pattern) | leave `stdlib/README.md:44`'s sentence | P1-2 |
| S6 | normal | `grep -c 'v0.8.0' data/mext-fct-2023/README.md` is at least 1 and the README's attribution line equals START's (`git show START:data/mext-fct-2023/README.md \| sed -n 3p`); `G-DOCS-ENGLISH` | remove the attribution line | P1-2 |
| S61 | normal | `G-STD-STATIC` with `0 fct-unknown` in its row; the case `fct-unknown` of `scripts/test-stdcheck.sh` (a food number absent from a copy of the CSV) | skip the comparison | P1-2 |
| S61 | boundary | the case `fct-empty-csv` (a CSV with its header only fails every value) | pass an empty CSV | P1-2 |
| S7 | normal | `G-DX-GONE`; `G-DOCS-LINKS`; `G-DOCS-EMPTY-PARENS` at 10 sources | leave `spec/README.md` naming `spec/vocab/` | P1-2 |
| S8 | normal | `G-REPO-RULESYNC` (job `agents`; `G-REPO-CLAUDEMD` reads two points only); `grep -c 'spec/vocab' .rulesync/rules/overview.md` is 0 | edit the overview without generating | P1-2 |
| S9 | normal | `G-DOCS-STRUCTURE`; `G-DX-GONE` | leave `reference/agents-template.md` beside the new file | P1-3 |
| S10 | path | `tests/cli/init-basic.sh`, `init-rebuild.sh` (`G-CLI-TESTS`) | point `cli/CMakeLists.txt` at a missing path | P1-3 |
| S11 | normal | `scripts/test-build-plain.sh` | archive only the new path | P1-3 |
| S11 | path | `G-DX-SAME` at the phase gate P1 (builds START) | the same | P1-3, P1-6 |
| S12 | platform | `G-CORE-BUILD`, `G-PLAT-WASM` in CI; `scripts/test-build-configs.sh` | leave `build-configs.sh` on the old path | P1-3 |
| S12 | path | `scripts/make-release.sh` on a scratch build, then `tar -tzf` of the archive lists `agents-template.md` | drop the copy | P1-3 |
| S13 | normal | `G-DX-GONE`; `G-CORE-DIAG-REGISTRY` | keep the text file | P1-4 |
| S14 | normal | `test-rules-core.sh`, `test-rules-docs.sh`, `test-check-diag-registry.sh` cases | read the text file in one reader | P1-4 |
| S14 | path | `scripts/test-refgen.sh`'s case (a code only in the `.def` gets no entry) | leave `refgen.py`'s default on the text file | P1-4 |
| S14 | boundary | the case of a code in neither list (live) | treat a missing list as all retired | P1-4 |
| S15 | normal | `G-DOCS-REFERENCE` (`refgen --check`); `git diff START -- reference/diagnostics.md` is the first line only, at P1-4 | drop a retired code from the `.def` | P1-4 |
| S16 | normal | `G-DOCS-ONE-PLACE` (`one-place-concept`'s README part) | leave `NAM001` in the README | P1-5, P3-2 |
| S16 | data | `G-DOCS-LINKS` (the anchor `#the-data`) | link a missing anchor | P1-5 |
| S17 | normal | `git grep -nE 'concept §[0-9]' -- ':!plans'` gives nothing (after P3-2, when the concept's numbers change) | leave the mapping's "Basis" citing `concept §4.2` | P1-5, P3-2 |
| S17 | data | each element id that begins a row of START's `spec/notes/prior-work.md` (`` | `id` | ``) is in `docs/prior-work.md` | drop a "No counterpart" row | P1-5 |
| S18 | normal | `G-DX-DEFS` | keep `beforeMelts` | P2-1 |
| S19 | normal | golden `names/std-removed-unused` | keep `ChocolateSauce` | P2-1 |
| S20 | data | `grep -cE '^(ingredient-chocolate-sauce\|property-before-melts) ' phrases/en.ftl phrases/ja.ftl` is 0 for each (`G-STD-PHRASES` does not see an extra key, `renderers/tools/phrases-check.mjs:75`–`:108`) | keep the key | P2-1 |
| S20 | data | `G-STD-PHRASES` | remove a key whose definition is kept (missing key) | P2-1 |
| S21 | data | `G-STD-MIN-DONENESS-TABLE`, `G-STD-LISTS` | keep the README's `ChocolateSauce` | P2-1 |
| S22 | normal | golden `defs/group-ingredient-line` | keep `ON_INGREDIENT` | P2-2 |
| S23 | not affected | `G-REND-TESTS` (`group-annotation.test.mjs`); golden `ir/group-display-only` unchanged | remove `ON_LET` too | P2-2 |
| S24 | doc | `G-DOCS-REFERENCE` (`reference-names`), `G-DX-SAME` (`debug.annotations`'s line) | leave the row naming ingredient lines | P2-2 |
| S25 | normal | `G-CORE-GOLDEN` on the five goldens; `G-DX-SAME`'s exact lines | write `@group` back on one | P2-2 |
| S26 | normal | `G-DX-DEFS`; `G-CORE-LANG-ITEMS`; `G-CORE-DIAG-REGISTRY` | keep `CutStyle` | P2-3 |
| S27 | normal | golden `estimates/cut-size-retired` | keep `sizes_of`'s report | P2-3 |
| S27 | path | the same golden with `--estimates off`; `G-API-ESTIMATES-LAYER` | report under the estimates off only | P2-3 |
| S28 | normal | `G-CORE-GOLDEN` on the 13 inputs | name `Hardness` in one input | P2-3 |
| S29 | doc | `G-DOCS-ESTIMATES` | keep the row of `EST010` | P2-3 |
| S30 | data | `G-STD-PHRASES`; `G-REND-TESTS` (`jc-diag-kinds.test.mjs`) | remove `diag-cut-size-key` | P2-3 |
| S30 | data | `grep -c '^property-nominal-cut-size ' phrases/en.ftl phrases/ja.ftl` is 0 for each | keep the key | P2-3 |
| S31 | normal | `grep -n 'diag-not-callable' phrases/*.ftl \| grep -ci 'macro'` is 0 (the English line; the Japanese line is read in §8); `G-DOCS-REFERENCE` | regenerate without the phrase | P2-4 |
| S31 | path | §8 (the wording item names both places) | §8 | P2-4 |
| S32 | normal | `git diff --exit-code START -- VERSION stdlib/package.ozen` | bump the std's version | P2-5, P4-3 |
| S64 | data | `G-DX-EST-VERSION`; `G-REPO-VERSION` (the versions in step); `G-DOCS-EXAMPLES` (the three lines `estimates version=` and the bundle header) | remove the data and leave `0.4.0`, or raise only `estimates/package.ozen` | P4-3 |
| S33 | normal | `G-DX-SAME` | leave a line of §9 out | every gate |
| S33 | stale | `G-DX-SAME` (`stale:`) | write a line for a path that does not differ | every gate |
| S34 | normal | `G-DX-DEFS` | change a std definition beside the removals | P2-1, P2-3 |
| S35 | boundary | `G-DX-CONCEPT` | leave §4.2 whole (over 400 lines) | P3-2 |
| S36 | normal | `G-DOCS-ONE-PLACE` case `concept-table` | allow a table | P3-2 |
| S37 | normal | `G-DOCS-ONE-PLACE` case `concept-code` | skip the scan outside fences | P3-2 |
| S38 | normal | `G-DOCS-ONE-PLACE` cases `concept-bare-fence`, `concept-unrun-ozen` | accept a bare fence | P3-2 |
| S38 | path | case `concept-indented-fence` (an indented `` ```ozen `` pair, which `check-readme-example.sh` would not run) | match fences after leading spaces | P3-2 |
| S38 | boundary | case `concept-empty` | pass an empty file | P3-2 |
| S39 | normal | `G-DOCS-EXAMPLES` (the concept's row) | change an output in an example | P3-2 |
| S40 | normal | `G-DX-CONCEPT` | keep §14's heading | P3-2 |
| S41 | normal | `G-DX-CONCEPT` | keep the import example | P3-2 |
| S42 | data | `G-DX-KEPT` | drop `--serve-at` from `cli/README.md` | P3-1, P3-2 |
| S43 | doc | §8 (the first item); the audit of P4-1 | §8 | P3-2, P4-1 |
| S62 | data | `G-DX-MAP` | map `§4.2` to an anchor that is no heading | P3-2 |
| S63 | normal | `G-DX-CONCEPT`'s codes | drop the example of `LIN001` | P3-2 |
| S44 | normal | `G-CORE-TABLES` at `tables: 10 tables`; `grep -c concept scripts/check-tables.py` is 0 | keep the section read | P3-2 |
| S45 | data | `G-STD-LISTS` with its counts fixed in the row (`(296) listed`, values `(20)`, relations `(56)` at writing: START's 258 + 39 listed less `ChocolateSauce`, 13 + 7 values, 44 + 12 relations; P3-2 confirms them); `scripts/test-stdcheck.sh` | drop a value or a relation while merging | P3-2 |
| S45 | data | `git ls-files spec/coverage` is `spec/coverage/lists.yaml` and `spec/coverage/relations.yaml` | leave `std-lists.yaml` | P3-2 |
| S46 | data | `G-DOCS-ENGLISH` | keep the line `docs/concept.md ja-example` | P3-2 |
| S47 | data | `G-DOCS-LINKS` | link `docs/prototype-report.md` from `CONTRIBUTING.md` | P1-1, P3-2 |
| S48 | normal | cases `reserved-missing`, `reserved-extra` | compare one way | P3-1 |
| S48 | boundary | case `names-empty` | pass an empty list | P3-1 |
| S49 | doc | `grep -c 'severity' reference/estimates.md` is at least 2 and `grep -cE 'one step below its level' reference/estimates.md` is 0 | — (a sentence; §8 reads it) | P3-1 |
| S50 | doc | `G-DOCS-EXAMPLES` (the example of `--deny strict`), its row for `reference/language.md` fixed at the count P3-1 leaves (83 after P4-1) | give the example `--strict`'s output, or remove it | P3-1 |
| S51 | data | cases `flag-missing`, `emit-missing` | skip `flag_rows`' last row | P3-1 |
| S52 | doc | `G-DOCS-EXAMPLES` row of `cli/README.md` at 6 (3 after P3-1) | leave the count at 2 | P3-1 |
| S53 | data | case `kind-missing`; `grep -c 'a book of all entries' renderers/README.md` is 0 | keep the old sentence | P3-1 |
| S54 | doc | `G-DX-CANDIDATES` (`readme: 1 examples, 0 mismatches`) | keep `LIN005` in the output | P3-3 |
| S55 | data | `G-DX-CANDIDATES` (28 rows) | leave out `C24` | P3-3 |
| S55 | data | `G-DX-CANDIDATES` (the states) | write `mostly done` | P3-3 |
| S56 | data | `G-DX-CANDIDATES` (0 sections, count) | keep "concept §12" | P3-3 |
| S57 | normal | `G-REPO-SELFTESTS` with the cases of §5.2 | make a rule return early | P3-1, P3-2 |
| S58 | time | `time scripts/goals.sh G-DOCS-ONE-PLACE` under 1 s | — (measured) | P3-2 |
| S59 | normal | `G-DX-SURFACE` | change `renderers/lib/names.mjs` | every gate |
| S60 | normal | `G-DX-PUBLIC` | put a home path in a commit message | every gate |
| S21 | doc | `git grep -nE 'ChocolateSauce|beforeMelts' -- reference stdlib/README.md spec/coverage` gives nothing; `G-DOCS-ONE-PLACE` (case `annotation-undefined`) | write `ChocolateSauce` back into `reference/language.md` | P4-1 |
| S24 | doc | `G-DOCS-ONE-PLACE` (`one-place-names`, case `annotation-target`) | name an ingredient line in `@group`'s row | P3-1 |
| S36 | path | case `concept-table-no-outer-pipes` (a delimiter row without outer pipes) | take a table only by a line that starts with a pipe | P4-1 |
| S38 | path | cases `concept-tilde-fence`, `concept-indented-closer` | accept `~~~` or an indented closer | P3-2 |
| S38 | boundary | cases `concept-unrun-ozen-at-end`, `concept-unclosed-ozen` | look for the text block only before a heading, or only after a closed block | P3-2, P4-1 |
| S43 | doc | the audit of P4-1 (§3, "Found by P4-1"); `G-DOCS-EXAMPLES` at 83 for `reference/language.md` and 6 for `cli/README.md` | change an output in one of the new examples | P4-1 |
| S47 | path | case `links-reference-anchor-missing` (`links` reads `reference/*.md`) | read the READMEs and `docs/` only | P4-1 |
| S47 | doc | `for f in $(git ls-files 'docs/*.md'); do grep -q "]($f)" CONTRIBUTING.md || echo "$f"; done` gives nothing | drop the link to `docs/gates.md` | P3-2 |
| S63 | normal | `grep -cE '^<!-- run: ozen .*(-k|--kitchen) ' docs/concept.md` is at least 1 (`G-DX-CONCEPT` reads the codes only) | drop `-k` from the kitchen's run | P3-2 |

Rows of the kind "— (…)" in "Break it by" are measurements or sentences: S49's sentence is read in §8, and S58's time
is a measurement whose failure is a slow lint, not a wrong one.

The audit at writing (2026-12-17, a subagent that read §1, §4, §8 and the files of §3 and §4.10, and ran the goals'
commands on a build of `7afe2769`) gave 26 findings (2 high, 12 medium, 12 low); 25 are taken into the rows above, §3,
§4 and §5, and one is answered here:

- High: `G-DX-SURFACE` counted `renderers/README.md`, which D18 changes (1): S59 and the block. `G-REPO-SELFTESTS`
  needs `py:openpyxl`, which would fail CI once the install leaves (2): S5, §3, §4.10.
- Medium: an extra phrase key passes `G-STD-PHRASES` (3): S20's and S30's grep rows. The self-tests of
  `check-diag-registry.sh` and `refgen.py` write the retired list as text (4): §4.10, §5.2, S14. Indented fences are
  not run by `check-readme-example.sh` (5): §3, S38, the case `concept-indented-fence`. `G-DX-GONE`'s pattern missed
  `tools/fct`, `priorwork`, `openpyxl` (6): the block, S45's `git ls-files` row. "The vocabulary table" in four
  files (7): §4.10, S4's row. `core/tests/severity-examples.txt` cites "concept §6.1" (8): §3, §4.10,
  `G-DX-SURFACE`, S17's grep row. `G-STD-LISTS` wants only at least one (9): D17, S45's fixed counts. `NAM020` comes
  from `make` too (10): D18, S31, §8. S15 against S31 (11): S15. P1-2 and P1-3 share `scripts/selftests.txt` (12):
  §7. Parts of §8 a command decides (13): S62, S63, §4.11, `G-DX-MAP`, `G-DX-CONCEPT`. The candidates' states (14):
  S55.
- Low: the prior work's element ids (15): S17's row. `Scope` as a heading (16): `G-DX-CONCEPT`'s pattern.
  `refuse.csv` would have no reader (17): D6, S61, `G-STD-STATIC`. The release archive and the template (18): S12.
  The count of `reference/language.md`'s examples and `strict: on` (19): S50. `G-DX-SAME`'s grep and `G-DX-DEFS`'
  text (20): §5. `agents.yml` read before it ends (21): `G-DX-CI` waits. Facts (22): `flag_rows` 27, 767 lines, §1–§3
  57, the search log's `nominalCutSize`, the note on compilation in D14. `--servings` and `--version` (23): P3-1.
  The form of the count of `diag-*` (24): S56. The answers of §3.1 known now (25): §3.1. A project's own `enum
  Hardness` (26): S27.
- Answered (22, in part): the audit read I8-16's citation of `docs/concept.md:205`, `:737` as unrelated to `level`.
  I8-16 lists three faults (`NAM020`'s macros, the reserved words, `level`) and the four places together; §1 cites
  the concept's two lines as places that leave with the rewrite, not as places of `level`. `one-place-names` reads
  `flag_rows` only: `--help` and `--version` are handled before the table (`put_usage`), and P3-1 writes them by hand.

The two commands of the skill's check, adapted to this file's English:

```bash
# every S of §4 has a row in §5.3 (no output)
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-docs-one-place.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-docs-one-place.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
# every item of §8 has its reason (0)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-docs-one-place.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 6. Phases and tasks

Each phase gate runs `G-DX-PUSH`, `G-DX-SAME`, `G-DX-DEFS`, `G-DX-SURFACE`, `G-DX-PUBLIC`,
`scripts/goals.sh G-REPO-NOREPLY`, rebases on `origin/main` (D5), pushes, and reads `G-DX-CI` before the next phase.
Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's mutation check
(§5.3, "Break it by") is part of each task's done condition: the break makes the test fail and the undo makes it
pass, recorded as a self-test case or one line of the commit message. A task that changes outputs writes their
`- Changed output:` lines in §9 before its phase gate; its red expected outputs, its green goldens and its code are
separate commits, in that order.

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | D10, D15 and D20 were decided by the owner, as recommended, on 2026-12-17 (D20 with the review's X1: estimates `0.5.0` here, `0.6.0` in plan F); P0-1 checks them again against the facts at the range start, and each is written `[decided]` with its `- **Decision:**` line | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-docs-one-place.md` is 22, `grep -c '\[open\]' plans/ozen-docs-one-place.md` is 0, `grep -c '^- \*\*Decision:\*\*' plans/ozen-docs-one-place.md` is 22 |
| P0-2 | Commit this file and the overview item (``- `plans/ozen-docs-one-place.md`: the documents in one place: the concept keeps the reasons, the rules live in reference/, the frozen vocabulary and the ended documents leave, and unused definitions of the std and the estimates leave (plan G); goals `G-DX-*`. In progress.``, generated files included); record the range start and the not-run goals in §9; the confirmation of §3.1 for P0-2 | the range start equals `git rev-parse HEAD~1` at that commit; the two commands of §5.3 give nothing and 0; `G-DX-LINT` |
| P0-3 | Phase gate (push of the start) | `G-DX-CI` |

### Phase 1 — out and moved (no product output changes)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D6's two documents: remove `docs/prototype-report.md` and `docs/record-requirements.md`; `scripts/rules_docs.py:116`'s pattern without the removed name (S1, S47) | `G-DX-GONE`'s first number counts neither; `G-DOCS-LINKS`; `G-DOCS-STRUCTURE`; `G-DX-LINT` |
| P1-2 | D6: the frozen vocabulary, its tools, goals, subcommands, self-tests and every line of §4.10's row "Out"; `spec/README.md` and `data/mext-fct-2023/README.md` rewritten; the overview's exception and `scripts/rulesync.sh generate` (S2–S8, S61) | the cases `fct-unknown`, `fct-empty-csv` fail at the parent and pass; `G-STD-STATIC`; `G-DX-GONE`'s first number counts only `reference/agents-template.md` and `core/tests/diag-retired.txt` (P1-3, P1-4), and its second only the files that name them; `G-DX-LINT`; `G-DOCS-ENGLISH`; `G-REPO-SELFTESTS`; `G-REPO-README-LICENSE`; `G-DOCS-EMPTY-PARENS`; `G-REPO-CLAUDEMD` |
| P1-3 | D7: `scripts/test-build-plain.sh` first (red); `git mv` the template; the readers of §4.10's row "The template"; `build-plain.sh` reads whichever path the commit holds (S9–S12) | the case fails at the parent and passes; `G-CLI-TESTS` (`init-basic`, `init-rebuild`); `scripts/test-build-configs.sh`; `G-DOCS-STRUCTURE`; `G-DX-SAME` with no line of §9 |
| P1-4 | D8: the cases of `test-rules-core.sh`, `test-rules-docs.sh` and `check-diag-registry.sh` first (red); remove `core/tests/diag-retired.txt`; the readers read the `.def`; `rules_core.py`'s comparison of the two lists removed; `reference/diagnostics.md` regenerated (S13–S15) | the cases fail at the parent and pass; `G-CORE-DIAG-REGISTRY`; `G-DOCS-REFERENCE`; `G-DOCS-ESTIMATES`; `G-DX-GONE` is `gone: 0 0` once P1-2 and P1-3 are in |
| P1-5 | D9 and D10: `estimates/README.md`'s paragraph to one sentence and a link; `docs/prior-work.md` from the concept's §11 and `spec/notes/prior-work.md`, its "Basis" column pointing to `reference/`, and `spec/notes/` removed (S16, S17) | `G-DOCS-LINKS`; `G-DOCS-ESTIMATES`; `grep -cE '\b[A-Z]{3}[0-9]{3}\b' estimates/README.md` is 0; `git ls-files spec/notes \| wc -l` is 0 and `docs/prior-work.md` is tracked |
| P1-6 | Phase gate | `G-DX-PUSH`, `G-DX-SAME` (`K` 0), `G-DX-DEFS` (`0 removed, 0 added, 0 changed`), `G-DX-SURFACE`, `G-DX-GONE`, `G-DX-PUBLIC`, `G-DX-CI` |

### Phase 2 — unused definitions

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D11, D21: the confirmation of §3.1 for P2-1; the red golden `names/std-removed-unused`, then the expected outputs of the goldens that print the std's definitions, then the std, its phrases, `stdlib/README.md`, the coverage entry, `reference/language.md:2009`, `scripts/test-stdcheck.sh`'s fixture, `reference/std.md` and `reference/ai-guide.md` regenerated; the lines of §9 (S18–S21) | the golden fails at the parent and passes; `G-CORE-GOLDEN`; `G-STD-PHRASES`; `G-STD-MIN-DONENESS-TABLE`; `G-STD-LISTS`; `G-DOCS-REFERENCE`; `G-DX-DEFS` names `ChocolateSauce` and `beforeMelts` as removed; `G-DX-SAME` with the lines of §9 |
| P2-2 | D12: the confirmation of §3.1 for P2-2; the red golden `defs/group-ingredient-line`, the five inputs rewritten with their expected outputs, then `annotations.def` and `reference/language.md:1986`; the lines of §9 (S22–S25) | the golden fails at the parent and passes; `G-CORE-GOLDEN`; `G-REND-TESTS`; `G-DOCS-REFERENCE`; `G-DX-SAME` |
| P2-3 | D13: the confirmation of §3.1 for P2-3; the red golden `estimates/cut-size-retired` and the 13 inputs rewritten first; then `estimates/prelude.ozen`, `estimate_items.def`, `estimate_check.c`, `diag_retired.def`, the phrase, `reference/estimates.md`, `estimates/README.md`, the fake packages of the self-tests; `reference/diagnostics.md` and `reference/ai-guide.md` regenerated; the lines of §9 (S26–S30) | the golden fails at the parent and passes; `G-CORE-GOLDEN`; `G-CORE-DIAG-REGISTRY`; `G-CORE-LANG-ITEMS`; `G-CORE-ESTIMATES-SEPARATE`; `G-API-ESTIMATES-LAYER`; `G-EST-ORACLE`; `G-DOCS-ESTIMATES`; `G-REPO-SELFTESTS`; `G-DX-DEFS` is `defs: ok` |
| P2-4 | D18's `NAM020`: both phrases; `reference/diagnostics.md`, `reference/ai-guide.md` regenerated; a line of §9 if a render prints it (S31) | `grep -n 'diag-not-callable' phrases/*.ftl \| grep -ci 'macro'` is 0; `G-DOCS-REFERENCE`; `G-STD-PHRASES`; `G-DX-SAME` |
| P2-5 | Phase gate (S32) | `G-DX-PUSH`, `G-DX-SAME`, `G-DX-DEFS`, `G-DX-SURFACE`, `G-DX-PUBLIC`, `git diff --exit-code START -- VERSION stdlib/package.ozen`, `G-DX-CI` |

### Phase 3 — the documents

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D16's `one-place-names` and D18: the cases of §5.2 first (red); the subcommand; the reserved words section, the paragraph on `level`, the row `strict` and its example in `reference/language.md`; "severity" in `reference/estimates.md`; the output flags section and the `--fixes` example in `cli/README.md` (and `--servings`, `--cooks`, `--kitchen`, `--serve-at` by their long names, and `--version`); `renderers/README.md`; the row of `G-DOCS-ONE-PLACE` with `one-place-names`, and `G-DOCS-EXAMPLES`'s count for `cli/README.md` (S48–S53, S57) | the cases fail at the parent and pass; `G-DOCS-ONE-PLACE`; `G-DOCS-EXAMPLES` (CI and `--local`); `G-DOCS-REFERENCE`; `G-DX-KEPT` names no flag lost |
| P3-2 | D14, D15, D17 and D16's `one-place-concept`: the cases of §5.2 first (red); for each section of START's concept, the reasons kept and the rules carried to `reference/language.md`, `reference/estimates.md` or `cli/README.md` with checked examples where an output shows them, the stale statements dropped (a dropped name added to §4.8); the map of §4.11; the concept rewritten; the coverage lists merged and `G-STD-LISTS`' rows; `check-tables.py`'s concept check and its cases removed; `check-english.sh`'s concept rule, its cases and the allowed line removed; `CONTRIBUTING.md`; `rules_docs.py links` reads `docs/*.md` and checks anchors (its cases first, §3's "Found by P1-5"); the second row of `G-DOCS-ONE-PLACE` and the concept's row of `G-DOCS-EXAMPLES` (S35–S47, S57, S58) | the cases fail at the parent and pass; `G-DX-CONCEPT`; `G-DX-KEPT`; `G-DX-MAP`; `G-DOCS-ONE-PLACE` under 1 s; `G-DOCS-EXAMPLES`; `G-STD-LISTS`; `G-CORE-TABLES`; `G-DOCS-ENGLISH`; `G-DOCS-LINKS`; `G-DOCS-REFERENCE`; `G-DX-SAME` |
| P3-3 | D19: the candidates file: §2's facts, §3's checked example and its stumbles, the section "State at 0.8.0" from the findings taken again at `HEAD` (S54–S56) | `G-DX-CANDIDATES`; `G-DOCS-ENGLISH` |
| P3-4 | Phase gate | `G-DX-PUSH`, `G-DX-SAME`, `G-DX-DEFS`, `G-DX-SURFACE`, `G-DX-GONE`, `G-DX-KEPT`, `G-DX-MAP`, `G-DX-CONCEPT`, `G-DX-CANDIDATES`, `G-DX-PUBLIC`, `G-DX-CI` |

### Phase 4 — the audit, the estimates' version and the end

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | Audit: a subagent reads §1, §4, §8, START's concept and `HEAD`'s concept, `reference/` and `cli/README.md`, and lists rules of START's concept that reached no document, claims and aspects missing from §5.3, and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3 give nothing and 0; the goals of each fix |
| P4-2 | Last gate of the comparison: `G-DX-PUSH`, `G-DX-SAME`, `G-DX-DEFS`, `G-DX-SURFACE`, `G-DX-GONE`, `G-DX-KEPT`, `G-DX-MAP`, `G-DX-CONCEPT`, `G-DX-CANDIDATES`, `G-DX-PUBLIC`; push | the ten goals; `G-DX-CI` |
| P4-3 | D20: the confirmation of §3.1 for P4-3; the estimates' version to `0.5.0`, in one commit with `reference/estimates.md`'s three lines `estimates version=` and `cli/README.md`'s bundle header; `G-DX-PUSH`; push (S32, S64) | `G-DX-EST-VERSION`; `G-REPO-VERSION`; `G-DOCS-EXAMPLES`; `git diff --exit-code START -- VERSION stdlib/package.ozen`; `G-REPO-EST-VERSION` (`est-version: N items, 0 failed`, no release prepared); `G-DX-SURFACE`; `G-DX-PUBLIC`; `G-DX-CI` |
| P4-4 | The commit that records the end in §9, moves this file to a line of `plans/README.md` and removes the overview item; push (D22) | after it, `test ! -e plans/ozen-docs-one-place.md`, `grep -c 'ozen-docs-one-place' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-docs-one-place.md' plans/README.md` is 1, `grep -c 'G-DX-' ci/goals.tsv` is 0, `G-DX-PUBLIC`, and `G-DX-CI` |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file (§2) |
| P0-2 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-3 | P0-2 | — (push) |
| P1-1 | P0-3 | `docs/prototype-report.md`, `docs/record-requirements.md`, `scripts/rules_docs.py` (`:116`) |
| P1-2 | P0-3 | §4.10's row "Out" but `scripts/rules_docs.py` |
| P1-3 | P1-1, P1-2 | §4.10's row "The template" (`scripts/rules_docs.py`'s `structure`, `scripts/selftests.txt`) |
| P1-4 | P1-3 | §4.10's row "Retired codes" but `core/src/diag_retired.def`'s new lines (P2-3) |
| P1-5 | P1-2 | `estimates/README.md`, `docs/concept.md` (§11, D10), `docs/prior-work.md`, `spec/notes/` |
| P1-6 | P1-4, P1-5 | this file (§9) |
| P2-1 | P1-6 | §4.10's row "The std", this file (§9; §3 for the facts found) |
| P2-2 | P2-1 | §4.10's row "`@group`", this file (§9) |
| P2-3 | P2-2 | §4.10's row "The estimates", `scripts/red-first-exceptions.txt`, this file (§9) |
| P2-4 | P2-3 | `phrases/en.ftl`, `phrases/ja.ftl`, `reference/diagnostics.md`, `reference/ai-guide.md`, this file (§9) |
| P2-5 | P2-4 | this file (§9) |
| P3-1 | P2-5 | `scripts/rules_docs.py`, `scripts/test-rules-docs.sh`, `ci/goals.tsv`, `reference/language.md`, `reference/estimates.md`, `cli/README.md`, `renderers/README.md`, `reference/ai-guide.md` |
| P3-2 | P3-1 | §4.10's row "The concept", this file (§4.8, §4.11) |
| P3-3 | P2-5 | `plans/ozen-authoring-support.md` |
| P3-4 | P3-2, P3-3 | this file (§9) |
| P4-1 | P3-4 | this file; for its findings, the files of the part they concern |
| P4-2 | P4-1 | this file (§9) |
| P4-3 | P4-2 | `estimates/package.ozen`, `reference/estimates.md`, `cli/README.md` |
| P4-4 | P4-3 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files |

P1-1 and P1-2 touch no file in common and run beside each other, each in its own worktree; P1-5 runs beside P1-3
and P1-4 once P1-2 is in. P1-3 and P1-4 run in order after P1-1 and P1-2: P1-1, P1-3 and P1-4 change
`scripts/rules_docs.py`, P1-2 and P1-3 `scripts/selftests.txt`, P1-2 and P1-4 `scripts/separation-rules.txt`. Phase 2's tasks run in order: P2-1 and P2-3 both change the goldens that print the definitions,
P2-1, P2-2 and P2-3 the phrase files or `reference/language.md`, and P2-3 and P2-4 the generated reference. P3-3 runs
beside P3-1 and P3-2; P3-2 runs after P3-1, since both change `scripts/rules_docs.py`, its self-test, `ci/goals.tsv`
and `reference/language.md`.

---

## 8. Handed to the user

- Whether each rule START's concept held reached `reference/` or `cli/README.md` in the same sense (S43): the map of sections is `G-DX-MAP`'s, the names are `G-DX-KEPT`'s and the examples `G-DOCS-EXAMPLES`', and the audit of P4-1 lists what it finds missing — Reason a command cannot decide: a rule is a sentence, and whether two sentences say the same is a reading.
- Whether the concept's reasons read well and are enough for a first reader (D14), and the examples D15 kept — Reason a command cannot decide: whether a reason convinces is a person's reading.
- The wording of the new sections: the reserved words, the meanings of `level`, `--strict`, the output flags, the book, `NAM020`'s two phrases, read for a call of a name that is no action and for `make` of a name that is no recipe (D18, S31) — Reason a command cannot decide: the lint checks that each name is there, not that the sentence around it is clear.
- The state of C1 to C28 in the candidates file (D19), taken from the findings and checked again at `HEAD` — Reason a command cannot decide: whether a candidate is "done" or "partly done" is a judgement of what the candidate asked for.

---

## 9. Record

Only four kinds of line: the range start, the phase gates, the changed outputs (`- Changed output: CONTEXT | PATH |
REASON`, the order `scripts/compare-outputs.py` reads, written by the task that changes them) and the end. Facts
found while working change §3, §4 and §5 directly. P0-2 writes the range start (`- Range start: SHA`, 40
hexadecimal digits) and the goals `G-DX-PUSH` does not run on this machine.

- Range start: 1a7eebf2ab424eda20e848877c9ecb7d68c9bf87
- Not run on this machine (`G-DX-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0-3: push `952696ff` (the start); ci.yml run 50003018877 and agents.yml run 50003018878 succeeded.
- Phase gate P1-6: `push-local: 52 goals, 52 passed, 0 failed, 11 not run` (the vocabulary's goals gone); `G-DX-SAME` `compare: 2561 contexts, 80582 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-DX-DEFS` `defs: 0 removed, 0 added, 0 changed`; `G-DX-SURFACE` `surface: 0 0`; `G-DX-GONE` `gone: 0 0`; `G-DX-PUBLIC` `public: 0 0`; push `fbae15b0`; ci.yml run 50010672402 and agents.yml run 50010672557 succeeded.
- Red between the gates: ci.yml run 50018690139 (the intermediate push `25b32ac6`) failed `G-DOCS-EXAMPLES`: P2-1 moved std's `mix` from `std/prelude.ozen:791` to `:782`, which an example of `reference/language.md` printed; `55b46365` (CI-Fix) moved it, ci.yml run 50022759943 succeeded.
- Phase gate P2-5: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DX-SAME` `compare: 2559 contexts, 80494 runs, 0 differ, 11905 allowed, 0 stale, 14.8% allowed`; `G-DX-DEFS` `defs: ok`; `G-DX-SURFACE` `surface: 0 0`; `G-DX-PUBLIC` `public: 0 0`; `VERSION` and `stdlib/package.ozen` as START's; push `c8acc80d`; ci.yml run 50027777011 and agents.yml run 50027776878 succeeded.
- Phase gate P3-4: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DX-SAME` `compare: 2559 contexts, 80494 runs, 0 differ, 11905 allowed, 0 stale, 14.8% allowed`; `G-DX-DEFS` `defs: ok`; `G-DX-SURFACE` `surface: 0 0`; `G-DX-GONE` `gone: 0 0`; `G-DX-KEPT` `kept: 105 names, 0 lost`; `G-DX-MAP` `map: 10 sections, 0 missing, 0 bad anchors`; `G-DX-CONCEPT` `concept: ok`; `G-DX-CANDIDATES` `candidates: 28 rows, 0 sections, ok` and `readme: 1 examples, 0 mismatches`; `G-DX-PUBLIC` `public: 0 0`; push `2558b5dc`; ci.yml run 50037866490 and agents.yml run 50037866331 succeeded.
- Phase gate P4-2 (after the audit P4-1): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DX-SAME` `compare: 2559 contexts, 80494 runs, 0 differ, 11905 allowed, 0 stale, 14.8% allowed`; `G-DX-DEFS` `defs: ok`; `G-DX-SURFACE` `surface: 0 0`; `G-DX-GONE` `gone: 0 0`; `G-DX-KEPT` `kept: 105 names, 0 lost`; `G-DX-MAP` `map: 10 sections, 0 missing, 0 bad anchors`; `G-DX-CONCEPT` `concept: ok`; `G-DX-CANDIDATES` `candidates: 28 rows, 0 sections, ok` and `readme: 1 examples, 0 mismatches`; `G-DX-PUBLIC` `public: 0 0`; push `78152f53`; ci.yml run 50045520088 and agents.yml run 50045520103 succeeded.
- P4-3: the estimates' version `0.5.0` (`41257235`, with `reference/estimates.md`'s three lines and `cli/README.md`'s two bundle headers); `G-DX-EST-VERSION` `est-version: ok`; `G-REPO-VERSION` and `G-REPO-EST-VERSION` pass; `VERSION` and `stdlib/package.ozen` as START's; `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-DX-SURFACE` `surface: 0 0`; `G-DX-PUBLIC` `public: 0 0`; push `82cc668d`; ci.yml run 50050823163 and agents.yml run 50050823386 succeeded.
- End (2026-12-17): `docs/concept.md` keeps the reasons in 382 lines and six checked examples, and its rules live in `reference/language.md` (83 examples), `reference/estimates.md`, `cli/README.md` and `renderers/README.md`, held by `G-DOCS-ONE-PLACE` (`one-place-names`, `one-place-concept`) and `G-DOCS-LINKS` (the READMEs, `docs/` and `reference/` with their anchors); the frozen vocabulary, its tools and goals, the two ended documents and `spec/notes/` left; the template of `ozen init` moved to `cli/`; the retired codes are one list; the prior work is `docs/prior-work.md`; the std's `ChocolateSauce` and `beforeMelts`, `@group` on an ingredient line, the estimates' `Hardness` and `nominalCutSize` with `EST010` and `EST012` left; the candidates file is brought to 0.8.0; the estimates are `0.5.0`.
- Changed output: * | check.emit-definitions | mask "module":"(std|estimates)\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (the mask hides the index of the std's file and of the estimates' prelude, which differ by context, and the lines of a via span into std/prelude.ozen, which move up nine lines after ChocolateSauce) (D11, D13, D21, S18, S26)
- Changed output: * | check.emit-all | mask "module":"(std|estimates)\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (the mask hides the index of the std's file and of the estimates' prelude, which differ by context, and the lines of a via span into std/prelude.ozen, which move up nine lines after ChocolateSauce) (D11, D13, D21, S18, S26)
- Changed output: * | check.mask-bindings | mask "module":"(std|estimates)\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (the mask hides the index of the std's file and of the estimates' prelude, which differ by context, and the lines of a via span into std/prelude.ozen, which move up nine lines after ChocolateSauce) (D11, D13, D21, S18, S26)
- Changed output: * | check.mask-bindings-types | mask "module":"(std|estimates)\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (the mask hides the index of the std's file and of the estimates' prelude, which differ by context, and the lines of a via span into std/prelude.ozen, which move up nine lines after ChocolateSauce) (D11, D13, D21, S18, S26)
- Changed output: * | check.mask-golden-json | mask "module":"(std|estimates)\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (the mask hides the index of the std's file and of the estimates' prelude, which differ by context, and the lines of a via span into std/prelude.ozen, which move up nine lines after ChocolateSauce) (D11, D13, D21, S18, S26)
- Changed output: * | debug.definitions | mask "module":"(std|estimates)\.prelude","file":[0-9]+: same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (the mask hides the index of the std's file and of the estimates' prelude, which differ by context) (D11, D13, D21, S18, S26)
- Changed output: * | render | mask "module":"(std|estimates)\.prelude","file":[0-9]+|"kind":"via","span":\{"file":[0-9]+,"start":\{"line":[0-9]+,"column":[0-9]+\},"end":\{"line":[0-9]+: same-diff: the renderer's input holds the std's and the estimates' definitions, which no longer print ingredient ChocolateSauce and property beforeMelts, and enum Hardness and property nominalCutSize (the mask hides the index of the std's file and of the estimates' prelude, which differ by context, and the lines of a via span into std/prelude.ozen, which move up nine lines after ChocolateSauce) (D11, D13, D21, S18, S26)
- Changed output: * | as-written: debug definitions | same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (D11, D13, D21, S18, S26)
- Changed output: * | as-written: check --format json --emit definitions | same-diff: the std's definitions no longer print ingredient ChocolateSauce and property beforeMelts, and the estimates' no longer print enum Hardness and property nominalCutSize (D11, D13, D21, S18, S26)
- Changed output: <global> | debug.embedded-std | the embedded std no longer declares ingredient ChocolateSauce and property beforeMelts (D11)
- Changed output: tests/golden/actiondef/duplicate.ozen | * | the duplicate action's via span points at std's mix, which moves from std/prelude.ozen:791 to :782 once ChocolateSauce's nine lines leave the prelude (D11)
- Changed output: tests/golden/names/std-removed-unused.ozen | * | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: tests/golden/names/std-removed-unused.ozen | check.emit-definitions | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: tests/golden/names/std-removed-unused.ozen | check.emit-all | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: tests/golden/names/std-removed-unused.ozen | check.mask-bindings | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: tests/golden/names/std-removed-unused.ozen | check.mask-bindings-types | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: tests/golden/names/std-removed-unused.ozen | check.mask-golden-json | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: tests/golden/names/std-removed-unused.ozen | debug.definitions | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: tests/golden/names/std-removed-unused.ozen | render | new golden: ChocolateSauce 100 g in a recipe is NAM001 undefined and @beforeMelts on a plate is NAM022 unknownAnnotation; the range start accepts both (D11, S19)
- Changed output: <global> | debug.annotations | group takes let as its only target; ingredient line leaves its targets (D12, S24)
- Changed output: tests/golden/decl/recipe.ozen | * | the ingredient line onion writes @warn(vagueAmount) instead of @group(onionPrep): the tree names the annotation warn, and the spans that end at that line end one column later (D12, S25)
- Changed output: tests/golden/defs/annotation-targets.ozen | * | the ingredient line taro writes @warn(vagueAmount) instead of @group(prep): the tree names the annotation warn, and the spans after it on that line move six columns (D12, S25)
- Changed output: tests/golden/record/continuation.ozen | * | the ingredient line rice writes @warn(vagueAmount) instead of @group(base) on its continuation line: the tree names the annotation warn, and the spans that end there end six columns later (D12, S25)
- Changed output: tests/golden/record/continuation-ast.ozen | * | the ingredient line rice writes @warn(vagueAmount) instead of @group(base) on its continuation line: the tree names the annotation warn, and the spans that end there end six columns later (D12, S25)
- Changed output: tests/golden/record/continuation-one-line.ozen | * | the ingredient line rice writes @warn(vagueAmount) instead of @group(base): the tree names the annotation warn, and the spans that end at that line end six columns later (D12, S25)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | * | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | check.emit-definitions | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | check.emit-all | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | check.mask-bindings | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | check.mask-bindings-types | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | check.mask-golden-json | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | debug.definitions | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: tests/golden/defs/group-ingredient-line.ozen | render | new golden: @group(prep) on an ingredient line is TYP017 annotationTarget and on a let is taken; the range start takes both (D12, S22, S23)
- Changed output: <global> | debug.embedded-estimates | the embedded estimates no longer declare enum Hardness and property nominalCutSize (D13)
- Changed output: tests/golden/estimates/cut-size-retired.ozen | * | new golden: a project's own property nominalCutSize, with a key that is no cut style and a value that is not a length, and its own enum Hardness get no EST010, EST012 or EST007; the range start reports all three (D13, S27)
- Changed output: tests/golden/estimates/cut-size-retired.ozen | check.emit-definitions | new golden: a project's own property nominalCutSize, with a key that is no cut style and a value that is not a length, and its own enum Hardness get no EST010, EST012 or EST007; the range start reports all three (D13, S27)
- Changed output: tests/golden/estimates/cut-size-retired.ozen | check.emit-all | new golden: a project's own property nominalCutSize, with a key that is no cut style and a value that is not a length, and its own enum Hardness get no EST010, EST012 or EST007; the range start reports all three (D13, S27)
- Changed output: tests/golden/estimates/cut-size-retired.ozen | check.mask-bindings | new golden: a project's own property nominalCutSize, with a key that is no cut style and a value that is not a length, and its own enum Hardness get no EST010, EST012 or EST007; the range start reports all three (D13, S27)
- Changed output: tests/golden/estimates/cut-size-retired.ozen | check.mask-bindings-types | new golden: a project's own property nominalCutSize, with a key that is no cut style and a value that is not a length, and its own enum Hardness get no EST010, EST012 or EST007; the range start reports all three (D13, S27)
- Changed output: tests/golden/estimates/cut-size-retired.ozen | check.mask-golden-json | new golden: a project's own property nominalCutSize, with a key that is no cut style and a value that is not a length, and its own enum Hardness get no EST010, EST012 or EST007; the range start reports all three (D13, S27)
- Changed output: tests/golden/estimates/cut-size-retired.ozen | render | new golden: a project's own property nominalCutSize, with a key that is no cut style and a value that is not a length, and its own enum Hardness get no EST010, EST012 or EST007; the range start reports all three (D13, S27)
- Changed output: tests/golden/estimates/cut-size-bounds.ozen | * | removed: the golden showed EST010 cutSizeValue, which is retired; estimates/cut-size-retired pins that a project's nominalCutSize gets none (D13, S27)
- Changed output: tests/golden/estimates/cut-size-keys.ozen | * | removed: the golden showed EST012 cutSizeKey, which is retired; estimates/cut-size-retired pins that a project's nominalCutSize gets none (D13, S27)
- Changed output: tests/golden/estimates/cut-size-not-property.ozen | * | removed: the golden showed EST012 cutSizeKey, which is retired; estimates/cut-size-retired pins that a project's nominalCutSize gets none (D13, S27)
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | * | removed: the golden showed EST010 cutSizeValue, which is retired; estimates/cut-size-retired pins that a project's nominalCutSize gets none (D13, S27)
- Changed output: tests/golden/estimates/cut-size-values.ozen | * | removed: the golden showed EST010 cutSizeValue, which is retired; estimates/cut-size-retired pins that a project's nominalCutSize gets none (D13, S27)
- Changed output: tests/golden/decl/enum.ozen | * | the input declares enum Firmness where it declared Hardness, which replaced the estimates' Hardness: the tree and the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/enum.ozen | check.emit-definitions | the input declares enum Firmness where it declared Hardness, which replaced the estimates' Hardness: the tree and the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/enum.ozen | check.emit-all | the input declares enum Firmness where it declared Hardness, which replaced the estimates' Hardness: the tree and the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/enum.ozen | check.mask-bindings | the input declares enum Firmness where it declared Hardness, which replaced the estimates' Hardness: the tree and the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/enum.ozen | check.mask-bindings-types | the input declares enum Firmness where it declared Hardness, which replaced the estimates' Hardness: the tree and the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/enum.ozen | check.mask-golden-json | the input declares enum Firmness where it declared Hardness, which replaced the estimates' Hardness: the tree and the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/menu.ozen | render | the project of tests/golden/decl declares enum Firmness in enum.ozen where it declared Hardness, which replaced the estimates' Hardness: the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/menu.ozen | build | the project of tests/golden/decl declares enum Firmness in enum.ozen where it declared Hardness, which replaced the estimates' Hardness: the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/menu.ozen | build.sarif | the project of tests/golden/decl declares enum Firmness in enum.ozen where it declared Hardness, which replaced the estimates' Hardness: no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/axis-shape-user.ozen | render | the project of tests/golden/decl declares enum Firmness in enum.ozen where it declared Hardness, which replaced the estimates' Hardness: the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/axis-shape-user.ozen | build | the project of tests/golden/decl declares enum Firmness in enum.ozen where it declared Hardness, which replaced the estimates' Hardness: the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/axis-shape-user.ozen | build.sarif | the project of tests/golden/decl declares enum Firmness in enum.ozen where it declared Hardness, which replaced the estimates' Hardness: no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/decl/recipe.ozen | render | the project of tests/golden/decl declares enum Firmness in enum.ozen where it declared Hardness, which replaced the estimates' Hardness: the definitions name Firmness, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | * | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | check.emit-definitions | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | check.emit-all | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | check.mask-bindings | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | check.mask-bindings-types | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | check.mask-golden-json | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | debug.definitions | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden | render | main.ozen names evaporationRate and waitLimit where it named nominalCutSize and Hardness, and own.ozen replaces the package's riseTime and reads it where it replaced Hardness and used it: the same NAM001 and EST007 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden/main.ozen | * | the input names evaporationRate and waitLimit where it named nominalCutSize and Hardness: the same NAM001 with other names, and the spans' ends move (D13, S28)
- Changed output: tests/golden/estimates/names-hidden/own.ozen | * | the input declares property riseTime and reads it where it declared enum Hardness and used it as a field's type: the tree names the property, and it replaces the package's riseTime (EST007) as it replaced Hardness (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | * | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | check.emit-definitions | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | check.emit-all | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | check.mask-bindings | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | check.mask-bindings-types | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | check.mask-golden-json | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | debug.definitions | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/nominal-name.ozen | render | the input names riseTime where it named nominalCutSize, and no longer writes @allow(cutSizeKey): the same NAM001 with another name, and its span ends six columns earlier (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | * | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | check.emit-definitions | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | check.emit-all | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | check.mask-bindings | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | check.mask-bindings-types | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | check.mask-golden-json | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | debug.definitions | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/package-visible.ozen | render | the type's field names waitLimit where it named Hardness: the same NAM001 with another name, and its span ends one column later (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | * | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | check.emit-definitions | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | check.emit-all | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | check.mask-bindings | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | check.mask-bindings-types | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | check.mask-golden-json | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | debug.definitions | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | render | the action braise's parameter names the type waitLimit where it named Hardness: the same NAM001 with another name, and the spans after it on that line move one column (D13, S28)
- Changed output: tests/golden/modules/estimates-import.ozen | * | the input imports estimates.prelude.{riseTime} where it imported {Hardness}: the tree names riseTime, and the same NAM007 is reported (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | * | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | check.emit-definitions | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | check.emit-all | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | check.mask-bindings | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | check.mask-bindings-types | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | check.mask-golden-json | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | debug.definitions | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal | render | the recipe's module declares property chopSize where it declared nominalCutSize, which replaced the estimates' nominalCutSize: the bundle still drops it, which no estimate reads, the definitions name chopSize, and no EST007 estimatesOverride is reported for it (D13, S28)
- Changed output: tests/golden/bundle/estimates-nominal/recipes/soup.ozen | * | the input declares property chopSize where it declared nominalCutSize: the tree names chopSize, and the spans after the name end six columns earlier (D13, S28)

---

## 10. Risks

- **R1. Plan A changes the same tools at the same time** (D5): a rebase conflict in `ci/goals.tsv`, `scripts/` or the
  exception lists. Each task changes only its rows, by goal ID; the lint runs after each rebase; `G-DX-SURFACE` leaves
  plan A's folders out so that A's commits do not fail it.
- **R2. Plan A refuses path lines before Phase 2** (D21): the definitions' lines of §9 need the form A leaves; P2-1
  reads A's plan and tool at its start; `G-DX-DEFS` states the change either way.
- **R3. A rule lost with the concept**: a sentence of START's concept that no document holds after P3-2. `G-DX-KEPT`
  catches a lost name, `G-DOCS-EXAMPLES` a wrong example; the audit of P4-1 reads the two concepts against the
  reference; §8 hands the rest to a person. START's concept stays readable (`git show START:docs/concept.md`).
- **R4. An old commit no longer builds** (D7): a comparison against a commit before the move fails if
  `build-plain.sh` reads one path. S11's self-test pins both; `G-DX-SAME` at P1-6 builds START.
- **R5. A recipe that named a removed definition**: a project that wrote `ChocolateSauce`, `@beforeMelts`,
  `@group` on an ingredient line, or its own `nominalCutSize` relying on `EST010`, sees `NAM001`, `NAM022`,
  `TYP017` or nothing. No input of the repository does after the rewrites; the release notes of `0.9.0` (plan B2)
  name them.
- **R6. The lint costs time at every commit**: `G-DOCS-ONE-PLACE` reads five files; S58 wants under 1 s, within Q12's
  10 seconds for all commit-time goals.
- **R7. The facts move before P0-2**: plan A may land first and move line numbers of `ci/goals.tsv` and `scripts/`;
  P0-2 takes §3 again (§3.1).
- **R8. The estimates' number given twice or skipped** (D20, the review's X1): this plan takes `0.5.0`, so plan F
  takes `0.6.0` and plan B2's `0.9.0` carries `0.5.0`. `G-DX-EST-VERSION` holds the next minor of START's here, and
  plan A's `G-REPO-EST-VERSION` holds it again at `Release 0.9.0`; if A has not landed it by then, plan B2's P0-1
  adds plan 8's block as `G-SC-EST-VERSION` (B2's D3).
