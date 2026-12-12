# Judgment consistency: one verdict for every output, nothing written dropped (C2)

- Written: 2026-12-12
- Source: the review `ozen-structure-redesign.md` (outside the repository): revision 3 (R3.6), revision 5 (R5.6),
  revision 6 (R6.4.2) and revision 7 (R7.1–R7.3, the campaign of C2 and plans 2–6). Its trials for C2 are cited as
  "review c2" (`trials/campaign-r7/c2.md`, with probes in `c2-probes/`); the two safety holes moved into C2 come from
  `trials/campaign-r7/plan2.md` (P2-N1) and `plan34.md` (the bound list).
- Repository: `atsuki-seo/Ozen`, on `main`, after the release `v0.3.0`.
- Rules: `.rulesync/rules/overview.md` (layers, gates, plans, publishing), `docs/gates.md` (goals, tiers, CI, the
  comparison of outputs).

## 0. How to read this plan

- This plan changes outputs. It ends when every output that differs between the range start and `HEAD` is a line of
  §9 with its reason, and nothing else differs (`G-JC-SAME`).
- Each task ends in a command whose result decides it. The goals `G-JC-*` (§5) check only what the plan reaches;
  none of them counts decisions or lines of this file.
- §2's decisions were settled by the review (revision 7, W1–W10 and R7.3, all taken as recommended by the owner on
  2026-12-12) or, where the review left them to the start of the plan, decided here by recommendation in the
  campaign, with no question per decision: every open point was decided by recommendation at once. None is left
  open.
- An independent audit of the first draft (28 findings, all taken; §5.3, end) widened §4, §5 and §7.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **context** and a **path** are those of `scripts/compare-outputs.py` (`docs/gates.md`, "Layers and
  tables"); **the ask** is the set of outputs a run requests (`--emit`, `--format`, the command); a **written value**
  is a value that appears in the input, as opposed to one the program supplies; a **time code** is a diagnostic
  whose decision reads a time (the rows of `core/src/diag_times.def`, D12).

---

## 1. Goal and scope

**Goal.** Ozen's verdict on an input (its diagnostics, their severities and the exit status) must not depend on which
output was asked for, and a value that was written must never be dropped without a diagnostic. Today `check` builds
the schedule only for `--emit schedule` or `--emit steps` (in the CLI and in `ozni_run_json`, which the API and the
bindings call), so the schedule's errors appear or vanish with the ask; sixteen functions of `core/src/sema.c` branch
on the ask; reversed ranges are reordered in silence; a trait argument written as `Allergen<wheat>` drops the
allergen; an amount of `1/0 pcs` becomes unknown with no diagnostic; render flags given to `check` are ignored; and
the estimates data has values and keys the analysis reads differently from what it reports. This plan fixes these,
puts each rule at a gate, and lists every output it changes.

### In scope

- **U2, one verdict**: the schedule on every run of `check`, `build` and the API (D4); the ask branches of `sema.c`
  (I16); `REC007` and `--emit` (N-14); `--max-steps` and the schedule; render flags outside `render` and `--help`
  (D13).
- **U1 and U5, the core's values**: reversed ranges (N7, Q30); `menu(people: 0)` (N6); values that cannot be
  determined (N-12); supertrait arguments in `<...>` that are not read (P2-N1, W3); the elements of a bound list
  (W3); `check` without a code and with an unregistered code (N-3, Q37); the internal limits that cut in silence
  (I13, D10); one function for every written value made unknown (K37, D5).
- **U3–U5, the data of the estimates**: `EST010` on evaluated values (N-10, K38); the keys of `nominalCutSize`
  (N-11, N-13); reversed ranges in the data (C1-O2, Q31); `NAM006` with and without the package prelude (F67, K39).
- **U4, partial unknowns**: unknown times in the schedule as the interval `[0, ∞)` judged in three values (N4, Q28,
  K13).
- **Gates and cleanup with no output change**: the dead functions (N-6); a path listed twice in `layers.txt`
  (B-A13); the limits of the layer check (N-7); where each diagnostic is emitted (N-4); the fields no code reads
  (D7).
- **Documents**: retired diagnostics in the generated reference (I12, K16); what the reference does not describe
  (I14); `docs/gates.md` for the new forms of the comparison and the variants.
- **The candidate list `plans/ozen-dev-environment.md`** leaves `plans/` for a line of the index (W10, D16).

### Out of scope (why)

- **The name `--std` between the CLI and the renderer** (review c2 #10, C2-D3): it is an internal argument, read by
  the renderer as "the std phrases in DIR", consistent with `--dep` and `--project`; no user sees it.
- **The default cut sizes and the water target** (N-5, N-8): plan 2 (the vocabulary of states and effects).
- **Moving `Allergen(wheat)` to `Allergen<wheat>`**: plan 2 (its S12). C2 makes `Allergen<wheat>` an error so that
  nothing is lost in between.
- **The readability of diagnostics** (review plan56, C1–C10 but `--help`): outside the campaign's chain.
- **The version**: C2 does not change `VERSION`; its changes ship in 0.4.0 after plan 3 (Q22, W1).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase. Expected outputs and the code that produces them are separate commits
  (`G-REPO-SEPARATION`); a new test fails at the parent of the commit that makes it pass (`G-REPO-RED-FIRST`).
  (2026-12-12, settled by the repository's rules.)

### D2. Version [decided]

- **Decision:** unchanged (`0.3.0`). (2026-12-12, settled: W1 released 0.3.0 before C2; Q22 puts C2's changes in
  0.4.0, published after plan 3.)

### D3. Goal prefix, range start and the list of changed outputs [decided]

- **Decision:** the goals are `G-JC-*`; the range start is the commit of the tag `v0.3.0`, recorded in §9; the
  changed outputs are the `- Changed output:` lines of §9, read by the command of `G-JC-SAME` in §5 (run by hand,
  so no gate reads this file, `G-REPO-NO-PLAN-DEPS`). (2026-12-12, settled: R7.1's table and the form of the
  estimates rest plan.)

### D4. The schedule on every run, and its infos stay [decided]

- **Decision:** `check`, `build` and `ozni_run_json` (the API of `recipe_build`, which the bindings call) build the
  schedule on every run, whatever `--emit`, `--format` and `-k`; the schedule's infos (`SCH009`, `ASM007`, `SCH003`,
  `SCH008`) are reported like any diagnostic, and only the printing of the schedule follows the ask. (2026-12-12, W6
  as recommended: option A of review c2 D1.)
- About 570 check contexts gain infos only. `G-JC-SAME` accepts them through lines whose reason says
  `info-only CODES:`, which `scripts/compare-outputs.py` checks: the new output is the old one plus info diagnostics
  of those codes (S3).
- Rejected: moving the schedule's infos out of the diagnostics (option B: 46 changes but four codes change meaning);
  building the schedule only with `-k` (option C: N-2 and N-14 stay).

### D5. Written values made unknown go through one function [decided]

- **Decision:** a static rule (K37 in the form of W7). Every place in the core's check layer that turns a written
  quantity, time or size into an unknown calls `ozni_sema_unknown(s, span, code, args)`, which reports the given
  diagnostic (`TYP012` for a unit it does not know, `TYP034` for a value it cannot determine, others as the site
  needs) and returns the unknown; a written value gets exactly one such diagnostic. A lint goal `G-CORE-UNKNOWNS`
  finds the other ways of making an unknown (`known = false`, a zero-initialised quantity or time returned as a
  value) in `core/src` outside that function, and wants 0 apart from the lines of `scripts/unknown-exceptions.txt`,
  each with its reason; a line that matches nothing fails. The analysis (`estimate*.c`) is outside this rule: its
  data is not a written value of the recipe, and it reports its own `EST` codes. (2026-12-12, W7 as recommended: the
  JSON IR has no positions and shows an unknown as a missing key, so the form of Q58, which read the IR in CI,
  cannot tell "not written" from "written and dropped".)

### D6. Supertrait arguments in `<...>` and the bound list [decided]

- **Decision:** a supertrait of a declaration written with `<...>` arguments that the core does not read is an
  error `TYP035` (`traitArgumentIgnored`) at the arguments, whatever the trait; `<...>` on a type of a parameter or
  of a food (`Food<Peelable, …>`, `Buri<back>`) keeps its meaning, and `Allergen(wheat)` keeps working. A list of
  foods bound with `let` that ends a dish is the dish's result element by element, so each element is checked as a
  result is (no `LIN005`, `SAF001` for raw meat); a list used later keeps working as a list. (2026-12-12, W3 as
  recommended; P3-3 found that combining the list at the `let` breaks `let xs = [...]` followed by `combine(xs)`,
  so the list stays a list.)

### D7. Fields that no code reads [decided]

- **Decision:** they stay. `scripts/unread-fields.txt` lists each of them with the plan that will read it or the
  reason it is kept for people; a lint goal `G-CORE-UNREAD-FIELDS` fails on an unread field that is not listed and
  on a listed field that some code reads. (2026-12-12, C2-D4 as recommended in R7.3.)

### D8. `check` without a code and with an unregistered code [decided]

- **Decision:** both are an error of the definitions, `TYP036` (`checkCode`), at the `check`, in a type, a kitchen
  form or the std, through `check` and `debug std-check`. The examples and goldens that use a `check` without a code
  get one. (2026-12-12, C2-D5 as recommended in R7.3; Q37.)

### D9. Reversed ranges, undetermined values, `people: 0` and the new codes [decided]

- **Decision:** a written range whose low end is above its high end, after both ends are in one unit, is an error
  `TYP033` (`reversedRange`) and is not reordered; a reversed range in the estimates data is a warning `EST011`
  (`reversedData`) and the food is treated as having no data for that value. An amount or size whose value cannot
  be determined (a division by zero, a unit whose factor is not positive) is an error `TYP034`
  (`undeterminedValue`). `menu(people: 0)` is `TYP012`, as `servings: 0` and `cooks: 0` are. The registry gains,
  in this order: `OZNI_DIAG(TYP033, TYP, reversedRange, ERROR)`, `OZNI_DIAG(TYP034, TYP, undeterminedValue, ERROR)`,
  `OZNI_DIAG(TYP035, TYP, traitArgumentIgnored, ERROR)`, `OZNI_DIAG(TYP036, TYP, checkCode, ERROR)`,
  `OZNI_DIAG(MAC005, MAC, internalLimit, ERROR)`, `OZNI_DIAG(EST011, EST, reversedData, WARNING)`,
  `OZNI_DIAG(EST012, EST, cutSizeKey, WARNING)`, each with its name in `core/tests/diag-names.txt`, messages in
  `phrases/en.ftl` and `ja.ftl`, and argument kinds in `renderers/lib/names.mjs`. (2026-12-12, Q30, Q31, Q50 and
  R7.3's C2 row; names and severities decided by recommendation in the campaign.) The audit of P6-3 found reversed
  ranges in a `takes` line, a property, a ranged type and a recipe parameter that held in silence; every range
  written from high to low in a user file is `TYP033`, except the data of the estimates (`estimates` sections and
  tables such as `nominalCutSize`, `EST011`) and the marks of a record (their own `REC` codes). (Decided by
  recommendation in the campaign, 2026-12-13.)

### D10. The internal limits [decided]

- **Decision:** P1-5 counts the fixed arrays of the core into §3.1 (review r5 counted 40 sites; text buffers of a
  bounded number are not limits), and P3-5 reads each as §3.1 says. A limit in the schedule or output layers goes (its array grows from the arena),
  so `MAC005` is reported only from the check layer, the layer of `MAC` in `core/src/diag_layers.def`. A limit of
  the check layer either goes the same way or stays as a row of `core/src/limits.def` (name, value), and reports
  `MAC005` naming the row one above it; each row has goldens `limits/internal-NAME-exact` and
  `limits/internal-NAME-over`, which `scripts/check-limit-pairs.py` checks against the rows. (2026-12-12, R7.3's C2
  row; the layer and the table decided by recommendation: no new layer exception.)

### D11. The data of `nominalCutSize` and `EST010` [decided]

- **Decision:** `EST010` is decided on the evaluated value, by one function that both the check of the data and the
  estimate call (K38): a size is usable when it is a length, or a range of lengths, whose low end is above 0 and not
  above its high end. A key of `nominalCutSize` that is not a cut style of the prelude, a repeated key, or a
  same-named entry that is not a property is a warning `EST012` (`cutSizeKey`), whose message names the value that
  is used (the later one for a repeated key). `NAM006` of the core does not depend on the package prelude.
  (2026-12-12, Q50, Q51; N-13 is left to N-11 as the review decided.)

### D12. Unknown times in the schedule [decided]

- **Decision:** a step whose time is unknown (estimates off, or no data) gets the interval `[0, ∞)`, and each check
  of the schedule is judged in three values (review §1.3): violated for every value keeps the diagnostic's default
  severity; violated for some values is reported as an info; satisfied gives nothing. `--strict` raises such a
  "possibly violated" info to a warning; `--deny`, `--warn` and `--allow` act on the code after that, as for any
  diagnostic. The three values are found by making the schedule twice, with the unknown times at 0 and at a bound far
  beyond any written time: a diagnostic of both runs holds for every value, one of a single run for some. A time code
  (a diagnostic whose decision reads a time: the rows of `core/src/diag_times.def`) whose values differ between the
  two runs, or that only the far run gives, is not reported: its value is not known, and `SCH012` names the unknown
  time. The printed schedule is the run at 0. The checks that do not read a time give the same diagnostics, with the
  same severities, with the estimates on and off: the estimates lower only the time codes of a dish whose times they
  estimate (before, every schedule code). `scripts/check-estimates-layer.py` and the monotonic property read the same
  table. (2026-12-12, Q28; the strict rule and the list decided by
  recommendation in the campaign: today `--strict` only raises the `strict` group of the prelude, which has no
  schedule code; the two runs, the far bound and the lowering of the time codes only decided in P5-1 by recommendation
  in the campaign, because the scheduler has no interval arithmetic.) The list came in P2-3 as
  `scripts/time-codes.txt`, when the schedule on every run made the critical path, the provisional times and the serve
  and use within a time differ between the estimates on and off; P5 moved it into the core, and the estimates layer
  check no longer leaves out the other schedule codes of a step that lost its time, nor reads the schedule layer for
  them. The washes (`SCH006`, `SCH007`) joined the list at the P5 gate: whether a wash is inserted or a stain left
  depends on the order of the steps, which the times decide, and a sample whose order changed with the estimates off
  showed it (decided by recommendation in the campaign). The same gate found that a time code given only by the run
  at 0 was hidden, against this decision; it is now reported as possible. The audit of P6-3 refined it (decided by
  recommendation in the campaign, 2026-12-13): the far bound is 10,000,000 s, or beyond twice the end of the run at
  0 when that is longer, so a written time never passes it; only the codes of the schedule and the time codes are
  judged across the runs, so a budget that runs out (`MAC001`) stays an error; `--strict` raises a possible
  diagnostic only up to its default severity, so a possible info stays an info and is never above the same code
  that holds for every value; a time code that only the run at 0 gives at a place where the far run gives the same
  code with other arguments is matched by its arguments; one that only the far run gives is kept hidden, so an
  `@expect` of it is fulfilled with the estimates on and off. The estimates lower a time code after `--deny` and the
  other levels, as before this plan: an estimated time never makes an error. The report of an `[unstated]` time
  stays in the check layer, with an exception for plan 2 in `scripts/layer-exceptions.txt`; this plan moved the
  report of an `until:` time without data.

### D13. Flags a command does not read, and `--help` [decided]

- **Decision:** a flag of the `render:` line of the usage (`--kind`, `--lang`, `--dialect`, `--stage`) given to
  another command is a usage error `cli: FLAG applies to render only`, exit 2; `-o`/`--output` is accepted by
  `render`, `bundle` and `unbundle` only (`cli: --output applies to render, bundle and unbundle only`). Today they are
  accepted and do nothing. `ozen --help`, `ozen -h` and `ozen COMMAND --help` print the usage to standard output and
  exit 0; `ozen` with no argument keeps printing it to standard error with exit 2. (2026-12-12, decided by
  recommendation in the campaign; reason: a flag that is read and ignored is the U5 fault in the CLI, and the usage
  text is already there.) `init` and `unbundle` read `--help` as the other commands do (found by the audit of P6-3).

### D14. Retired diagnostics in the reference [decided]

- **Decision:** `tools/refgen/refgen.py` reads `core/tests/diag-retired.txt` and writes a retired code as one line
  in a section "Retired codes", never as a live diagnostic; `--check` fails when a retired code is shown live, and
  the check of `scripts/rules_docs.py` wants one `## CODE` heading per registered code that is not retired.
  (2026-12-12, R7.3's C2 row.)

### D15. The limits of the layer check (N-7) and where a diagnostic is emitted (N-4) [decided]

- **Decision:** `scripts/check-layers.py` gets a rule "a diagnostic code is reported only from a file of its layer
  in `core/src/diag_layers.def`", with the sites that differ today as lines of `scripts/layer-exceptions.txt`; the
  check accepts the plan marks of the plans of the campaign (`C2`, `P2`–`P5`), and each such line names the plan that
  moves the site. The codes appended by this plan have no exception line. Of the four limits of the layer check (an
  edge through a table of data, an output request read under another name, text passed through an argument, a
  diagnostic chosen through a variable), each that a rule can catch gets one with a failing self-test case
  `layers-limit-NAME`, and each that it cannot is named in `core/README.md` (Layers) with the reason.
  `scripts/check-estimates-separate.py` reads `core/src/estimate_req.h` too (B-A6). (2026-12-12, decided by
  recommendation in the campaign; reason: moving the emitting sites is plan 2's restructuring of states and effects,
  and the rule with named exceptions stops new ones now.)

### D16. The candidate list of development environments [decided]

- **Decision:** `plans/ozen-dev-environment.md` leaves `plans/` for a line of `plans/README.md` (Goals and Range:
  "—"), with `scripts/japanese-allowed.txt`, the overview's two mentions and the paragraph of `plans/README.md`
  updated, in the commit that starts this plan. `plans/ozen-authoring-support.md` stays. (2026-12-12, W10 as
  recommended: the dev setup plan carried it out.)

### D17. Checks written in a type [decided]

- **Decision:** every `check` of a type that does not hold is reported, also when two of them fail at the same
  place. A `check` whose condition is not a comparison by `<`, `<=`, `>` or `>=`, or whose word after `else` is
  not `warn`, `info` or `error`, is an error `TYP037` (`checkForm`) at the check, with the check's name and what was
  written, and is not judged. The category of a package's check code (`book:TYP901`) is the three letters after the
  package name, in the JSON and for `--allow`, `--warn` and `--deny`. The registry gains
  `OZNI_DIAG(TYP037, TYP, checkForm, ERROR)` after the seven lines of D9. (Decided by recommendation in the
  campaign, 2026-12-13: the draft of the reference for P6-2 found that the second failed check was dropped, that
  `==`, `and` and `kitchen.has(Oven)` held in silence, and that `else nosuch` was an error with no word about it;
  each is a written thing dropped in silence, the subject of this plan. A boolean condition such as
  `kitchen.has(Oven)` is left to a later plan: today the core judges only comparisons.) A check whose values cannot
  be found (`kitchen.nosuch.capacity`) or are of two dimensions is `TYP037` too (the audit of P6-3), unless a limit
  of the run was reached first.

---

## 3. Facts (2026-12-12, at the range start)

- The product is unchanged from `eb381bd0`, where review c2 took its facts (A4 and the release commit touched only
  `scripts/`, `ci/`, `.github/`, `plans/` and the overview). The 21 product items and the 8 missing gates of review
  c2 §2 reproduce as written there.
- Goldens: 53 folders under `tests/golden`, 1262 runs pass; 770 of them run `check`. With `--emit schedule` added,
  570 change their diagnostics: 567 by infos only (`SCH009` 724 lines, `ASM007` 100, `SCH003` 13, `SCH008` 6), and
  three by more: two `SCH010` warnings, one `MAC001` (`limits/steps-exact`), one `REC007` (`record/position-plate`).
- The schedule is built on request in three places: `cli/src/main.c` `text_run` sets `in.set.schedule` only for
  `--emit schedule` or `steps`; `core/src/check.c` `ozni_run_text` and `ozni_run_json` choose `OZNI_OUT_SCHEDULE`
  only then. `build` calls `json_run` twice (`emit` 0 for `diagnostics.json`, then `schedule`).
- `scripts/layer-exceptions.txt` has 16 `ask` lines in `sema.c`, all marked C2; `scripts/check-layers.py` accepts
  only the mark `C2` (`PLANS`).
- `scripts/check-estimates-layer.py` `expected_off` leaves the codes of the schedule layer out of the comparison when
  a step lost its time, so `G-API-ESTIMATES-LAYER` passes today with N4.
- `scripts/rules_docs.py` wants as many `## CODE` headings in `reference/diagnostics.md` as registered codes,
  retired ones included.
- The registry has `TYP001`–`TYP032`, `MAC001`–`MAC004`, `EST001`–`EST010`; codes are appended
  (`G-CORE-DIAG-APPEND`). `MAC` belongs to the check layer.
- `ingredient UdonB : Noodle, Allergen<wheat>` gives no diagnostic and no allergen; `sema.c` looks for the text
  `Allergen(` and `defcheck.c` skips the `<...>` of a supertrait (plan2 probes 26–28).
- `let m = [pork, rice]` keeps only the first element: the pork gives `LIN005` and no `SAF001` (plan34 probe
  `01-finish/d`).
- `check`, `build` and `debug` accept `--kind`, `--lang`, `--dialect`, `--stage` and `-o` and ignore them;
  `ozen --help` is `cli: unknown option: --help`.
- `--strict` raises the diagnostics of the prelude's group `strict` (`vagueAmount`) to errors (`core/src/levels.c`).
- `record/position-plate`: without the schedule, `REC007` reports line `step 3` uncovered although the second plate
  carries `@source(step: 3)`; with the schedule the plate counts. The run with the schedule is right.
- Nine rows of the field tables have no reader outside the `.def` files: `structural` (ingredient, action),
  `refuse` (ingredient, part), the four source fields (`title`, `publisher`, `url`, `retrieved`) and
  `heating.direct`. The prelude's `diameter` and `workSpots` are not read by the core either; they are fields of std
  types, not rows of the tables, and plans 3–4 read them.
- `renderers/lib/names.mjs` `ARG_KINDS` names the argument kinds of each diagnostic; nothing checks that it covers
  the registry.
- The not-run goals of `scripts/goals.sh --push-local` on this machine are the 11 lines of §9 (tools of CI only).

### 3.1 To confirm at the start of a phase

- P3-5 read 121 sites (fixed arrays, name buffers and depth guards; the table is kept outside the repository,
  `trials/campaign-r7/limits-inventory.md`). Decided by recommendation in the campaign: the 12 rows of
  `core/src/limits.def` (typeDepth 32, which unifies guards of 16 and 32; containsDepth 8; aliasDepth 8; makeDepth 16;
  unitDepth 256; dimensions 16; actionParams 32; recipeParams 32; actionVariants 32; diners 64; allergens 16;
  combineItems 64) report `MAC005` once per run, with no position; they cover the silent drops that touch safety
  (diners, allergens) and the recursions without a cycle diagnostic (types, `make`, units, aliases, `contains`).
  The remaining arrays and name buffers, which drop output text or long names but no verdict of safety, are left to a
  later plan and listed in that file. Before: P1-5 counted the fixed arrays of 8 or more elements that are not text: 73 declarations (`sema.c` 49,
  `record_out.c` 5, `bundle.c` 4, `sema_int.h` 4, `plan.h` 3, `resolve.c` 3, `defcheck.c` 2, `ir_out.c` 2, `sched.c`
  1). P3-5 reads each: an array that a guard fills only up to its size and then skips in silence is a limit; one in
  the schedule or output layer, or in the driver (`bundle.c`), grows from the arena; one in the check layer grows
  from the arena or becomes a row of `core/src/limits.def`. The rows of `limits.def` and the arena arrays are the
  record of the choice; an array that no input can fill past its size (bounded by another limit) is left with a
  comment that names that limit.
- P5-1: `core/src/sched.c` has no interval arithmetic, so a step whose time is `[0, ∞)` is placed twice, at 0 and at a
  far bound (10,000,000 s); `core/src/plan.c` compares the diagnostics of the two runs (D12).

---

## 4. Behaviour

### 4.1 One verdict (U2)

- **S1** `ozen check` builds the schedule on every run; the diagnostics of the schedule appear with and without
  `--emit schedule`, `--emit steps` and `-k`.
- **S2** For every golden input that `check` reads, the diagnostics (code, severity, position) and the exit status
  are the same for no `--emit`, each kind of `core/src/emit.def` alone, and all kinds together, for `--format text`,
  `json` and `sarif`, and, for an input with an entry, for `build` of that entry (`G-API-EMIT-SAME`).
- **S3** `recipe_build` of the API gives the same diagnostics with `emit` 0 and with `emit` schedule (unit test
  `api-emit-same`).
- **S4** `scripts/check-emit-same.py` reads the kinds of emit from `core/src/emit.def` and fails when that file has a
  kind it does not run.
- **S5** `scripts/compare-outputs.py --changed` accepts a line whose reason starts with `info-only CODE[,CODE…]:` for
  a pair only when every differing part of the new output (standard output, a written file such as
  `diagnostics.json`, the SARIF rules and results) equals the old part once the info diagnostics of those codes and
  their counts are removed; otherwise the pair is reported as `differ`.
- **S6** An `info-only` line whose pair does not differ is stale; a line with the context `*` applies to every
  context of its path, a line with the path `*` to every path of its context, and `* | *` to every pair; the most
  specific line that names a pair is the one applied. In a summary JSON with no diagnostics (`out/index.json` of
  `build`), an `info-only` line accepts only a larger `infos` count.
- **S7** No function of `core/src/sema.c` reads the ask: `scripts/layer-exceptions.txt` has no `ask` line, and the
  layer check knows the request fields `steps`, `requires`, `ir_print`, `schedule`, `record_print` and `ir_keep`.
- **S8** `ozen check --record` on `record/position-plate` gives no `REC007` for `step 3`, with and without
  `--emit schedule` (N-14).
- **S9** `--max-steps N` counts the same steps for every ask, the schedule's included; `limits/steps-exact` passes at
  its limit (47 since the schedule is built on every run; 9 before) and fails one below it, with and without
  `--emit schedule`.
- **S10** `ozen check --lang ja FILE`, `ozen build --lang ja`, `ozen debug ir --lang ja FILE` and `check` with
  `--kind`, `--dialect` or `--stage` print `cli: FLAG applies to render only` and exit 2.
- **S11** `ozen check -o FILE` prints `cli: --output applies to render, bundle and unbundle only`, exits 2 and writes
  no file.
- **S12** `ozen render --lang ja --kind recipe FILE` and `ozen bundle -o FILE` behave as before.
- **S13** `ozen --help`, `ozen -h`, and `--help` after `init`, `check`, `build`, `render`, `bundle`, `unbundle`, `debug`
  print the usage to standard output and exit 0.
- **S14** `ozen` with no argument prints the usage to standard error and exits 2.
- **S15** The diagnostics of each entry's `diagnostics.json` written by `build` are those of `check --entry` with the
  same options. (Decided by recommendation in the campaign: `build` keeps two runs per entry, one for
  `diagnostics.json` and one for `schedule.json`; `G-JC-TIME` bounds the cost.)

- **S75** A failed allocation anywhere in a run, through the context's allocator or the arena, makes the run
  report `MAC004` (`G-CORE-OOM`, which fails every allocation of every golden in turn).
- **S76** The monotonic property (`tests/props/monotonic.py`, `G-CORE-PROPS`) leaves out the time codes and the
  infos of the schedule: a kitchen or options may change the times and the plan a schedule chooses.

### 4.2 The core's values (U1, U5)

- **S16** A written amount range whose low end is above its high end (`300..100 g`) gives `TYP033` (error) at the
  range, and the IR does not hold the range reordered.
- **S17** A written time range whose low end is above its high end (`5 min..3 min`) gives `TYP033` at the range.
- **S18** The ends are compared in one unit: `1 kg..300 g` and `1 h..30 min` give `TYP033`; `300 g..1 kg` does not.
- **S19** A reversed size range (`cut(x, dice, size: 5 mm..3 mm)`) gives `TYP033`.
- **S20** A range whose ends are equal (`100..100 g`) gives no `TYP033`.
- **S21** `menu(people: 0)` gives `TYP012` at the value; `menu(people: 1)` gives none.
- **S22** An amount whose value cannot be determined (`onion: 1/0 pcs`, `water: 1/0 ml`) gives `TYP034` (error) at
  the value.
- **S23** A size whose value cannot be determined (`cut(roughChop, 1/0 mm)`, a unit with a factor that is not
  positive) gives `TYP034` at the value.
- **S24** A written value gets one diagnostic: `1 zed` gives `TYP012` and no `TYP034`.
- **S25** `ingredient UdonB : Noodle, Allergen<wheat>` gives `TYP035` (error) at `<wheat>`.
- **S26** A supertrait other than `Allergen` with `<...>` (`Noodle<x>`) gives `TYP035`.
- **S27** `ingredient UdonA : Noodle, Allergen(wheat)` gives no diagnostic, and a menu for a person allergic to wheat
  that uses it gives `SAF004`.
- **S28** `<...>` on the type of a parameter or a food (`Food<Peelable>`, `Buri<back>`) gives no `TYP035`.
- **S29** A list of foods bound with `let` that ends a dish (`let both = [diced, pork]`) is the dish's result element
  by element: no `LIN005` for `pork`, and raw pork in it gives `SAF001`.
- **S30** A bound list of one element ends a dish in the same way; an empty bound list holds no food; a list inside a
  bound list is `TYP015`.
- **S31** A `check` without a code in a type gives `TYP036` (error) at the `check`.
- **S32** A `check` without a code in a kitchen form gives `TYP036`.
- **S33** A `check` of the std without a code or with a code that is not registered gives `TYP036` in
  `debug std-check`, where the std's definitions are checked; the bundled std gives none (`G-STD-CHECK`).
- **S34** Each row of `core/src/limits.def` reports `MAC005` (error) naming the row and its value, with the input one
  above the limit, and none at the limit; it is reported once per run.
- **S35** The 65th item of a combination, the 65th diner of a choice and a 17th allergen of one food report `MAC005`
  instead of being dropped; the allergens of a food are collected without duplicates, and the IR lists up to 16 of
  them.
- **S36** Outside `ozni_sema_unknown`, no code of `core/src` but the analysis marks a quantity unknown (`.known =
  false`, or a stored or returned quantity reset to `(ozni_qty){0}`), except the lines of
  `scripts/unknown-exceptions.txt`, each with its reason (`G-CORE-UNKNOWNS`).
- **S37** `ozni_sema_unknown` reports a diagnostic on every call.
- **S38** `scripts/check-unknowns.py` reports a zero-initialised quantity returned as a value, and an exception line
  that matches nothing.

- **S84** A range written from high to low in a `takes` line, a property, a ranged type or a recipe parameter is
  `TYP033`; one in the data of the estimates or in the marks of a record is not.
- **S85** Every row of `core/src/diag_times.def` is a live code of the registry (`G-CORE-DIAG-REGISTRY`), and the
  limits of `core/src/limits.def` fit the bits of the mark of a limit hit (a `static_assert`).

### 4.3 The data of the estimates (U3–U5)

- **S39** In `nominalCutSize`, `2..0 mm`, `0.5..0 mm`, `0 mm..5 mm`, `1/0 mm` and a size in a unit whose factor is
  not positive each give `EST010`, and the estimate does not use them.
- **S40** `3 mm..5 mm` and `3 mm..3 mm` in `nominalCutSize` give no `EST010`, and the estimate uses them.
- **S41** One function decides whether a value is usable as a cut size; it has exactly two callers, the check of the
  data and the estimate (a rule of `scripts/check-layers.py`, `G-CORE-LAYERS`).
- **S42** A key of `nominalCutSize` that is not a cut style (`roughchop`) gives `EST012` (warning).
- **S43** A key written twice gives `EST012`, whose message names the later value as the one used; the estimate uses
  the later value.
- **S44** A same-named entry that is not a property gives `EST012`.
- **S45** A reversed range in the estimates data (`5..3 min`) gives `EST011` (warning), and the food has no data for
  that value; `3..3 min` gives no `EST011`.
- **S46** `NAM006` of the core is the same with and without `nominalCutSize` in the package prelude: the core no
  longer reads the estimates package for `NAM006`, and the analysis reports a user's definition named like one of
  that package as `EST007` (decided by recommendation in the campaign: `EST007` already names an override of the
  package's data).
- **S47** `scripts/check-estimates-layer.py --make-variants` writes the packages `no-nominal` and `typo-key` too, and
  the core's diagnostics of every golden input are the same with them as with the bundled package
  (`G-API-ESTIMATES-LAYER`).

### 4.4 Gates and cleanup (no output changes)

- **S48** `ozni_rat_is_int` and `ozni_project_find_module` are gone from `core/src`.
- **S49** `scripts/check-layers.py` reports a path listed twice in `scripts/layers.txt`, with the same layer or with
  another.
- **S50** `scripts/check-layers.py` reports a diagnostic code reported from a file outside its layer of
  `core/src/diag_layers.def`, except the lines of `scripts/layer-exceptions.txt`.
- **S51** No line of `scripts/layer-exceptions.txt` names a code appended by this plan.
- **S52** `core/README.md` (Layers) names each of the four limits of the layer check that has no rule, with its
  reason; each that has a rule has a failing self-test case.
- **S53** `scripts/check-estimates-separate.py` reads `core/src/estimate_req.h`.
- **S54** `G-CORE-UNREAD-FIELDS` fails on a field of `core/src/fields.def` or `estimate_fields.def` that no code
  outside the `.def` files reads and that `scripts/unread-fields.txt` does not list.
- **S55** `G-CORE-UNREAD-FIELDS` fails on a listed field that some code reads; at the end of P1-5 the list has the
  nine fields of §3.
- **S56** `scripts/check-limit-pairs.py` checks the four CLI limits as today, and for each row of
  `core/src/limits.def` that its two goldens exist, that the `-exact` one gives no `MAC005` of the row and the `-over`
  one does, and that no `limits/internal-*` golden names a missing row.

### 4.5 Partial unknowns (U4)

- **S57** With `--estimates off`, a check of the schedule that does not read a time (such as `SCH005`) gives the same
  diagnostic, with the same severity, as with the estimates on; the estimates lower only the time codes.
- **S58** With an unknown time, a check of the schedule violated for every value of `[0, ∞)` keeps its default
  severity.
- **S59** With an unknown time, a check violated for some values only is an info.
- **S60** With `--strict`, a possible diagnostic whose default is a warning or an error is a warning, and one whose
  default is an info stays an info; `--deny CODE` makes it an error.
- **S61** `scripts/check-estimates-layer.py` leaves out of the comparison of the estimates on and off, and of the
  variants, only the time codes of `core/src/diag_times.def`.
- **S62** A time code whose value the two runs do not agree on, or that only the far run gives, is not reported.
- **S81** A written time longer than 10,000,000 s does not make the far run near: the far run is beyond it.
- **S82** A budget that runs out in either run is an error (`MAC001`), exit 1.
- **S83** An `@expect` of a time code that the runs leave unknown is fulfilled, with the estimates on and off.
  (Decided by recommendation in the campaign: with the schedule built on every run (D4) the comparison of S61 covers
  K13, so no separate `--partial` comparison is added.)

### 4.6 Documents

- **S63** `reference/diagnostics.md` and `reference/ai-guide.md` show each code of `core/tests/diag-retired.txt`
  only under "Retired codes".
- **S64** `tools/refgen/refgen.py --check` fails when a retired code is shown as live.
- **S65** `reference/diagnostics.md` has one `## CODE` heading per registered code that is not retired
  (`scripts/rules_docs.py`).
- **S66** `reference/` names every mode of `ozen debug` in the usage, every built-in function of
  `core/src/builtins.def`, every annotation of `core/src/annotations.def`, and the form of `check` in a type
  (a subcommand of `scripts/rules_docs.py` in `G-DOCS-REFERENCE`).
- **S67** `core/src/diag_codes.def` holds the seven lines of D9 and the line of D17, `core/tests/diag-names.txt` their names, and
  `phrases/en.ftl` and `ja.ftl` a message for each (`G-STD-PHRASES`, `G-CORE-DIAG-REGISTRY`).
- **S68** Every name of the registry has an entry in `ARG_KINDS` of `renderers/lib/names.mjs`, and the renderer's
  text of each new code reads its arguments in English and Japanese (`G-REND-TESTS`).
- **S69** The message of `EST012` for a repeated key names the later value, in English and Japanese.
- **S70** `docs/gates.md` describes the `info-only` lines, the variants `no-nominal` and `typo-key`,
  `core/src/diag_times.def` and the new goals; `cli/README.md` describes `--help` and the render flags.
- **S71** The example of a `check` in `docs/concept.md` writes a code, and the text says a `check` without one is
  `TYP036`. (Decided by recommendation in the campaign: `docs/concept.md` is not one of the documents whose examples
  `G-DOCS-EXAMPLES` runs, and its example is a fragment of a type.)

### 4.7 Boundaries

- **S72** `schemas/`, `bindings/`, `VERSION`, `stdlib/package.ozen` and the `.ozen` files of `estimates/` do not
  change in the range.
- **S73** Every output that differs between the range start and `HEAD` is a `- Changed output:` line of §9, and
  every such line differs (`G-JC-SAME`).
- **S74** `build` of `samples/` and of the largest golden input takes at most 1.5 times as long at `HEAD` as at the
  range start, and `build` of `samples/T2` with the estimates off, which makes the schedule twice, at most 3 times
  as long as with them on at the range start (`G-JC-TIME`).

### 4.8 The changed outputs (predicted; §9 holds the lines)

| Golden or context | Change | S items |
| --- | --- | --- |
| every context that builds a schedule (806 goldens; `samples/`; `build`, its `index.json` and `build.sarif`; the `debug` paths) | infos of the schedule added (`ASM007`, `SCH003`, `SCH006`, `SCH007`, `SCH008`, `SCH009`, `SCH010`), as one `* \| * \| info-only` line | S1, S5 |
| 11 contexts: `defs/annotation-args`, `estimates/schedule-kept`, `-lowered`, `-per-dish`, `sched/capacity-impossible`, `serve/fridge-capacity-when-written`, `missed-json`, `serve-within-missed`, `use-within-missed`, `-json`, `-no-delay` | the schedule's warnings and errors (`SCH005`, `SCH010`, `SCH011`) appear without `--emit`; the exit status of `check` and `build` can change | S1, S2 |
| `record/position-plate`, `record/position-plate-coverage` | no `REC007` for the line of a plate with `@source` | S8 |
| `stages/definitions-first` (`bundle.unbundle`) | the bundle of a folder with errors holds the diagnostics, two infos more | S1 |
| `limits/steps-exact` | its input moves to `--max-steps 47`; no output changes | S9 |
| every context: the paths of the definitions (`check.emit-definitions`, `check.emit-all`, the three masks, `debug.definitions`, `render`) | the registry gains each code this plan appends | S67 |
| `args/range-units-steps`, `args/range-reversed-*` | `TYP033` at a written range from high to low | S16–S19 |
| `people/zero`, `people/make-unfit` | `people: 0` is `TYP012` at the written value | S21 |
| `quantity/undetermined-amount`, `quantity/undetermined-size` | `TYP034` | S22, S23 |
| `safety/allergen-angle`, `safety/trait-angle-other` | `TYP035` | S25, S26 |
| `linear/bound-list`, `linear/bound-list-edges` | a bound list that ends a dish is its result | S29, S30 |
| `defs/check-no-code`, `kitchen/check-no-code` | `TYP036` at a `check` without a code | S31, S32 |
| `limits/internal-*-over`, `limits/internal-allergens-exact` | `MAC005` one above each row of `limits.def`; 16 allergens in the IR | S34, S35 |
| `estimates/cut-size-*`, `estimates/data-reversed` | `EST010` on evaluated values, `EST011`, `EST012` | S39–S45 |
| `decl/enum` (and `decl/menu`, `decl/recipe` through `build`), `estimates/cut-size-values`, `estimates/cut-size-not-record` | an override of a definition of the estimates package is `EST007` of the analysis, not `NAM006` | S46 |
| the paths that print a schedule, for about 100 goldens with an unknown time | the schedule is made, with the unknown steps at 0 | S57, D12 |
| `estimates/schedule-lowered-wash`, `record/schedule-none-serve-within`, `sched/unknown-time-*` | the estimates lower only the time codes; a check that holds for every value keeps its severity; a possible one is an info | S57–S60 |
| `args/range-units-steps` | `5 min..3 min` gives `TYP033` | S17 |
| `kitchen/check-fuel`, `defs/kitchen-forms` | the inputs get a code for their `check` (`check-fuel` moves its fuel column) | S31, S32 |
| goldens with `--estimates off` (about 24 inputs) | the schedule's diagnostics that do not read a time appear | S57–S60 |
| new goldens (about 40–50) | one or more per new rule above | S8–S47 |
| `<global> usage`, the CLI with render flags | the usage gains `--help`; render flags outside `render` exit 2 | S10–S14 |
| `defs/name-builtins`, the registry in the definitions | `kitchen.has(Oven)` as a check is `TYP037`; the registry gains `TYP037` | S78, S67 |

### 4.9 Checks written in a type

- **S77** Two checks of one type that fail for the same options are both reported.
- **S78** A check whose condition is not a comparison by `<`, `<=`, `>` or `>=` is `TYP037` with the check's name and
  the written operator or condition, and is not judged.
- **S79** A check whose word after `else` is not `warn`, `info` or `error` is `TYP037` with that word.
- **S80** The JSON `category` of a package's check code is the three letters after the package name, and
  `--allow TYP` and `--deny TYP` act on it.
- **S86** A check whose values cannot be found or are of two dimensions is `TYP037`.

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6. The last run of `G-JC-SAME`, `G-JC-SURFACE` and `G-JC-TIME` is before the commit that moves this file out of
`plans/` (P6-4).

| ID | Command | Passes when |
| --- | --- | --- |
| `G-JC-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-JC-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are the 11 of §9 |
| `G-JC-CI` | `scripts/check-ci-green.sh --sha "$(git rev-parse HEAD)" --ref refs/heads/main --wait 2400`, then `gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)"` | both report success for the pushed SHA (for a push of `plans/` only, the `agents.yml` run alone) |
| `G-JC-SAME` | the block below | last line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale` (S73) |
| `G-JC-NO-ASK` | `grep -c '^ask' scripts/layer-exceptions.txt` | `0` (S7) |
| `G-JC-SURFACE` | `git diff --stat START HEAD -- schemas bindings VERSION stdlib/package.ozen 'estimates/*.ozen'` | empty (S72) |
| `G-JC-TIME` | the block below | `time: ok` (S74) |

```bash
JC=plans/ozen-judgment-consistency.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$JC")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null

# G-JC-SAME (S73)
sed -n 's/^- Changed output: //p' "$JC" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --changed "$w/changed.txt" "$w/base/ozen" "$w/new/ozen" tests/golden samples | tail -n 1

# G-JC-TIME (S74): 5 runs each of build on samples/T1, of check on the largest golden input at the range start, and
# of build on samples/T2 with the estimates off (two runs of the schedule) against the range start with them on
# (one run); best time of each
big=tests/golden/menus/output-contains.ozen
t() { python3 -c 'import subprocess,sys,time
b=min((lambda s:(subprocess.run(sys.argv[1:],capture_output=True),time.perf_counter()-s)[1])(time.perf_counter()) for _ in range(5)); print(b)' "$@"; }
tb=$(cd samples/T1 && t "$w/base/ozen" build) tn=$(cd samples/T1 && t "$w/new/ozen" build)
gb=$(t "$w/base/ozen" check "$big") gn=$(t "$w/new/ozen" check "$big")
ub=$(cd samples/T2 && t "$w/base/ozen" build) un=$(cd samples/T2 && t "$w/new/ozen" build --estimates off)
rm -rf samples/T1/out samples/T2/out
python3 -c "import sys; a=list(map(float,sys.argv[1:])); print('time: ok' if a[1]<=1.5*a[0]+0.01 and a[3]<=1.5*a[2]+0.01 and a[5]<=3*a[4]+0.01 else 'time: slow %s' % a)" "$tb" "$tn" "$gb" "$gn" "$ub" "$un"
rm -rf "$w"
```

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-API-EMIT-SAME` (new) | `checks` | S2, S4, through `scripts/check-emit-same.py` and its self-test |
| `G-CORE-UNKNOWNS` (new) | `lint` | S36, S38, through `scripts/check-unknowns.py` and its self-test |
| `G-CORE-UNREAD-FIELDS` (new) | `lint` | S54, S55, a subcommand `unread-fields` of `scripts/rules_core.py` |
| `G-API-ESTIMATES-LAYER` | `checks` | S47, S61, S62 (rows added) |
| `G-CORE-LAYERS` | `lint` | S41, S49–S52 |
| `G-CORE-ESTIMATES-SEPARATE` | `lint` | S53 |
| `G-CORE-LIMIT-PAIRS` | `checks` | S34, S56 |
| `G-CORE-UNIT` | `linux` | S3 (`api-emit-same`) |
| `G-DOCS-REFERENCE` | `checks` | S63–S66 |
| `G-DOCS-EXAMPLES` | `checks` | S71 |
| `G-CORE-GOLDEN`, `G-CLI-TESTS` | `linux` | the goldens of §4.8; S10–S15 as CLI cases |
| `G-CORE-DIAG-APPEND`, `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`, `G-REND-TESTS` | `lint`, `checks` | S67–S69 |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of the new and changed checkers |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests and goldens

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-compare-outputs.sh` cases `info-only-pass`, `info-only-other-code`, `info-only-warning`, `info-only-removed`, `info-only-build-file`, `info-only-star`, `info-only-stale` | S5, S6 | P1-1 |
| `scripts/test-check-layers.sh` cases `layers-duplicate`, `layers-duplicate-other-layer`, `diag-outside-layer`, `exception-plan-p2`, `layers-limit-variable-diag`, `cut-size-callers` | S41, S49–S52 | P1-3, P4-1 |
| `scripts/test-check-estimates-separate.sh` case `req-header` | S53 | P1-4 |
| `scripts/test-rules-core.sh` cases `unread-not-listed`, `unread-listed-read` | S54, S55 | P1-5 |
| `scripts/test-check-emit-same.sh` cases `same`, `emit-differs`, `format-differs`, `build-differs`, `emit-kind-unlisted`, `empty` | S2, S4 | P2-1 |
| unit test `api-emit-same` (`core/tests`) | S3 | P2-3 |
| `scripts/test-check-unknowns.sh` cases `clean`, `known-false`, `zero-init`, `excused`, `stale`, `malformed`, `empty-input` | S36–S38 | P3-6 |
| `scripts/test-check-limit-pairs.sh` cases `core-limit`, `core-limit-unlisted`, `core-limit-no-golden` | S56 | P3-5 |
| `scripts/test-check-estimates-layer.sh` cases `time-codes-ignored`, `time-codes-listed` (P2-3), `no-nominal`, `typo-key`, `schedule-lost-off` | S47, S61 | P2-3, P4-4, P5-2 |
| `tools/refgen` self-test case `retired-live`; `scripts/test-rules-docs.sh` cases `retired-heading`, `reference-missing-builtin` | S64–S66 | P6-1, P6-2 |
| renderer test `renderers/test/jc-diag-kinds.test.mjs` (every name has its kinds; the text of each new code in both languages, `EST012` with its used value) | S68, S69 | P3-1–P4-3 |
| goldens `args/range-reversed-amount`, `args/range-reversed-time`, `args/range-reversed-units`, `args/range-reversed-size`, `args/range-equal` | S16–S20 | P3-1 |
| goldens `people/zero`, `quantity/undetermined-amount`, `quantity/undetermined-size`, `quantity/undetermined-once` | S21–S24 | P3-2 |
| goldens `safety/allergen-angle`, `safety/trait-angle-other`, `safety/allergen-paren`, `defs/param-angle-ok`, `linear/bound-list`, `linear/bound-list-edges` | S25–S30 | P3-3 |
| goldens `defs/check-no-code`, `kitchen/check-no-code`; unit test `std_check_other_std` | S31–S33 | P3-4 |
| goldens `limits/internal-NAME-exact`, `-over` per row of `limits.def` | S34, S35 | P3-5 |
| goldens `estimates/cut-size-bounds`, `estimates/cut-size-keys`, `estimates/data-reversed` | S39, S40, S42–S45 | P4-1–P4-3 |
| goldens `sched/unknown-time-certain`, `sched/unknown-time-possible`, `sched/unknown-time-far` | S57–S60, S62 | P5-1 |
| goldens `kitchen/check-many`, `kitchen/check-form`, `kitchen/check-package` | S77–S80 | P6-0 |
| goldens `sched/unknown-time-long`, `sched/unknown-time-expect`, `limits/steps-unknown-time`, `args/range-reversed-takes`, `kitchen/check-operand`, `kitchen/check-diamond`, `limits/internal-allergens-twice`; unit test `levels_possible`; self-test cases `time-code-unregistered`, `time-code-retired`, `retired-comment`, `heading-swapped`, `reference-mode-word-only`, `retired-check` | S60, S81–S86 | P6-3 |
| CLI cases `jc-flags` (render flags, `--output`, render and bundle keep theirs) and `jc-help` (`--help`, `-h`, no argument) | S10–S14 | P2-4 |
| goldens `record/position-plate` (with `--emit schedule` too), `limits/steps-exact`, `limits/steps-over` | S8, S9 | P2-4 |

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | path | `G-API-EMIT-SAME`; the changed goldens of §4.8 | build the schedule only for `--emit schedule` | P2-3 |
| S2 | path | `G-API-EMIT-SAME`; `test-check-emit-same.sh` `emit-differs`, `format-differs`, `build-differs` | compare only the exit status | P2-1 |
| S3 | path | unit test `api-emit-same` | keep the condition in `ozni_run_json` | P2-3 |
| S4 | data | `test-check-emit-same.sh` `emit-kind-unlisted` | hard-code the kinds | P2-1 |
| S5 | normal, not applied | `test-compare-outputs.sh` `info-only-pass`, `info-only-other-code`, `info-only-warning`, `info-only-removed`, `info-only-build-file` | accept any difference on an `info-only` line | P1-1 |
| S6 | bounds | `test-compare-outputs.sh` `info-only-star`, `info-only-stale`, `changed-context-all-paths`, `changed-context-all-paths-stale`, `changed-all-pairs-info-only`, `changed-all-pairs-info-only-warning`, `changed-exact-before-all`, `info-only-build-file-bad` | count an `info-only` line found without checking it | P1-1, P2-3 |
| S7 | data | `G-JC-NO-ASK`, `G-CORE-LAYERS`; `test-check-layers.sh` `ask-other-name`, `ask-field-missing` | read `s->schedule` in a check function | P2-2 |
| S8 | path | golden `record/position-plate`; `G-API-EMIT-SAME` runs it with each `--emit` | count the plate only with the schedule | P2-4 |
| S75 | bounds | `G-CORE-OOM` | drop `alloc_failures` from the check in `check.c` | P2-3 |
| S76 | data | `G-CORE-PROPS` (`monotonic`) | report the critical path at level 0 only | P2-3 |
| S81 | bounds | golden `sched/unknown-time-long` (a 3000 h step) | keep the far bound at 10,000,000 s | P6-3 |
| S82 | side effects | golden `limits/steps-unknown-time` (`--max-steps 100` with an unknown time) | judge every code across the runs | P6-3 |
| S83 | path | golden `sched/unknown-time-expect` (estimates off and on) | drop a far-only time code | P6-3 |
| S84 | not applied | golden `args/range-reversed-takes` (`takes`, property, ranged type, recipe parameter); goldens `estimates/data-reversed`, `estimates/cut-size-bounds`, `record/marks-off` keep their outputs | check only the arguments of a recipe call | P6-3 |
| S85 | data | `test-rules-core.sh` `time-code-unregistered`, `time-code-retired`; the `static_assert` in `core/src/limits.c` | leave the rows unchecked | P6-3 |
| S86 | not applied | golden `kitchen/check-operand` (with and without a kitchen); golden `kitchen/check-fuel` keeps `MAC001` alone | skip a check whose values are unknown | P6-3 |
| S77 | normal | golden `kitchen/check-many` (text and JSON) | make the diagnostics one by registry code only | P6-0 |
| S78 | not applied | golden `kitchen/check-form` (`==`, `kitchen.has(Oven)`); golden `defs/name-builtins` | treat an unknown operator as holding | P6-0 |
| S79 | not applied | golden `kitchen/check-form` (`else nosuch`) | treat an unknown word as `error` | P6-0 |
| S80 | path | golden `kitchen/check-package` (JSON, `--allow TYP`, `--deny TYP`) | take the first three letters of the code | P6-0 |
| S9 | bounds | goldens `limits/steps-exact`, `limits/steps-over`; `G-CORE-LIMIT-PAIRS`; `G-API-EMIT-SAME` runs them with each `--emit` | count the schedule's steps only with `--emit` | P2-4 |
| S10 | not applied | CLI case `jc-flags` | accept `--lang` for `check` | P2-4 |
| S11 | not applied | CLI case `jc-flags` | accept `-o` for `check` | P2-4 |
| S12 | normal | CLI case `jc-flags` | refuse `--lang` for `render` | P2-4 |
| S13 | normal | CLI case `jc-help` (`init`, `unbundle` and a flag after the file too) | print the usage to standard error | P2-4, P6-3 |
| S14 | not applied | CLI case `jc-help` | exit 0 with no argument | P2-4 |
| S15 | path | `G-API-EMIT-SAME`; `test-check-emit-same.sh` `build-differs` | write `diagnostics.json` from another entry | P2-1 |
| S16 | normal | golden `args/range-reversed-amount` | reorder the range | P3-1 |
| S17 | normal | goldens `args/range-reversed-time`, `args/range-units-steps` | skip the check for times | P3-1 |
| S18 | bounds | golden `args/range-reversed-units` | compare the written numbers | P3-1 |
| S19 | path | golden `args/range-reversed-size` | skip the check for sizes | P3-1 |
| S20 | bounds | golden `args/range-equal` | use `>=` for the comparison | P3-1 |
| S21 | bounds | golden `people/zero` (0 and 1) | accept 0 | P3-2 |
| S22 | normal | golden `quantity/undetermined-amount` | leave the quantity unknown in silence | P3-2 |
| S23 | normal | golden `quantity/undetermined-size` | skip the check for sizes | P3-2 |
| S24 | side effects | golden `quantity/undetermined-once` | report `TYP034` after `TYP012` | P3-2 |
| S25 | normal | golden `safety/allergen-angle` | skip the supertrait's `<...>` | P3-3 |
| S26 | normal | golden `safety/trait-angle-other` | check only `Allergen` | P3-3 |
| S27 | not applied | golden `safety/allergen-paren` | report `TYP035` for `(...)` too | P3-3 |
| S28 | not applied | golden `defs/param-angle-ok` | report `TYP035` for every `<...>` | P3-3 |
| S29 | path | golden `linear/bound-list` | leave the list out of the dish's result | P3-3 |
| S30 | bounds | golden `linear/bound-list-edges` | check only a list of two or more | P3-3 |
| S31 | normal | golden `defs/check-no-code` | skip a check without a code | P3-4 |
| S32 | path | golden `kitchen/check-no-code` | check only types | P3-4 |
| S33 | path | unit test `std_check_other_std` (`core/tests/unit/stdcheck/stdcheck_test.c`, the type `Tray`); `G-STD-CHECK` | skip an unregistered code in `debug std-check` | P3-4 |
| S34 | bounds | goldens `limits/internal-NAME-exact`, `-over`; `G-CORE-LIMIT-PAIRS` | raise a limit by one without its row | P3-5 |
| S35 | bounds | goldens `limits/internal-combineItems-over`, `internal-diners-over`, `internal-allergens-over` | drop the call of `ozni_limit_hit` in `combine` | P3-5 |
| S36 | data | `G-CORE-UNKNOWNS`; `test-check-unknowns.sh` `known-false`, `excused` | add `known = false` in `sema.c` | P3-6 |
| S37 | normal | `test-check-unknowns.sh` `clean`; the goldens of S22–S24 | return without the diagnostic | P3-6 |
| S38 | data | `test-check-unknowns.sh` `zero-init`, `stale` | match only `known = false` | P3-6 |
| S39 | bounds | golden `estimates/cut-size-bounds` | test the text instead of the value | P4-1 |
| S40 | not applied | golden `estimates/cut-size-bounds` (`3 mm..5 mm`, `3 mm..3 mm`) | refuse a range | P4-1 |
| S41 | data | `G-CORE-LAYERS` (`scripts/deciders.txt`), `test-check-layers.sh` `decider-ok`, `cut-size-callers`, `decider-missing` | test the size in a third place | P4-1 |
| S42 | normal | golden `estimates/cut-size-keys` | check only properties | P4-2 |
| S43 | normal | golden `estimates/cut-size-keys` | use the earlier value | P4-2 |
| S44 | normal | golden `estimates/cut-size-keys` | skip a non-property | P4-2 |
| S45 | normal, bounds | golden `estimates/data-reversed` | reorder the data | P4-3 |
| S46 | data | `G-API-ESTIMATES-LAYER` (`no-nominal`) | report `NAM006` only with the prelude | P4-4 |
| S47 | data | `test-check-estimates-layer.sh` `no-nominal`, `typo-key` | leave the variants out | P4-4 |
| S48 | data | `git grep -c 'ozni_rat_is_int\|ozni_project_find_module' -- core` gives nothing | — (a removal) | P1-2 |
| S49 | data | `test-check-layers.sh` `layers-duplicate`, `layers-duplicate-other-layer` | keep the last line | P1-3 |
| S50 | data | `test-check-layers.sh` `diag-outside-layer`, `exception-plan-p2` | skip the rule | P1-3 |
| S51 | data | `grep -cE 'TYP03[3-7]\|MAC005\|EST01[12]' scripts/layer-exceptions.txt` is 0 at each phase gate | excuse `MAC005` | P3-1–P4-3 |
| S52 | docs | `grep -c` of `table of data`, `another name`, `through an argument` and `chosen through a variable` in `core/README.md` is 1 each; `test-check-layers.sh` `layers-limit-variable-diag` | drop a note | P1-3 |
| S53 | data | `test-check-estimates-separate.sh` `req-header` | exclude the header again | P1-4 |
| S54 | data | `test-rules-core.sh` `unread-not-listed` | pass on any unlisted field | P1-5 |
| S55 | data | `test-rules-core.sh` `unread-listed-read`; `grep -vc '^#' scripts/unread-fields.txt` is 9 | skip the read test | P1-5 |
| S56 | data | `test-check-limit-pairs.sh` `core-limit`, `core-limit-over`, `core-limit-unlisted`, `core-limit-no-golden` | keep the four limits only | P3-5 |
| S57 | path | golden `sched/unknown-time-certain` (off and on); `G-API-ESTIMATES-LAYER` | drop the schedule with no data | P5-1 |
| S58 | bounds | golden `sched/unknown-time-certain` | lower every severity | P5-1 |
| S59 | bounds | golden `sched/unknown-time-possible` (the washes that only the run at 0 gives) | keep the default severity | P5-1 |
| S60 | not applied | golden `sched/unknown-time-possible` (`--strict`, `--deny washInserted`); unit test `levels_possible` (a possible warning and info with and without `--strict`) | raise every possible diagnostic to a warning | P5-1, P6-3 |
| S61 | data | `test-check-estimates-layer.sh` `time-codes-ignored`, `time-codes-listed`, `schedule-lost-off` | leave every schedule code out | P2-3, P5-2 |
| S62 | bounds | golden `estimates/schedule-per-dish` (no critical path for a dish with an unknown time); golden `sched/unknown-time-far` (a wash that only the far run gives) | report the run at 0 | P5-1 |
| S63 | docs | `G-DOCS-REFERENCE` | list a retired code live | P6-1 |
| S64 | data | refgen self-test `retired-live` | skip the retired list | P6-1 |
| S65 | data | `test-rules-docs.sh` `retired-heading` | count retired codes again | P6-1 |
| S66 | docs | `test-rules-docs.sh` `reference-missing-builtin` | read only `language.md` headings | P6-2 |
| S67 | data | `G-CORE-DIAG-REGISTRY`, `G-STD-PHRASES`; `grep -cxF` of each line of D9 in `core/src/diag_codes.def` is 1 | leave a name out of `diag-names.txt` | P3-1–P4-3 |
| S68 | data | `renderers/test/jc-diag-kinds.test.mjs` | leave a name out of `ARG_KINDS` | P3-1 |
| S69 | normal | `renderers/test/jc-diag-kinds.test.mjs` (`EST012` with `8 mm`) | name the earlier value | P4-2 |
| S70 | docs | `grep -c` of `info-only`, `no-nominal`, `typo-key`, `diag_times.def`, `G-API-EMIT-SAME`, `G-CORE-UNKNOWNS`, `G-CORE-UNREAD-FIELDS` in `docs/gates.md`, and of `--help` in `cli/README.md` | drop one | P6-2 |
| S71 | docs | `grep -c 'check TYP901 tooManyCooks' docs/concept.md` and `grep -c 'TYP036 checkCode' docs/concept.md` are 1 | remove the code from the example | P3-4 |
| S72 | not applied | `G-JC-SURFACE` | change `VERSION` | P6-4 |
| S73 | data, order | `G-JC-SAME`, run before the plan file moves | add an unlisted change | every phase gate |
| S74 | cost | `G-JC-TIME` | build the schedule twice per entry | P2-3, P6-4 |

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-judgment-consistency.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-judgment-consistency.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-judgment-consistency.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

The audit of the first draft (an independent subagent, 2026-12-12) gave 28 findings; all are taken:

- The check of the ask lines matched nothing (a `\|` in PCRE): `G-JC-NO-ASK` counts `^ask` lines (S7).
- The API and `build` paths: S2–S4, S15, the `check.c` sites in §3 and P2-3.
- The comparison of `info-only` lines: written files, `*`, removed infos, stale lines (S5, S6).
- The estimates layer check accepted N4 (`expected_off`): S61 and the list of time codes (D12, S62).
- `--strict` has no such rule today: D12 and S60.
- `MAC005` and `TYP034` against the rule of emitting layers: D10, S51.
- The heading count of the reference: S65; the limits of the layer check by command: S52.
- The registry lines, names, argument kinds and messages: S67–S69.
- The limits without flags: `core/src/limits.def` and S56; the order of the last `G-JC-SAME`: §5 and S73.
- The emit sets and their kinds: S2, S4; other render flags and `--help` paths: D13, S10–S14.
- One diagnostic per written value and the zero-initialised quantity: S24, S38; boundaries of cut sizes, units,
  sizes and data: S18–S20, S39, S40, S45; other trait arguments: S26, S28; the paths of `check`: S32, S33;
  the bound list's edges: S30; duplicate layer lines: S49.
- The documents: S70, S71; the facts of D3, D16 and §3 as commands of P0-1 and P1-5; the time: S74.

The audit of P6-3 (an independent subagent, 2026-12-13) gave 23 findings; 21 are taken, 2 are answered:

- The far run and the budget (findings 1, 2): S81, S82; the far bound grows past the written times, and only the
  codes of the schedule and the time codes are judged across the runs (D12).
- `--strict` above the same code that holds (3): S60 and the unit test `levels_possible`.
- A possible code whose default is a warning (4): answered. No input found makes a warning or error of the schedule
  differ between the runs: `SCH010` and `SCH011` read a time and are missed at the far bound whenever at 0, and
  `SCH001`, `SCH004`, `SCH005` do not read a time. The unit test `levels_possible` covers the rule instead.
- The estimates lower after `--deny` (5): D12 says so; `estimates/schedule-lowered-wash` shows the lowered wash.
- `@expect` with the estimates on and off (6): S83.
- One code with other arguments at one place (7): the matching by arguments (D12); no input found with a wash that
  only one run gives at the place of another wash, so it is answered by the code in `core/src/plan.c`.
- The exception of C2 left in `scripts/layer-exceptions.txt` (8): moved to plan 2 (D12).
- The rows of `diag_times.def` and the bits of the limits (9, 10): S85.
- Reversed ranges outside recipe calls (11): S84 and D9.
- A check that cannot be judged (12): S86 and D17.
- `TYP037` in §8, S51, S67 and the renderer test (13): §8, the coverage of S51, S67 and
  `renderers/test/jc-diag-kinds.test.mjs`.
- `TYP037` in the std (14): `core/tests/unit/stdcheck/stdcheck_test.c`.
- The rest of S80 (15): `kitchen/check-package` runs `--warn TYP` and `--format sarif` too.
- A check inherited twice and a limit hit twice (16, 17): goldens `kitchen/check-diamond` and
  `limits/internal-allergens-twice`, which pin today's single report (red-first exception).
- `init --help` and the other CLI paths (18): S13, `jc-help` and `jc-flags`.
- `G-JC-TIME` did not measure the two runs, and the largest input moved (19): S74 and the block of §5.
- The reference checks (20, 21): `test-rules-docs.sh` `retired-comment`, `heading-swapped`,
  `reference-mode-word-only`; `test-refgen.sh` `retired-check`.
- S8 and S9 (22): their rows name `G-API-EMIT-SAME`.
- Two headings 4.8 (23): the checks of a type are 4.9.

---

## 6. Phases and tasks

Each phase gate runs `G-JC-PUSH`, `G-JC-SAME`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-JC-CI`
before the next phase. Reports name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI".

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | Commit this file, the overview item (generated files included), and the move of the dev environment list (D16); record the range start and the 11 not-run goals in §9 | the range start equals `git rev-parse 'v0.3.0^{commit}'`; `test ! -e plans/ozen-dev-environment.md`; `git grep -c ozen-dev-environment -- scripts .rulesync` gives nothing; `grep -c 'ozen-dev-environment' plans/README.md` is 1; `git diff --stat eb381bd0 START -- core cli stdlib estimates renderers phrases tests reference tools` is empty; `G-JC-LINT` |
| P0-2 | Phase gate (push of the start) | `G-JC-CI` |

### Phase 1 — tools and cleanup (no output change)

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | `info-only` lines in `compare-outputs.py` (S5, S6), self-test first | its cases fail at the parent and pass |
| P1-2 | Remove the two dead functions (S48) | S48's command; `G-JC-SAME` |
| P1-3 | `check-layers.py`: duplicate paths, codes outside their layer, the marks of the campaign, the limits (S49–S52) | its cases; `G-CORE-LAYERS` |
| P1-4 | `check-estimates-separate.py` reads `estimate_req.h` (S53) | its case; `G-CORE-ESTIMATES-SEPARATE` |
| P1-5 | Count the internal limits into §3.1 (D10); `unread-fields.txt` and `G-CORE-UNREAD-FIELDS` (S54, S55) | its cases; the new goal passes |
| P1-6 | Phase gate | `G-JC-PUSH`, `G-JC-SAME` with no line, `G-JC-CI` |

### Phase 2 — one verdict (U2)

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | `scripts/check-emit-same.py` and its self-test (S2, S4); the goal row comes in P2-3 | its cases |
| P2-2 | The 16 ask branches of `sema.c` go: the check layer always builds the IR, the schedule and the narration of the steps, and `dish.c` (the driver) prints what was asked; the request fields read under other names join the layer check's list (S7) | `G-JC-NO-ASK`; `G-CORE-LAYERS` |
| P2-3 | With P2-2, the schedule on every run (S1, S3); the changed goldens; `* \|` lines in the comparison; the row of `G-API-EMIT-SAME` | `G-API-EMIT-SAME`; `G-CORE-GOLDEN`; `G-CORE-UNIT`; `G-JC-SAME`; `G-JC-TIME` |
| P2-4 | N-14, `--max-steps`, the flags, `--help`, one schedule per build entry (S8–S15) | their goldens and CLI cases |
| P2-5 | Phase gate | `G-JC-PUSH`, `G-JC-SAME`, `G-JC-CI` |

### Phase 3 — the core's values (U1, U5)

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | Reversed written ranges, `TYP033`; the renderer's argument kinds and texts (S16–S20, S67, S68) | its goldens and tests |
| P3-2 | `people: 0`, undetermined values, `TYP034` (S21–S24) | its goldens |
| P3-3 | Supertrait `<...>` and the bound list, `TYP035` (S25–S30) | its goldens |
| P3-4 | `check` without a code or with an unregistered code, `TYP036`; the example of `docs/concept.md` (S31–S33, S71) | its goldens and CLI case; `G-DOCS-EXAMPLES` |
| P3-5 | Internal limits, `limits.def`, `MAC005`, limit pairs (S34, S35, S51, S56) | its goldens; `G-CORE-LIMIT-PAIRS` |
| P3-6 | `ozni_sema_unknown` and `G-CORE-UNKNOWNS` (S36–S38) | its cases; the goal passes |
| P3-7 | Phase gate | `G-JC-PUSH`, `G-JC-SAME`, `G-JC-CI` |

### Phase 4 — the data of the estimates

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | `EST010` on evaluated values; one function with two callers (S39–S41) | its goldens and case |
| P4-2 | Keys of `nominalCutSize`, `EST012`, messages (S42–S44, S69) | its goldens and tests; `G-STD-PHRASES` |
| P4-3 | Reversed data, `EST011` (S45) | its golden |
| P4-4 | `NAM006` without the prelude; variants `no-nominal`, `typo-key` (S46, S47) | its cases; `G-API-ESTIMATES-LAYER` |
| P4-5 | Phase gate | `G-JC-PUSH`, `G-JC-SAME`, `G-JC-CI` |

### Phase 5 — partial unknowns

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | Unknown times as `[0, ∞)` in three values; `--strict` (S57–S60) | its goldens |
| P5-2 | The time codes from the core, the narrower `expected_off`, and the schedule codes the check no longer reads (S61) | its cases; `G-API-ESTIMATES-LAYER` |
| P5-3 | Phase gate | `G-JC-PUSH`, `G-JC-SAME`, `G-JC-CI` |

### Phase 6 — documents and end

| ID | Task | Done when |
| --- | --- | --- |
| P6-0 | Checks written in a type (D17, S77–S80) | its goldens; `G-STD-PHRASES`, `G-CORE-DIAG-REGISTRY`, `G-REND-TESTS` |
| P6-1 | Retired codes in the reference (S63–S65) | its cases; `G-DOCS-REFERENCE` |
| P6-2 | What the reference does not describe; `docs/gates.md`, `cli/README.md` (S66, S70) | its case; S70's command; `G-DOCS-REFERENCE` |
| P6-3 | Audit: a subagent reads §1, §4, §8, the registered lists and the tests written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3 | the two commands of §5.3 give nothing and 0 |
| P6-4 | Final gate, in this order: `G-JC-PUSH`, `G-JC-SAME`, `G-JC-SURFACE`, `G-JC-TIME`; then the commit that records the end in §9, moves the plan to a line of `plans/README.md`, keeps the goals that hold a rule as rows and removes the overview item; push; the evaluation of the campaign (outside the repository) | the four goals before the move; `G-JC-CI` after it |

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P1-1 | P0-2 | `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh` |
| P1-2 | P0-2 | `core/src/rational.c`, `core/src/num.h`, `core/src/resolve.c`, `core/src/resolve.h` |
| P1-3 | P0-2 | `scripts/check-layers.py`, `scripts/test-check-layers.sh`, `scripts/layer-exceptions.txt`, `core/README.md` |
| P1-4 | P0-2 | `scripts/check-estimates-separate.py`, its self-test, `scripts/estimates-separate-exceptions.txt` |
| P1-5 | P0-2 | `scripts/rules_core.py`, `scripts/test-rules-core.sh`, `scripts/unread-fields.txt`, `ci/goals.tsv`, this file (§3.1) |
| P2-1 | P1-6 | `scripts/check-emit-same.py`, `scripts/test-check-emit-same.sh`, `scripts/selftests.txt` |
| P2-2 | P1-6 | `core/src/sema.c`, `core/src/sema_int.h`, `core/src/dish.c`, `scripts/check-layers.py`, its self-test, `scripts/layer-exceptions.txt` |
| P2-3 | P2-1, P2-2 | `core/tests/unit/`, `tests/golden/**/*.out`, `tests/cli/`, `scripts/compare-outputs.py`, its self-test, `ci/goals.tsv`, `core/src/ctx.c`, `core/src/ctx.h`, `core/src/check.c`, `core/src/bundle.c`, `scripts/check-estimates-layer.py`, its self-test, `scripts/time-codes.txt`, `tests/props/monotonic.py`, `reference/language.md`, `reference/estimates.md` |
| P2-4 | P2-3 | `cli/src/main.c`, `core/src/sema.c`, `tests/golden/limits`, `tests/golden/record`, `tests/cli` |
| P3-1 | P2-5 | `core/src/sema.c`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, renderer tests, `tests/golden/args` |
| P3-2 | P3-1 | `core/src/sema.c`, `core/src/rational.c`, `tests/golden/people`, `tests/golden/quantity` |
| P3-3 | P3-2 | `core/src/sema.c`, `core/src/defcheck.c`, `tests/golden/safety`, `tests/golden/linear`, `tests/golden/defs` |
| P3-4 | P3-3 | `core/src/sema.c`, `tests/golden/defs`, `tests/golden/kitchen`, `docs/concept.md`, `tests/cli` |
| P3-5 | P3-4 | `core/src/*.c`, `core/src/limits.def`, `scripts/check-limit-pairs.py`, its self-test, `tests/golden/limits`, `scripts/layers.txt` |
| P3-6 | P3-5 | `core/src/sema.c`, `scripts/check-unknowns.py`, its self-test, `scripts/unknown-exceptions.txt`, `ci/goals.tsv` |
| P4-1 | P3-7 | `core/src/estimate_check.c`, `core/src/estimate.c`, `scripts/check-layers.py`, `tests/golden/estimates` |
| P4-2 | P4-1 | `core/src/estimate_check.c`, `core/src/diag_codes.def`, `phrases/*.ftl`, `renderers/`, `tests/golden/estimates` |
| P4-3 | P4-2 | `core/src/estimate_check.c`, `core/src/estimate.c`, `tests/golden/estimates` |
| P4-4 | P4-3 | `core/src/resolve.c`, `scripts/check-estimates-layer.py`, its self-test, `ci/goals.tsv` |
| P5-1 | P4-5 | `core/src/plan.c`, `core/src/levels.c`, `core/src/diag.c`, `core/src/diag_times.def`, `core/src/ozni.h`, `core/src/ctx.h`, `core/src/ctx.c`, `core/src/sema_int.h`, `scripts/layers.txt`, `tests/golden` |
| P5-2 | P5-1 | `scripts/check-estimates-layer.py`, its self-test, `scripts/rules_build.py`, its self-test, `tests/props/monotonic.py`, `scripts/time-codes.txt` (removed) |
| P6-0 | P5-3 | `core/src/sema.c`, `core/src/levels.c`, `core/src/render.c`, `core/src/diag.c`, `core/src/ozni.h`, `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `phrases/*.ftl`, `renderers/lib/names.mjs`, `reference/diagnostics.md`, `reference/ai-guide.md`, `tests/golden/kitchen`, `tests/golden/defs` |
| P6-1 | P6-0 | `tools/refgen/refgen.py`, `scripts/rules_docs.py`, `reference/diagnostics.md`, `reference/ai-guide.md` |
| P6-2 | P6-1 | `reference/language.md`, `reference/estimates.md`, `cli/README.md`, `docs/gates.md`, `scripts/rules_docs.py`, its self-test |
| P6-3 | P6-2 | this file |
| P6-4 | P6-3 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files, `ci/goals.tsv` |

P1-1 to P1-5 touch different files and can run at the same time; the phases after P1 change `core/src/sema.c` in
most tasks and run in order.

---

## 8. Handed to the user

- Whether the names and severities decided by recommendation for the new diagnostics (`TYP033`–`TYP037`, `MAC005`, `EST011`, `EST012`) and for the render flags outside `render` (exit 2) read well to a person writing a recipe — Reason a command cannot decide: it is a judgement of wording and of how strict the language should feel.
- Whether the limits of the layer check left as notes in `core/README.md` (S52) are acceptable without a rule — Reason a command cannot decide: each is a limit of what a text scan can see, weighed against the cost of a parser.

---

## 9. Record

- Range start: 7ec73d2a7a7a88730faeb418b7eb7439bb4733cb
- Not run on this machine (`G-JC-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0: push `a3179bb4`; ci.yml run 48981591609 and agents.yml run 48981591575 succeeded.
- Changed output: * | * | info-only ASM007,SCH003,SCH006,SCH007,SCH008,SCH009,SCH010: the check builds the schedule on every run and reports its infos (S1)
- Changed output: tests/golden/defs/annotation-args.ozen | * | `SCH010` warnings of the schedule appear without --emit (S1)
- Changed output: tests/golden/estimates/schedule-kept.ozen --entry dinner --kitchen home --options today | * | `SCH005` errors and `SCH010` warnings of the kitchen's schedule appear without --emit (S1, S2)
- Changed output: tests/golden/estimates/schedule-lowered.ozen --entry dinner --kitchen home --options today | * | `SCH005` warnings (lowered) of the kitchen's schedule appear without --emit (S1, S2)
- Changed output: tests/golden/estimates/schedule-per-dish.ozen | * | `SCH010` warnings of the schedule appear without --emit (S1)
- Changed output: tests/golden/record/position-plate-coverage.ozen | * | the plate's @source covers its line without the schedule: no `REC007` (S8)
- Changed output: tests/golden/record/position-plate.ozen | * | the plate's @source covers its line without the schedule: no `REC007` (S8)
- Changed output: tests/golden/sched/capacity-impossible.ozen --kitchen home | * | `SCH005` errors of the kitchen's schedule appear without --emit (S1, S2)
- Changed output: tests/golden/serve/fridge-capacity-when-written.ozen --entry dinner --kitchen home --options today | * | `SCH005` errors of the kitchen's schedule appear without --emit (S1, S2)
- Changed output: tests/golden/serve/missed-json.ozen --entry dinner --options today | * | `SCH010` warnings of the schedule appear without --emit (S1)
- Changed output: tests/golden/serve/serve-within-missed.ozen --entry dinner --options today | * | `SCH010` warnings of the schedule appear without --emit (S1)
- Changed output: tests/golden/serve/use-within-missed-json.ozen --options today | * | `SCH011` warnings of the schedule appear without --emit (S1)
- Changed output: tests/golden/serve/use-within-missed-no-delay.ozen --options today | * | `SCH011` warnings of the schedule appear without --emit (S1)
- Changed output: tests/golden/serve/use-within-missed.ozen --options today | * | `SCH011` warnings of the schedule appear without --emit (S1)
- Changed output: <global> | * | the usage names ozen --help (S13)
- Changed output: tests/golden/stages/definitions-first | bundle.unbundle | the bundle of a folder with errors holds its diagnostics, two infos more, which unbundle reads as two more syntax errors (S1)
- Changed output: * | check.emit-definitions | the registry in the definitions gains each code this plan appends (S67)
- Changed output: * | check.emit-all | the registry in the definitions gains each code this plan appends (S67)
- Changed output: * | check.mask-bindings | the registry in the definitions gains each code this plan appends (S67)
- Changed output: * | check.mask-bindings-types | the registry in the definitions gains each code this plan appends (S67)
- Changed output: * | check.mask-golden-json | the registry in the definitions gains each code this plan appends (S67)
- Changed output: * | debug.definitions | the registry in the definitions gains each code this plan appends (S67)
- Changed output: * | render | the registry in the definitions gains each code this plan appends (S67)
- Changed output: tests/golden/args/range-units-steps.ozen | * | a written range from high to low is TYP033 and not reordered (S16-S19)
- Changed output: tests/golden/args/range-reversed-units.ozen | * | a written range from high to low is TYP033 and not reordered (S16-S19)
- Changed output: tests/golden/args/range-reversed-time.ozen | * | a written range from high to low is TYP033 and not reordered (S16-S19)
- Changed output: tests/golden/args/range-reversed-size.ozen | * | a written range from high to low is TYP033 and not reordered (S16-S19)
- Changed output: tests/golden/args/range-reversed-amount.ozen | * | a written range from high to low is TYP033 and not reordered (S16-S19)
- Changed output: tests/golden/api/local-not-listed.ozen | as-written: check --format json --emit definitions | the registry in the definitions gains each code this plan appends; the schedule's info (S67, S1)
- Changed output: tests/golden/estimates/definitions-section.ozen | as-written: debug definitions | the registry in the definitions gains each code this plan appends (S67)
- Changed output: tests/golden/people/make-unfit.ozen --entry dinner | * | people: 0 is TYP012 at the written value, not at the make it reaches (S21)
- Changed output: tests/golden/people/zero.ozen | * | people: 0 is TYP012 (S21)
- Changed output: tests/golden/quantity/undetermined-amount.ozen | * | an amount of 1/0 is TYP034 (S22)
- Changed output: tests/golden/quantity/undetermined-size.ozen | * | a size of 1/0 mm or in a unit below 0 is TYP034 (S23)
- Changed output: tests/golden/linear/bound-list-edges.ozen | * | a bound list that ends a dish is its result element by element (S30)
- Changed output: tests/golden/linear/bound-list.ozen | * | a bound list that ends a dish is its result element by element: SAF001 for the raw pork, no LIN005 (S29)
- Changed output: tests/golden/safety/allergen-angle.ozen --options wheatFree | * | Allergen<wheat> as a supertrait is TYP035 (S25)
- Changed output: tests/golden/safety/trait-angle-other.ozen | * | arguments in <...> of a supertrait are TYP035 (S26)
- Changed output: tests/golden/defs/check-no-code.ozen | * | a check without a code in a type is TYP036 (S31)
- Changed output: tests/golden/kitchen/check-no-code.ozen --options today | * | a check without a code in a kitchen form is TYP036 (S32)
- Changed output: tests/golden/limits/internal-typeDepth-over.ozen | * | one above the limit typeDepth reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-makeDepth-over.ozen | * | one above the limit makeDepth reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-unitDepth-over.ozen | * | one above the limit unitDepth reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-dimensions-over.ozen | * | one above the limit dimensions reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-actionParams-over.ozen | * | one above the limit actionParams reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-recipeParams-over.ozen | * | one above the limit recipeParams reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-actionVariants-over.ozen | * | one above the limit actionVariants reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-allergens-over.ozen | * | one above the limit allergens reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-combineItems-over.ozen | * | one above the limit combineItems reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-containsDepth-over.ozen | * | one above the limit containsDepth reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-aliasDepth-over.ozen | * | one above the limit aliasDepth reports MAC005 (S34)
- Changed output: tests/golden/limits/internal-diners-over.ozen --options today | * | one above the limit diners reports MAC005 (S34, S35)
- Changed output: tests/golden/limits/internal-allergens-exact.ozen | * | the IR lists up to 16 allergens of a food, not 8 (S35)
- Changed output: tests/golden/decl/enum.ozen | * | a definition named like one of the estimates package gives the analysis's EST007, not the core's NAM006 (S46)
- Changed output: tests/golden/decl/menu.ozen | * | build reads decl/enum.ozen of the same folder: EST007 in place of NAM006 (S46)
- Changed output: tests/golden/decl/recipe.ozen | * | build reads decl/enum.ozen of the same folder: EST007 in place of NAM006 (S46)
- Changed output: tests/golden/estimates/cut-size-values.ozen | * | the override of nominalCutSize is the analysis's EST007, not the core's NAM006 (S46)
- Changed output: tests/golden/estimates/cut-size-not-record.ozen | * | the override of nominalCutSize is the analysis's EST007, not the core's NAM006 (S46)
- Changed output: tests/golden/estimates/cut-size-bounds.ozen | * | EST010 decided on the evaluated value; 3 mm..5 mm and 3 mm..3 mm are used (S39, S40)
- Changed output: tests/golden/estimates/cut-size-keys.ozen | * | EST012 for a key that is not a cut style and for a key written twice, whose later value is used (S42, S43)
- Changed output: tests/golden/estimates/cut-size-not-property.ozen | * | EST012 for a definition named nominalCutSize that is not a property (S44)
- Changed output: tests/golden/estimates/data-reversed.ozen | * | EST011 for a reversed range in the estimates data, which leaves the food without data (S45)
- Changed output: * | debug.schedule.estimates-off | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | check.json.estimates-off | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | debug.schedule.json | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | debug.schedule.estimates-on | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | debug.schedule | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | check.emit-steps | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | check.emit-schedule | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | build | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: * | build.sarif | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/estimates/until-no-data.ozen | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/estimates/until-off.ozen | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/record/schedule-estimate.ozen | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/record/schedule-menu.ozen --entry dinner | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/record/schedule-none-json.ozen | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/record/schedule-none-sibling.ozen | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/record/schedule-none-two.ozen | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/record/schedule-none.ozen | * | the schedule of a dish with an unknown time is made, with its unknown steps placed at 0 (S57, D12)
- Changed output: tests/golden/estimates/schedule-lowered-wash.ozen --kitchen home --options today --warn washInserted | * | the estimates lower only the time codes, the washes among them (S57)
- Changed output: tests/golden/record/schedule-none-serve-within.ozen --entry dinner --options today | * | the serve within misses for every value of the unknown time, so SCH010 keeps its severity (S58)
- Changed output: tests/golden/sched/unknown-time-certain.ozen --entry dinner --kitchen home | * | SCH005 is an error with the estimates on and off (S57, S58)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today | * | the washes that only the run at 0 gives are possible: infos, warnings with --strict (S59, S60)
- Changed output: tests/golden/sched/unknown-time-possible.ozen --entry dinner --kitchen home --options today --deny washInserted | * | --deny makes a possible wash an error (S60)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today | * | a wash that only the far run gives is not reported, and the provisional values that only the run at 0 gives are possible (S59, S62)
- Changed output: tests/golden/sched/unknown-time-far.ozen --entry dinner --kitchen home --options today --deny washInserted | * | a wash that only the far run gives is not reported, so --deny has nothing to raise (S62)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | * | the check kitchen.has(Oven) is TYP037, which the core cannot judge (S78)
- Changed output: tests/golden/kitchen/check-form.ozen --options today | * | a check with ==, an unknown word after else or a boolean condition is TYP037 (S78, S79)
- Changed output: tests/golden/kitchen/check-many.ozen --options today | * | both failed checks are reported (S77)
- Changed output: tests/golden/kitchen/check-package --options today | * | both failed checks are reported, with the category TYP (S77, S80)
- Changed output: tests/golden/kitchen/check-package --options today --deny TYP | * | both failed checks are reported, and --deny TYP raises them (S77, S80)
- Changed output: tests/golden/kitchen/check-package --options today --warn TYP | * | both failed checks are reported, and --warn TYP acts on them (S77, S80)
- Changed output: tests/golden/args/range-reversed-takes.ozen | * | a reversed range in a takes line, a property, a ranged type and a recipe parameter is TYP033 (S84)
- Changed output: tests/golden/kitchen/check-operand.ozen --kitchen home --options today | * | a check whose values cannot be found or compared is TYP037 (S86)
- Changed output: tests/golden/kitchen/check-operand.ozen --options today | * | a check of two dimensions is TYP037 without a kitchen too (S86)
- Changed output: tests/golden/limits/internal-allergens-twice.ozen | * | the limit of allergens is MAC005 once per run (S35)
- Changed output: tests/golden/limits/steps-unknown-time.ozen --entry dinner --kitchen home --options today --max-steps 100 | * | a budget that runs out with an unknown time is an error (S82)
- Changed output: tests/golden/sched/unknown-time-expect.ozen --entry dinner --kitchen home --options today | * | the schedule of an unknown time is made, and the @expect of a far-only wash is fulfilled (S83)
- Phase gate P1: `push-local: 51 goals, 51 passed, 0 failed, 11 not run`; `G-JC-SAME` `compare: 1885 contexts, 54809 runs, 0 differ, 0 allowed, 0 stale`; push `beaa3675`; ci.yml run 48982686628 and agents.yml run 48982686515 succeeded.
- Phase gate P2: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JC-SAME` `compare: 1885 contexts, 54809 runs, 0 differ, 20930 allowed, 0 stale`; `G-JC-TIME` ok; push `99c1f7fc`; ci.yml run 48992965578 and agents.yml run 48992965755 succeeded.
- Phase gate P3: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JC-SAME` `compare: 1931 contexts, 56531 runs, 0 differ, 29541 allowed, 0 stale`; `G-JC-TIME` ok; push `e36341ed`; ci.yml run 49001117882 and agents.yml run 49001117852 succeeded.
- Phase gate P4: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JC-SAME` `compare: 1935 contexts, 56699 runs, 0 differ, 29749 allowed, 0 stale`; push `d6e2af36`; ci.yml run 49005056499 and agents.yml run 49005056510 succeeded.
- Phase gate P5: `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JC-SAME` `compare: 1943 contexts, 56908 runs, 0 differ, 30525 allowed, 0 stale`; push `879ff894`; ci.yml run 49012970499 and agents.yml run 49012970475 succeeded.
- Phase gate P6 (final): `push-local: 52 goals, 52 passed, 0 failed, 11 not run`; `G-JC-SAME` `compare: 1967 contexts, 57494 runs, 0 differ, 30984 allowed, 0 stale`; `G-JC-SURFACE` empty; `G-JC-TIME` `time: ok` (build of `samples/T1` 0.016 to 0.019 s, check of `menus/output-contains` 0.002 to 0.005 s, build of `samples/T2` 0.026 s with the estimates on at the range start to 0.043 s with them off); the CI of the push that moves this file is `G-JC-CI`, recorded in the line of `plans/README.md`.
- End (2026-12-13): every check, build and debug path builds the IR, the schedule and the narration and gives one verdict; unknown times are judged in three values by two runs of the schedule; reversed ranges, undetermined values, ignored trait arguments, checks without a code or of another form, internal limits and allocation failures are reported instead of dropped in silence (`TYP033`–`TYP037`, `MAC004`, `MAC005`, `EST011`, `EST012`); the reference shows only live codes and names every debug mode, built-in function and annotation. The goals that keep a rule are rows: `G-API-EMIT-SAME`, `G-CORE-UNKNOWNS`, `G-CORE-UNREAD-FIELDS`, the `reference-names` check of `G-DOCS-REFERENCE`, and the time codes in `G-CORE-DIAG-REGISTRY`; `G-JC-*` ran by hand and leave with this file.

---

## 10. Risks

- **R1. About 570 goldens change at once.** The `info-only` lines (S5) accept only added infos of the named codes;
  any other change of those goldens fails `G-JC-SAME`.
- **R2. The schedule built on every run is slower.** `G-JC-TIME` bounds it at 1.5 times the range start on the
  samples and the largest golden; `G-CORE-LIMIT-PAIRS` and the fuzz job catch a run that no longer ends in time.
- **R3. N4 needs a scheduler change of unknown size** (review R3.7). P5-1 confirms the placement first (§3.1), and
  the three values keep the severities of the checks that do not read a time.
- **R4. The new errors (`TYP033`–`TYP036`) and the refused flags break user files and scripts that were accepted.**
  They were accepted only by dropping what was written; the messages name the fix, and the changes ship in 0.4.0
  with notes.
