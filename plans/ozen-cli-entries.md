# CLI arguments and entries: no argument dropped, one way to choose an entry (plan C)

- Written: 2026-12-17
- Source: plan C of the owner's eighth revision of the structure review, decided on 2026-12-17 (its questions Q1
  to Q14, all as recommended): the criteria U2 (every output gives the same judgment), U3 (one fact in one place) and
  U5 as widened ("what was written is not dropped": an argument given twice, or one that selects nothing, is named
  by an error), applied to the command line. Facts of the review outside the repository are cited as "findings" by
  their identifiers (N8-10 for a flag given twice; D8-1 to D8-5, D8-11, D8-12 and D8-14 for the command's outputs and
  documents; I8-5 for the two ways of finding the entries); probes written for this plan are cited as "probe
  `ce/NAME`", kept in a scratch folder, not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`. The plan runs after plan B2 (`plans/ozen-safety-closed.md`) and the
  release `0.9.0`, and before plan D (`plans/ozen-core-split.md`), in the chain A, G, B1, B2, `0.9.0`, C, D, E, F,
  `0.10.0` (Q8, Q14). Its content depends on nothing B1 and B2 change, except the lines of `core/src/resolve.c` it
  edits (§3.1).
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, the layers of `cli/src`, self-tests). The standing goals of
  the earlier plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes what the command `ozen` accepts and how it chooses an entry; it changes no rule of the language,
  no diagnostic code, no phrase and no version. Every output that differs between the range start and `HEAD` is a
  `- Changed output:` line of §9 with its reason, and nothing else differs (`G-CE-SAME`); the folders the plan does
  not touch are listed in `G-CE-SURFACE`.
- It has four parts, ordered by what they depend on (D4). **The registry and its gate** (Phase 1): every flag is a
  row of one table, `cli/src/flags.def`, from which the usage, the parsing and a new lint are made, and each row has
  a hand-written case for a flag given twice, a value that names nothing, a value that names something unknown, and
  a command that does not read the flag (D5, D6, D21, D22). **The entries** (Phase 2): one function of the core
  resolves an entry, whether it is written as `--entry NAME`, as a positional target or left to the default, for
  `check`, `build`, `render`, `bundle`, every `debug` command and the bindings, and `render` prints its errors as
  `check` does (D10 to D16, D24). **The flags** (Phase 3): a flag given twice, a value that names nothing and a flag the
  command does not read are refused, and `--fail-alloc-at` leaves the usage (D7 to D9, D17, D23). Phase 4 gives
  `out/index.json` a schema, settles the emit names in the documents, audits and ends (D18 to D20, D25).
- The independent audit of the draft (24 findings, all taken; §5.3, end) corrected §4.6 against the code
  (`debug schedule --format json`, the limit flags, `--record`), made the comparison tools drop the flags a path's
  command does not read instead of keeping copies of the flag list (D21), and added `--version` (D23), a FILE target
  (D24), a value that swallows the next flag (D8), aliases of a diagnostic (D7) and the order of the refusals (S68).
- Each task ends in a command whose result decides it. The goals `G-CE-*` (§5) check only what the plan reaches;
  they run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1); the new
  lint `G-CLI-FLAGS` is the standing gate that R8.4.3 of the review asks for this part ("U5, the CLI's arguments").
- Every decision of §2 is `[decided]`. The six that only the owner's preference settles (D7, D11, D14, D17, D18,
  D24) were decided by the owner on 2026-12-17, all as recommended, with no question asked one by one; each keeps the
  alternative not taken. The others are settled by the rule or fact they name.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates, the changed outputs and the end.
- Words: a **flag** is an argument that begins with `-` (`--kitchen`, `-k`, `--strict`); a **valued** flag takes the
  next argument as its value, a **switch** takes none; a **target** is a positional argument of `check`, `build`,
  `render`, `bundle` or a `debug` command; an **entry** is a `recipe` or `menu` of the project's own modules (not of
  `std`, `estimates` or a dependency); an **entry spec** is what names an entry: `NAME`, `MODULE.NAME`, `MODULE` or a
  file of the project; the **registry** is `cli/src/flags.def` (D5); a command **reads** a flag when, for some input,
  its output or its status depends on the flag's value, as the code path of the command shows (D9); "checking debug"
  is `debug steps`, `requires`, `ir`, `schedule` and `record`, and "the project's debug" is `debug definitions`,
  `modules` and `entry`.

---

## 1. Goal and scope

**Goal.** A person or an agent that runs `ozen` never loses what they typed without being told: a flag given twice,
a value that names nothing, a flag the command does not read, a target or an `--entry` that names no entry, each
stops the command with a message that names it. Every command that takes an entry finds it through one function of
the core, so `check NAME`, `build NAME`, `render NAME`, `bundle NAME`, `debug entry NAME` and the bindings' `entry`
answer the same entry, and `render` reports errors with the same lines as `check`. A lint keeps every flag paired with
its cases, so a new flag cannot arrive without them.

### In scope

- **A flag given twice** (findings N8-10, `--options`, `--entry`, `--kitchen` and every valued flag; `--allow X
  --deny X`): D7.
- **A value that names nothing** (`--emit ""`, `--emit ,`, `--prefer ""`, `--entry ""`; a list naming an item twice):
  D8.
- **A flag the command does not read** (D8-12: `--format`, `--emit`, `--fixes` outside `check`, and the rest of the
  registry), as the render-only flags are refused today: D9.
- **One way to choose an entry** (I8-5, D8-1, D8-2, D8-5; the cap of 64 entries): D10 to D13.
- **`build` with two FILEs outside a package** (the findings' `registry/r07`, "no FILE given"): D14.
- **`render`'s errors** (D8-3, D8-4): D15.
- **The status of the `debug` commands** (the findings' `registry/r01`, `r04`): D16.
- **`--fail-alloc-at` out of the usage** (Q9): D17.
- **`out/index.json`'s schema and the emit names** (D8-14): D18, D19.
- **The usage and `cli/README.md`** (D8-11): D20.
- **`--version` and a FILE target** (found while writing and by the audit): D23, D24.
- **The gate** (R8.4.3): the lint `G-CLI-FLAGS` and the cases under `G-CLI-TESTS` (D6), and the comparison tools'
  copies of the flag list (D21).

### Out of scope (why)

- **The language's duplicates** (`NAM014` and the rest of U5 inside a recipe): plan B1 (`plans/ozen-duplicates.md`).
- **Safety closed** (what `--allow` may relax, `levels.c`): plan B2.
- **The other documents of the review** (D8-6 to D8-10, D8-13: `--deny criticalPath` with an estimated time,
  `renderers/README.md`'s book, `NAM020`'s text, `docs/concept.md`, `--strict`'s two descriptions) and the duplicate
  table of debug commands in `reference/language.md`: plan G (`plans/ozen-docs-one-place.md`). This plan changes only
  the row of `debug entry` there (S55).
- **A `book` kind for `render`** (D8-7): plan G decides between adding it and correcting the README.
- **New public API for the bindings**: the bindings keep `recipe_config.entry`; they gain the core's answer for an
  entry that names nothing (S28), not a list of entries (D12).
- **Splitting `cli/src/main.c` or `core/src/sema.c`**: plan D. This plan moves the entry scan out of `main.c` and adds
  one table; it does not reorganize the files.
- **The schema version of the result** (`schemaVersion` 3) and the key `schedules`: D18 keeps them.
- **A version or a release**: `0.10.0` is published at the end of plan F (Q7, D2).
- **The entry rules in documents outside `cli/README.md` and `reference/language.md`** (`docs/concept.md:947`,
  `:1092`, `:1132`–`:1135`, `:1162`–`:1166` at writing): plan G, which runs before this plan, moves the rules out of
  `docs/concept.md` (U3); P4-1 lists with `grep` what is left at its time and corrects it (§5.3, the audit's M11).
  `reference/agents-template.md:15`, `:17` (`ozen check --format json FILE`) stays true.
- **Prefix abbreviation of flags** (`--kit` for `--kitchen`): refused today (`tests/cli/no-prefix-abbrev.sh`) and
  kept refused.

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase; the first gate is the push of the start (P0-2). Expected outputs and the code that produces
  them are separate commits (`G-REPO-SEPARATION`); a new case or golden fails at the parent of the commit that makes
  it pass (`G-REPO-RED-FIRST`); a case or golden that is green when added is a commit of its own, named in
  `scripts/red-first-exceptions.txt` with the sentence "why it cannot fail first", in the form plan A leaves (Q11).
  (Settled by the repository's rules and plans 7 and 8.)

### D2. Version and release [decided]

- **Decision:** no version changes in this plan: `VERSION`, `stdlib/package.ozen` and `estimates/package.ozen` stay
  as plan B2 leaves them (`0.9.0`, and the package's version of the start), and `G-CE-SURFACE` holds them. The changes
  reach users in `0.10.0` at the end of plan F. (Settled by Q7: "0.10.0 after C, E and F, at the end of F".)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-CE-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-CE-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`), with the `- Changed output:` lines of §9 as its `--changed` file, the
  form of plans 7 and 8 (a run counts for its most specific line; `except REGEX:` accepts a difference that is only a
  given text). The CLI cases (`tests/cli`) are not part of the comparison; each case this plan changes is named in
  the task that changes it, with the reason, in the commit message. `G-CE-SURFACE` wants no change in the folders
  the plan does not touch (§4.15). The plan's goals run by hand at the tasks and the phase gates; the lint
  `G-CLI-FLAGS` is a row of `ci/goals.tsv` with the gate `plan:plans/ozen-cli-entries.md` from P1-3 and the gate
  `lint` from P3-3, when every row of its table holds (S7). (Settled by the overview's Plans and the form of plans 7
  and 8.) (Re-decided in the campaign, 2026-12-18: `check-gates.py lists` wants a goal of a plan gate to carry the
  plan's prefix, as plan B1 found, so the row is `G-CE-CLI-FLAGS` with the plan gate from P1-3 and becomes
  `G-CLI-FLAGS` at `lint` at P3-3; plan A's standing `G-CORE-SPEED` and `G-REPO-PUBLIC` replace `G-CE-TIME`'s and
  `G-CE-PUBLIC`'s blocks, §5.)

### D4. Order of the stages [decided]

- **Decision:** the registry, the lint and the case driver (Phase 1: D5, D6, D21, D22) → the entries (Phase 2: D10
  to D16, D24) → the flags (Phase 3: D7, D8, D9, D17, D23) → the schema, the documents, the audit and the end (Phase 4: D18 to
  D20, D25). (Settled by the overview's rule "order the work by what it depends on": the lint and the driver come
  first so that every later refusal arrives with its row; Phase 1 changes no behaviour (`G-CE-SAME` with no line);
  the entries come before the flags because `--entry ""` and `--entry` given twice are refused by D8 and D7 only
  once there is one place that reads `--entry`; the documents come last, when the rules they state exist.)

### D5. The flag registry [decided]

- **Decision:** `cli/src/flags.def` is an X-macro table with one row per flag the command accepts, including the
  ones parsed outside `flag_rows` today (`--help`/`-h`, `--no-spans`, `--rules`, and `init`'s `--name`):
  `OZEN_FLAG(LONG, SHORT, VALUE, KIND, REPEAT, COMMANDS, HIDDEN, LINE)`, where `VALUE` is the text the usage prints for
  a valued flag (`nullptr` for a switch), `KIND` the parsing (today's `flag_kind`), `REPEAT` one of `once` and
  `named` (D7: `--allow`, `--warn`, `--deny` take one name each time and may be repeated), `COMMANDS` the commands
  that read the flag (a bit set of the commands of §4.6), `HIDDEN` whether the usage prints it (D17), and `LINE` the
  usage's line break as today. The same file lists the commands, `OZEN_COMMAND(NAME, BIT)` (`init`, `check`,
  `build`, `render`, `bundle`, `unbundle`, each `debug` subcommand and `--version`, D23), whose bits `COMMANDS`
  uses; `main` dispatches through it and the lint checks that every command row is a line of the usage (S62). A third
  list, `OZEN_RENDERER_ARG(TEXT)`, names the arguments `render` passes to `renderers/cli.mjs` (`--kind`, `--lang`,
  `--dialect`, `--stage`, `--output`, `--std`, `--project`, `--dep`), which are not flags of `ozen`; the lint checks
  them against the keys `renderers/cli.mjs` accepts (S63). `put_usage`, `take_options` and `unread_flag` read only
  this table; no other file of `cli/src` holds a flag's text (S1). `scripts/layers.txt` gains the file's line in the layer `entry`. (Decided by
  recommendation; reason: R8.4.3 asks for a registry made "from the definitions of the flags, mechanically"; an
  X-macro is the form the core uses for its tables (`emit.def`, `diag_codes.def`), so a Python lint reads it with a
  regular expression, while parsing the initializer of `flag_rows[]` would tie the lint to C's syntax; the commands
  in the row make D9's refusal a lookup, not a list of `strcmp`.)

### D6. The lint and the cases [decided]

- **Decision:** `tests/cli/flag-cases.tsv` holds the cases, written by hand: `FLAG<TAB>ASPECT<TAB>ARGS<TAB>STATUS<TAB>
  MESSAGE`, where `ASPECT` is `twice`, `empty`, `unknown` or `unread` (the four of R8.4.3: given twice, a value that
  names nothing, a value that names nothing known, a command that does not read it), `ARGS` the command line after
  `ozen`, `STATUS` the exit status wanted and `MESSAGE` a regular expression the first line of the output must match;
  or `FLAG<TAB>ASPECT<TAB>n/a: REASON` when the aspect cannot occur (a switch has no value to be empty or unknown;
  `--help` is read by every command). `tests/cli/flag-matrix.sh` runs every row in a project of its own and fails
  naming the row; it also runs, for every flag, every command the registry does not list for it and wants the refusal
  of D9 (S20). `scripts/check-cli-flags.py` (the lint, goal `G-CLI-FLAGS`, gate `lint`, no tools) checks that every
  row of the registry has, for each of the four aspects, at least one case or one `n/a` line (S4); that no line names
  a flag the registry does not have (S6); that no string of the form `"--word"` or `"-x"` appears in `cli/src/*.c`
  (S1); and that the comparison tools' role sets name only registry flags (D21, S3). It reads the registry through
  `scripts/cli_flags.py` (new), the one parser of `flags.def`, which the tools of D21 use too. It has a
  self-test, `scripts/test-check-cli-flags.sh`, a line of `scripts/selftests.txt`. (Settled by R8.4.3's row "U5, the
  CLI's arguments: the registry of the flags × the CLI's cases (twice, unknown, unread, selecting nothing), a lint
  and CI"; the expected status and message are written by hand in the table, not derived from the registry, so the
  cases are an oracle apart from the implementation; the loop over the commands a flag does not apply to is derived
  from the registry and checks only that the refusal is made everywhere, not where.)

### D7. A flag given twice [decided]

- **Decision:** every flag may be given once. A second occurrence of the same flag, in its long or short form, is
  refused before anything runs: `cli: --options given twice`, exit 2, for valued flags and switches alike
  (`--strict --strict`); `--help` is read before every refusal and ends the command (S64), so `--help --help` prints
  the usage. The three flags `--allow`, `--warn` and `--deny` take one diagnostic name
  each time and may be repeated with different names, as today; the same name given twice over the three, in any
  mix, is refused: `cli: criticalPath given to --allow and --deny` (or `given twice to --allow`), exit 2; a code and
  its name are the same diagnostic (`--deny SCH009 --allow criticalPath`, where today the deny wins in either order
  and the allow is dropped), read through the core's `ozni_diag_lookup`. Names that overlap without being the same
  diagnostic (`--allow ASM --deny ASM010`, a category and a code) keep their present meaning. Reason: one rule with
  no exception but the three list flags is the easiest to state and to keep, and it matches Q2's rule for the
  language ("every duplicate is one error"); a repeated switch loses nothing today, but refusing it costs nothing
  either and keeps the lint's `twice` aspect free of `n/a` lines. (Decided by the owner, as recommended, 2026-12-17.)
- Not taken: refusing a second valued flag only and accepting a repeated switch (`REPEAT` gaining `idempotent`),
  which keeps `--strict --strict` working though no input of the repository gives it (§3); and reporting a repeated
  flag as a diagnostic of the result (`NAM014` with a span in `<options>`), which would put the command's own
  arguments among the diagnostics the core checked, while its other refusals are `cli:` lines with exit 2.

### D8. A value that names nothing [decided]

- **Decision:** a valued flag whose value is empty (`--entry ""`, `--kitchen ""`, `--emit ""`, `--allow ""`) is
  refused: `cli: --emit names nothing`, exit 2. A valued flag whose next argument is a registry flag, or which is the
  last argument, is refused: `cli: --entry needs a value`, exit 2 (today `check --entry --strict` checks the entry
  `--strict` and drops the switch, and `debug options --servings --strict` prints `servings: --strict`; the audit's
  M1); these are lines of the aspect `empty`. A list value (`--emit`, `--prefer`) with an empty item (`--emit ,`,
  `--emit ir,`, `--prefer a,,b`) is refused the same way, and a list value naming an item twice (`--emit ir,ir`,
  `--prefer fewerWashes,fewerWashes`) is refused: `cli: --emit names ir twice`, exit 2. (Settled by the brief's scope
  and U5 as widened, "an argument that selects nothing is named"; today `--emit ""`, `--emit ,` and `--prefer ""` run
  as if not given, `--prefer a,a` keeps the duplicate, `--entry ""` checks nothing and says `result ok` (§3), and
  `--allow ""` is `NAM017` with exit 1, which becomes the same refusal as the other empty values.)

### D9. A flag the command does not read [decided]

- **Decision:** each registry row lists the commands that read the flag (§4.6, with "reads" as §0 defines it: a
  flag that a command resolves but whose value changes nothing it prints, as `debug modules --kitchen K`, is not
  read); given to another command, the flag is refused before anything runs: `cli: --format applies to check and build only`, exit 2, the form the render-only
  flags have today (`cli/README.md:22`–`:25`, `tests/cli/jc-flags.sh`), whose messages stay as they are. Three flags
  are read only in some forms of a command, and the registry row names the form: `--format` is read by `check`
  (`text`, `json`, `sarif`), by `build` (`sarif` only: it always writes `diagnostics.json`, and `--format json` and
  `--format text` change nothing, probe `ce/build-json`) and by `debug schedule` (`text`, `json`: the JSON schedule
  that `scripts/collect-schedules.sh:35` and `G-SCHED-CHECK` read, `core/src/run.c:16`); `--emit` is read by `check
  --format json` only (SARIF and text drop the sections, probe `ce/emit-sarif`, and `G-API-EMIT-SAME` holds that the
  diagnostics do not depend on it); `--fixes` is read only where diagnostics are printed as text (the JSON and SARIF
  always carry `fixes`, `core/src/render.c:176`, `:322`). The comparison tools learn the same rule (D21): a path's
  context keeps only the flags the path's command and form read, so a context's `--kitchen` is not passed to `debug
  definitions`, nor its `--fixes` to `check --format json`; the two paths that run `--emit` with text,
  `check.text.emit-schedule` and `check.text.emit-steps` of `scripts/compare-outputs.py`, leave the tool, and
  `scripts/check-emit-same.py` runs `--emit` with JSON only while keeping its runs without `--emit` in text and SARIF
  for its comparison of the formats. Two CLI cases that give `--emit` outside JSON are rewritten in the task:
  `tests/cli/lr-emits-same.sh:39` (`check --emit ir` in text) and `tests/cli/record-emit.sh:24` (`--format sarif
  --emit record`). (Settled by the brief's scope, D8-12:
  "the render-only flags are refused with exit 2, so the others are made the same"; which command reads which flag is
  a fact of the code, read in §3 and confirmed by P3-2 for each cell of §4.6.)

### D10. One way to choose an entry [decided]

- **Decision:** the core resolves an entry spec in one function, used by every command and by the bindings:
  - `--entry NAME` and the package's `entry:` field name an entry by its name; `--entry MODULE.NAME` by its module
    and name. A name of entries in two modules is ambiguous (`NAM009` with the qualified names).
  - A target of `check`, `render`, `bundle` or a `debug` command is `MODULE` or `MODULE.NAME`; it names the one entry
    of the module, or the named entry. A FILE target is D24's. A dotted target that reads both as a module and as a
    module and a name, each naming an entry (`side.lunch` when `side/lunch.ozen` holds an entry and `side.ozen` holds
    `lunch`), is ambiguous (`NAM009` with both), where today the shorter module wins
    (`tests/cli/entry-forms.sh:37`, whose line becomes the diagnostic). `--entry NAME` beside a target narrows
    it to the module's entry of that name, as `build`'s targets do today.
  - Without a spec, `check` and the `debug` commands that check a recipe check the whole project, as today (S39),
    and `render`, `bundle` and `debug entry` take the default: the only menu, else the only recipe
    (`ozni_render_entry`'s rule, `core/src/resolve.c:2042`–`:2104`). With a spec, menus are not preferred: a menu and
    a recipe of the same name in two modules are ambiguous (today the menu is taken without a word, the audit's M7).
  - The package's `entry:` field is a spec used when no target and no `--entry` is given, as today
    (`core/src/resolve.c:346`–`:358`); one that names nothing is `NAM010`. `build` builds every entry whatever the
    field says, as today.
  - The result's `entry` (`core/src/render.c:252`) is the resolved entry's `NAME`, whatever form named it, as a
    target gives it today.
  - A bundle made from a qualified spec writes the qualified spec in its header when the bundle holds two entries of
    that name, and its check resolves the same entry (S69).
  - A run with a spec checks exactly the resolved entry: the run compares definitions, not names
    (`core/src/run.c:43`, `core/src/sema.c:9319` compare `set.entry` as a text), so a name shared by two modules no
    longer checks both.
  - `build` asks the core for the list of entries (S34) and selects from it with the same function; a folder target
    (`build menus`) selects every entry under it, as today.
  - The list has no cap: the arrays of 64 in `ozni_render_entry` become arena allocations (S37).
  - `debug entry [TARGET]` prints the entry the function resolves for the same arguments (D8-5): what `render` and
    `bundle` would take, and what `check` checks when a spec is given.
  The text scan of `cli/src/main.c` (`collect_entries`, `:817`–`:863`, with `module_of_path`, `split_target`,
  `select_entries` and `pick_entry`) is removed. (Settled by the brief's scope and R8.4.1: "the entry is decided by
  one API of the core" (I8-5); the rule for the default is today's, so `render` and `bundle` keep their default.)

### D11. The error of a spec that names no entry [decided]

- **Decision:** the core's diagnostics: a spec that names no entry is `NAM010 noEntry` with the spec as its
  argument, and one that names several is `NAM009 ambiguousEntry` with every qualified name, both errors, printed as
  the result of the command in its format (text, JSON, SARIF) with exit 1, as `debug entry --entry nosuch` and
  `bundle --entry nosuch` print today. `build`, `render` and `bundle`'s `cli: no entry matches X` and `cli: several
  entries; choose one of: …` (exit 2) become the same diagnostics. Reason: one answer whatever the command and the
  format (U2); the bindings, which have no `cli:` line, get the same error; the codes exist, so no code is added.
  (Decided by the owner, as recommended, 2026-12-17.)
- Not taken: a command-line error, `cli: no entry matches X` with exit 2, for every command, and `NAM010` only for
  the bindings and the package's `entry:` field; `check --format json` would then print no JSON for a wrong target,
  and the same spec would give two kinds of error depending on where it was written.

### D12. Where the entry API lives [decided]

- **Decision:** `core/src/ozni.h`, the interface the command already uses (`ozni_run_text`, `ozni_run_json`), with
  its code in `core/src/resolve.c` beside `ozni_render_entry`, which it replaces. The public header
  `core/include/ozen.h` and `core/ozen.map` do not change: the bindings name an entry with `recipe_config.entry`, and
  the run's own resolution gives them `NAM010` and `NAM009` (S28). (Decided by recommendation; reason: the command
  is the only caller of a list of entries; `G-API-HEADER` and `G-API-EXPORTS` pin the public header and its symbols,
  and a new public function would be a contract for the four platforms that none of them asks for.)

### D13. `build`'s entries and a project it cannot read [decided]

- **Decision:** `build` builds the entries of the parsed modules (D10): a `recipe` written inside a string is not an
  entry, and an indented one is (probe `ce/scan`: today the first is built with `status: ok` and no diagnostic, and
  the second, whose check has `SAF001`, is not built). When the project cannot be listed because a check stops it (a
  syntax error, an input over a limit), `build` prints the check's diagnostics as `check` prints them, exits 1 and
  leaves `out/` as it was, as it does today for a wrong target. A target or `--entry` of `build` that the
  resolution refuses (`NAM010`, `NAM009`) is printed the same way, in text whatever `--format`, with exit 1 and `out/`
  as it was (S67). (Decided by recommendation; reason: the list must
  come from what the core parsed, or `build` and `check` disagree on what exists (U2); a syntax error already makes
  every entry's result that error (`core/src/check.c` skips the analysis when `pr.syntax_errors`), so stopping loses
  nothing and does not print `build: 0 entries` with exit 0.)

### D14. `build` with several FILEs outside a package [decided]

- **Decision:** outside a package, `build FILE...` reads every FILE named, as one project whose modules are the
  files, and builds the entries of each (the usage says `ozen build [OPTIONS] [ENTRY|FILE...]`). Reason: the usage
  promises it, and the two files of the finding are simply dropped today with a message that says no FILE was given.
  (Decided by the owner, as recommended, 2026-12-17.)
- Not taken: one FILE outside a package, two refused with `cli: build takes one FILE outside a package` (exit 2) and
  the usage `ozen build [OPTIONS] [ENTRY...|FILE]`; the smaller change, matching `check`.

### D15. `render`'s errors [decided]

- **Decision:** when the result of the entry `render` took has an error, `ozen` prints exactly what `check` prints
  for the same entry and flags (the diagnostic lines and the `result` line, on standard output) and exits 1, without
  starting the renderer; `render --entry nosuch` is `NAM010` the same way (D11). `renderers/cli.mjs` keeps its
  branch for a result with errors (for a caller other than `ozen`) and gains a guard: a result whose entry has no
  steps prints `render: the result has no entry` and exits 2, not the text of a JavaScript exception. (Settled by the
  brief's scope, "the same diagnostic lines as check" (D8-4); today a syntax error is printed by the C side in
  `check`'s form while a type or safety error is printed by `renderers/cli.mjs:29`–`:33` as `severity code name` on
  standard error, without position or arguments, and with the information lines of the entry that `check` without
  `--entry` does not print (probe `ce/render-errors`).)

### D16. The status of the `debug` commands [decided]

- **Decision:** every `debug` command that prints a result exits 1 when the result has an error and 0 otherwise,
  and a case pins it for each of them. One does not today: `debug std-check` prints `result error` (an allocation
  failure under `--fail-alloc-at`, `MAC004`) and exits 0 (the audit's M9); it gets the status of the others. The finding that `debug ir` and `debug schedule` exit 0 with
  an error (`registry/r01`, `r04`) is not reproduced at `7afe2769` (probe `ce/debug-status`: exit 1 for `NAM014`,
  `KIT002`, `SAF004` and a syntax error); its record piped the output to `grep`, whose status it read. What does
  exit 0 wrongly is `debug ir --entry nosuch` (`result ok`, nothing printed), which D10 and D11 make `NAM010`.
  (Settled by the probes and by U5: a result that says error with exit 0 drops it for a script.)

### D17. `--fail-alloc-at` out of the usage [decided]

- **Decision:** the flag stays, with its row marked hidden in the registry: `--help` and `cli/README.md` do not
  print it, and it keeps working for `tests/golden/diag/out-of-memory.ozen` and the comparison tools that name it
  (`scripts/compare-outputs.py:20`, `scripts/check-format-same.py:16`, `:21`). Its cases are rows of
  `flag-cases.tsv` like any flag. Reason: Q9 decided that it leaves the usage; a hidden row keeps the one place a flag
  is defined and changes no input or tool. (Decided by the owner, as recommended, 2026-12-17.)
- Not taken: an environment variable `OZEN_FAIL_ALLOC_AT` in place of the flag, which rewrites the golden's `//
  args:` line, the three tools and the oom jobs' inputs, and is a second channel the lint does not see.

### D18. `--emit schedule` and the key `schedules` [decided]

- **Decision:** keep both names and say the pair where the names are documented: `cli/README.md` gains a table of
  the values of `--emit` with the key each adds to the result (`schedule` adds `schedules`, the list of every
  schedule of the entry), read from `core/src/emit.def` by a case (S51). Reason: the key is in
  `schemas/result.schema.json`, `renderers/lib/schedule.mjs:21` and the bindings; renaming it is a new
  `schemaVersion` for every reader, while the value names one section and the key holds a list. (Decided by the
  owner, as recommended, 2026-12-17.)
- Not taken: the value renamed `--emit schedules` with `schedule` refused as an old name (the scripts that write
  `--emit schedule` change; 96 uses of `--emit` in tests and samples, §3); and the key renamed `schedule` with
  `schemaVersion` 4 (the renderers, the bindings and the schema change with it, a later plan's size of change).

### D19. A schema of `out/index.json` [decided]

- **Decision:** `schemas/index.schema.json` describes the file `build` writes (`schemaVersion` 1; `entries`, each
  with `module`, `entry`, `status`, `errors`, `warnings`, `infos`, `dir`; no other key), and `G-API-SCHEMA`
  (`scripts/rules_build.py api-schema`) builds each sample in a scratch copy and validates its `out/index.json`
  against it with `tools/jsoncheck/validate.py`; a case of `scripts/test-rules-build.sh` feeds an index without
  `entries`. The file's content does not change. (Decided by recommendation; reason: the result has a schema and the
  index, which `renderers/test/book-from-index.test.mjs` reads, has none (D8-14); a schema of the present form is
  the smallest step that lets a change of it be caught.)

### D20. The usage and `cli/README.md` [decided]

- **Decision:** the usage says `ozen bundle [ENTRY|DIR] [-o FILE]`, as `cli/README.md:14` does and as the command
  does (D8-11); `cli/README.md`'s block of commands lists `debug embedded-std` and `debug embedded-estimates`, and a
  case compares its lines with the usage's command lines (S52). The README gains one paragraph on the rules of this
  plan (a flag once, a value that names something, the commands a flag applies to, the entry spec and its errors),
  with a `<!-- run: -->` example of a target that names no entry, which `G-DOCS-EXAMPLES` runs (S54), and the table of
  D18. `reference/language.md`'s row of `debug entry` (`:2148`) says what D10 makes it print (S55). (Settled by the
  brief's scope (D8-11) and the overview's rule that a document's examples run at a gate.)

### D21. The copies of the flag list in the comparison tools [decided]

- **Decision:** `scripts/cli_flags.py` parses `cli/src/flags.def` (the flags, whether each takes a value, and the
  commands and forms that read it) and is the one place the tools learn it: `scripts/compare-outputs.py`,
  `scripts/check-format-same.py`, `scripts/check-emit-same.py` and `scripts/check-ir-invariant.py` take their sets of
  valued flags from it and drop, for each path they run, the flags the path's command does not read (D9); their role
  sets (`OUTPUT_VALUED`, `OUTPUT_BARE`, `CHOOSING`, `DROPPED`, `PASSED_FLAGS`) stay in the tools, and the lint checks
  that they name registry flags only; `scripts/run-golden.sh:90`'s list of passed flags, in Bash, is checked the
  same way (S3). (Settled by U3: a flag is defined once; the audit found that `check-format-same.py`'s `VALUED` lacks
  `--name` and that two more copies exist, and that keeping the copies would make every refusal of D9 a failure of
  the comparison on thousands of runs (its H2: 453 runs of `debug.definitions` and of `debug.entry` with a context's
  `--kitchen` or `--options`, 222 with `--entry`).)

### D22. Red-first for the CLI cases and the case table [decided]

- **Decision:** `scripts/check-red-first.sh` runs one CLI case with `scripts/run-cli-tests.sh OZEN tests/cli --only
  NAME` (`:94`), but `run-cli-tests.sh` has no `--only` and exits 2 on it (probe `ce/only`), so every new CLI case
  counts as red whatever it does. Plan A mends it before this plan's range start: its D21 (decided by the owner, as
  recommended, 2026-12-17) gives `run-cli-tests.sh` `--only NAME` (its S105: that case alone; an unknown name fails)
  and makes `check-red-first.sh` run each new test at its own commit before its parent, reporting `cannot run` when
  it does not pass there (its S106), in its P2-1. This plan adds what plan A cannot, since the table is this plan's:
  `scripts/check-red-first.sh`'s `expectation_kind` (`:51`–`:61`) learns `tests/cli/flag-cases.tsv`, run through
  `flag-matrix.sh` with only the lines the commit adds, at the commit and at the parent as plan A runs a new case, so
  a new line must pass at its commit and fail at its parent (the audit's M5). P0-1 confirms plan A's change at the
  range start (§3.1); if it is missing, P1-1 adds `--only` as plan A's S105 states, with plan A's cases. (Settled by
  the fact and plan A's D21: this plan adds most of its tests as CLI cases, and red-first must see them.)

### D23. `--version` [decided]

- **Decision:** `--version` is a command, a row of the command list (D5), not a flag: `ozen --version` prints the
  version and exits 0, and `--version` with any other argument is refused (`cli: --version takes no other argument`,
  exit 2). Today `ozen --version --strict` prints the version and drops the switch, `ozen --version --version` prints
  the usage, and `ozen check --version` takes `--version` as a target and checks the whole project with exit 0
  (`take_options` passes it as a positional, `cli/src/main.c:329`; the audit's H5). (Settled by U5: each of the three
  drops or misreads an argument.)

### D24. A FILE target [decided]

- **Decision:** outside a package, a FILE target is the project itself, as today: `check FILE` checks the whole
  file whatever the number of its entries (1,081 single-file goldens have one entry, 434 more than one and 115 none),
  and `render FILE` takes the default entry. Inside a package, a FILE target reads the whole package and names the
  file's module, as `MODULE` does (one entry: that entry; several: `NAM009`; none: `NAM010`), for every command.
  Reason: today `check FILE` in a package reads that file alone, so its imports are `NAM007 unknownModule` (probe on
  `samples/T1`: `check buriDinner.ozen` gives 3 `NAM007` among 9 errors), while `render FILE` in the same folder
  takes the module's entry, so the two commands disagree (U2); reading the package and naming the module makes
  `check`, `render`, `bundle` and `debug` agree. (Decided by the owner, as recommended, 2026-12-17.)
- Not taken: inside a package, a FILE target reading the file alone for every command (`render` and `bundle`
  included), with the imports' `NAM007` as the documented answer and `MODULE` as the way to check a file with its
  package.

### D25. The end [decided]

- **Decision:** the last commit writes §9's end, moves this file to a line of `plans/README.md` and removes the
  overview item, with `scripts/rulesync.sh generate`; the goals `G-CE-*` leave with the file; `G-CLI-FLAGS` stays a
  `lint` row, and the new cases stay under `G-CLI-TESTS`. (Settled by the overview's Plans.)

---

## 3. Facts (2026-12-17, at writing; taken again by P0-1 at the range start)

- **At the range start** (P0-1, `a12ebfd0`): plans A, G, B1 and B2 ended and `v0.9.0` is published (2026-12-18, 4
  assets; the estimates `0.5.0`). The line numbers below are `7afe2769`'s; each task finds a place by its name.
  `tests/cli` has 61 cases (B1 and B2 added four); `cli/src/main.c`'s `flag_rows` has 27 rows. Plan A's
  `run-cli-tests.sh --only NAME` and red-first's run of a new test at the end of its range (`cannot run`, `gone`) are
  on `main` (D22 finds them done); a line of `scripts/red-first-exceptions.txt` is `SHA cannot fail first because
  REASON` and names a commit after the one that adds it (the list is empty after the release); a `--changed` line of
  every context needs `except`, `info-only`, `same-diff:` or `mask REGEX:`; a goal of a plan gate carries the plan's
  prefix (so `G-CE-CLI-FLAGS` until P3-3, D3 re-decided); A's `G-CORE-SPEED` and `G-REPO-PUBLIC` replace `G-CE-TIME`
  and `G-CE-PUBLIC` (D3); every subcommand of `scripts/rules_*.py` ends `NAME: N items, F failed`. B1 made a key
  written twice `NAM014` at load (`ozni_project_load`), which stops `debug definitions`, `render` and `bundle`; B2
  made `SAF008`, `PKG015`, `NAM024`, `TYP043` and the `SYN`/`MAC` stops fixed, and `render` of a project with a load
  error prints it and exits 1. B2's P3-1 changed `dependency_at` (file 0's empty span is the project's), which
  `bundle` with no entry (`NAM009`) now shows. Rules of the language go to `reference/` (`G-DOCS-ONE-PLACE`).
- **Found by P1-1 and P1-2.** The registry row is `OZEN_FLAG(LONG, SHORT, VALUE, KIND, FIELD, SLOT, REPEAT, COMMANDS,
  HIDDEN, LINE)` (FIELD the options field a flag replaces, which `check-tables.py` pairs with the reference; SLOT the
  `&opt.x` it fills); the commands are `OZEN_COMMAND(ID, NAME, BIT)` with five `OZEN_COMMAND_SET`s (CHECKING_DEBUG,
  PROJECT_DEBUG, RUNS, CORE, EVERY), and the renderer's list is `OZEN_RENDERER_ARG(ID, TEXT)`. HIDDEN is in use already:
  `USAGE_LISTED` or `USAGE_IN_COMMAND` (`--help`, `--name`, `--no-spans` and `--rules` are named in the commands'
  lines); Phase 3 adds a third value for `--fail-alloc-at`. `scripts/check-tables.py` and `scripts/rules_docs.py`
  read `flags.def` now (P1-3's `cli_flags.py` takes their parsers). `unread_flag` keeps the range start's rule until
  P3-2, and `--name` outside `init` stays `cli: unknown option` until Phase 3. 63 argument forms give the same output
  and status on both builds. The range start has 60 CLI cases (61 `.sh` files with `lib.sh`). Red-first reads a new
  line of `tests/cli/flag-cases.tsv` as the kind `table`, run alone with `tests/cli/flag-matrix.sh OZEN TABLE` (with a
  second argument it runs that table only and skips the loop over the commands a flag is not listed for), first at
  the end of the range, then at the commit that adds it; blank, `#` and `n/a` lines are no test, a moved line is not
  new, a line removed later is `gone`. So P1-3's lines that pin the range start's behaviour are green at their commit
  and need a line of `scripts/red-first-exceptions.txt` in a later commit.
- **Found by P1-3.** `scripts/cli_flags.py` is the one reader of `cli/src/flags.def`; `check-cli-flags.py` reads the
  role sets of the comparison tools by their syntax tree (an upper-case set, tuple or list of strings only), since
  `compare-outputs.py`'s `CONTEXT_PATHS` and `GLOBAL_PATHS` name `--version` and `--bogus` on purpose;
  `check-emit-same.py` and `check-ir-invariant.py` hold role sets but no list of valued flags; D21's list of role sets
  lacks `OUTPUT_FLAGS`. `G-CE-CLI-FLAGS` ends `cli-flags: 31 flags, 124 aspects, 0 missing, 0 stale, 0 unregistered`
  (a line written badly counts stale and missing); the table's 29 run lines pin the range start (80 `n/a: until
  Phase 3`, 1 `until Phase 2` for `--entry`). The driver's loop over the commands a flag does not name (S20) waits
  for P3-2: at the range start `init` refuses the renderer's flags with the usage, not D9's words. `render --lang xx`,
  `--dialect nosuch` and `--stage nosuch` render with exit 0 (`lang="xx"`), and `render -o nodir/x.html` prints node's
  stack and exits 1; they are pinned as they are, a silent drop no decision takes up (§8). `flag-matrix.sh` needs
  node (`scripts/cli-case-tools.txt`); `test-pre-commit.sh` copies `cli_flags.py`.
- **Found by P2-1 and P2-2.**
  - The readers of an entry (§3.1, P2-1): the only places that compared an entry with a name were `run.c`'s
    `eval_entry` (`is_entry` by `str_is`) and the loop of `ozni_sema_run`, `sema.c`'s `ozni_sema_entry_reached`, and
    `bundle.c`'s `build` (`e->name == entry`); `render.c` prints `set.entry`; `resolve.c`'s `load_bundle` sets it.
    `plan.c`'s `su->entry`, `ledger.c`'s `pu->entry` and `estimate.c`'s `entry` are a schedule's units, not entries.
    `sema.c`'s `ozni_sema_check_diners`, `ozni_sema_make` and `run.c`'s outputs test `set.entry != nullptr` as
    "a spec was given" and are unchanged.
  - How a qualified spec reaches the run (§3.1, P2-1): `ozni_project_entry` (`core/src/resolve.c`) stores the resolved
    definition in `ozni_project` (`entry_mod`, `entry_node`) and replaces `set.entry` with the entry's name, so the
    result's `entry` is the name; `run.c`, `sema.c` and `bundle.c` ask `ozni_project_is_entry`. A run that stops
    before the resolution (a syntax error, an input over a limit) keeps `set.entry` as given, so the command passes
    the name as `entry` and the module as `target` (`ozni_settings.target`), not `MODULE.NAME`, and the result's
    `entry` stays the name.
  - The listing and a syntax error (§3.1, P2-1): `OZNI_MODE_ENTRIES` lists only when the project parsed with no
    syntax error and no limit hit; a recovered parse is never listed, so the question of the entries after a
    recovery does not arise. Other errors of the load (NAM, PKG) do not stop the listing; build builds each entry
    with its errors, as at the range start.
  - "The package's `entry:` field" of D10 and S72 is the `entry:` field of a bundle's header (`load_bundle`);
    `package.ozen` has no `entry` field (`PKG unknownPackageField`). A dotted value (`entry: demo.home.lunch`) parses
    as `Member` nodes, whose text is the last name only; `load_bundle` now takes the text of the value's span.
    `build` lists every entry whatever the field says (the field is dropped for the listing only).
  - The range start's default (`ozni_render_entry`) counted the recipes and menus of every module but std's,
    dependencies included, so a package with a dependency that holds a recipe was `NAM009` for `debug entry`,
    `render` and `bundle`, and `build` built the dependency's entries. The resolution looks at the project's own
    modules only (no package, the root package, or a bundle's packages), as §0 defines an entry: 18 contexts of
    `tests/golden/packages/dep-*` change.
  - `MODULE` in a spec is the module's path in the project: a module of the root package without the package's
    name (`a`, `menus.meals`; the core's module name is `demo.a`), a single file's stem, and a bundle's module by its
    full name (`book.soup`). A bundle made from `home.lunch` of the package `demo` writes `demo.home.lunch`.
  - `NAM009` lists `MODULE.NAME` when a spec or a target is given, and the bare names, as at the range start, for the
    default (no spec): `modules/entry-multiple`, `render-entry.sh` and `bundle`'s default keep their text.
  - `debug std-check` exiting 0 with `result error` (D16) was not in `core/src/check.c` but in `cli/src/main.c`:
    `emit_text(&a, ozni_run_text(..., &has_errors), has_errors)` read `has_errors` before the call (the order of a
    call's arguments is unspecified; gcc evaluates it first). The call is split. The same line served `debug
    annotations`, `fields`, `embedded-std` and `embedded-estimates`, which print no result with an error.
  - A FILE target `package.ozen` (or `./package.ozen`) inside a package names the package itself, as no target:
    `tests/cli/init-check.sh` (`check package.ozen` after `init`) keeps passing. A FILE of a dependency names a
    module with no entry: `NAM010` with the path (`packages/dep-allergen-kind`'s `check deps/bakery/bread.ozen`).
  - `tests/golden/decl/package.ozen` was a loose single-file golden named `package.ozen`; under D24 it made
    `tests/golden/decl` a package for every FILE of that folder (the range start's `build` and `render` of those
    files already read the folder). It moved to `tests/golden/decl/package/` (`args`: `debug ast --no-spans
    package.ozen`), and its old path is a line of §9.
  - `build FILE` outside a package with several entries or none was refused at the range start (`cli: several
    entries; choose one of: …`, `cli: no entry matches X.ozen`, exit 2); D14 and D24 make it build every entry, or
    none with `build: 0 entries, 0 passed` and exit 0: 486 contexts of the single-file goldens, each on `build`,
    `build.sarif` and `build.estimates-off`. §4.14 counted only the 2 indented entries and the syntax errors.
  - `build --entry NAME` with no target builds that entry only (S35): 55 contexts of `samples` and
    `modules/qualified-make` that give `--entry` change their three `build` paths.
  - `build` of a project the core cannot list: 91 contexts (the goldens with a syntax error, a removed word, a limit
    under `--max-*`, and `dep-error-safety-broken`, whose dependency has a syntax error), where §4.14 said 59.
  - A recipe whose name is refused (`NAM024 reservedName`) defines no entry (`names/dirt-allergen-reserved`: `build`
    lists none). A bundle's entries are named by their parsed modules (`out/book/soup/`, not `out/FILE/`; 15
    contexts). Two modules with a recipe `soup` (`bundle/import-two-versions`) are built each by its definition,
    where the name checked both.
  - `render` takes its entry from the core's list (`OZNI_MODE_ENTRIES` with `pick`): with no target and no `--entry`
    it takes the default only when the project has no error, as `debug entry` does, so an error of the load or an
    ambiguous default is printed as `check` prints it (as at the range start); a target or `--entry` that names
    nothing or several, and a syntax error, are printed the same way; a result with an error still goes to the
    renderer until P2-3.
  - `debug definitions TARGET` resolves the target (`NAM010`, `NAM009`) and prints the project's definitions; it
    does not read `--entry` (cleared before the run).
  - A target that names an entry, not a module (`check plainRice` where the module is `rice`), is `NAM010` (D10);
    `tests/cli/es-flag-commands.sh` names the module.
  - The unit cases of `core/tests/unit/test_api.c` are no expectation kind of `scripts/check-red-first.sh`; they were
    run at the parent by hand (3 failed, `unit: 37 tests, 3 failed`). Adding them needs `core/tests/unit/tests.def`,
    which `G-CE-SURFACE`'s list of `core/` files lacks.
  - `debug-status.sh` came with P2-1 (§5.2 puts it in P2-2), since D16's fix is in P2-1's commit.
  - S30's first "Break it by", "split at the last dot only", cannot be told from the implementation: the resolution
    compares the spec with the whole `MODULE.NAME` text, which a split at the last dot reproduces. The second, "print
    the spec as given", fails `modules/entry-two-modules` and `api_entry_qualified`.
  Corrections of §4 and §4.14 found there:
  - S28: the position holds (the first file's `1:1`, the file 0 of the sorted paths).
  - S29, S33, S70, S71: `NAM009` with `MODULE.NAME`, sorted; the default's `NAM009` keeps the bare names (above).
  - S36: "a syntax error, an input over a limit" — the listing also stops for `MAC00x` limits under `--max-*`.
  - S72: the field is the bundle header's `entry:`; a target cannot be given beside it (a bundle file is outside a
    package, where a FILE is the project), so its path is `--entry` over the field (`entry-default.sh`).
  - New, for §4.7 (D10, D24): a FILE target `package.ozen` names the package; a dependency's FILE is `NAM010`; the
    default and every spec look at the project's own modules only.
  - §4.14 Phase 2: the lines of P2-1 and P2-2 are 707 `CONTEXT | *` lines, not `* | build`: a line of the context `*`
    needs `except`, `info-only`, `same-diff:` or `mask` (`docs/gates.md`), and the build differences vary by input.
    Groups: 486 single-file builds (D14, D24), 91 unlisted projects (D13), 55 `--entry` builds (S35), 23 `decl/` files
    and the moved golden (2 lines), 18 dependencies' entries, 15 bundle modules, 11 new goldens of P2-1, 2 bundle
    fields, 2 reserved names, 1 dependency FILE, 1 shared name.
  - §4.15 and `G-CE-SURFACE`: `core/tests/unit/tests.def` (the three unit cases) and `scripts/test-rules-core.sh`
    (`unit-list`'s counts 34 to 37) change with P2-1; `G-CE-SURFACE`'s second `git diff` wants
    `':!core/tests/unit/tests.def'`. `tests/golden/decl/package/` and the changed cases (`entry-ambiguous.sh`,
    `entry-forms.sh`, `es-flag-commands.sh`, `sc-stops-fixed.sh`, `flag-cases.tsv`, `dep-allergen-kind`,
    `duplicates/bundle-header`) belong to P2-1 and P2-2's files.
- **Found by P2-3.**
  - `render` (`cli/src/main.c`) runs the entry's JSON result as before; when it has an error, it runs the text
    check of the same entry (`text_run` in `OZNI_MODE_CHECK` with the resolved name and module, the same flags) and
    prints it with `emit_text`, exit 1, without building the node command. A result that reaches node has no error,
    so `render` exits with node's status (the range start's `result_failed(json) ? 1 : 0` after node is gone). A
    listing error (a load error, an ambiguous default, `--entry nosuch`) was already printed as `check` prints it
    by P2-2 (S45 held at the parent of P2-3's code).
  - The text check reads `--fixes` (`settings.fixes`), so `render --fixes` on an error result prints `fixes=[…]` as
    `check --fixes` does; the registry says `render` does not read `--fixes`, so P3-2 refuses it.
  - `renderers/cli.mjs`'s guard refuses a result without an error when its `entry` is named and no `ir` item has
    that name, or when `entry` is `null` and `ir` is missing or empty: `render: the result has no entry`, exit 2.
    A named entry missing from `ir` rendered the last dish of the result (`entryIr`'s fallback) before; the
    fallback stays in `renderers/lib/recipe.mjs` for a result of the whole project, and no file of `renderers/lib`
    changes.
  - The render lane of `scripts/check-format-same.py` (`G-API-FORMATS`) runs for every input whose text check
    exits non-zero: `render` with a node stand-in (`OZEN_NODE`, an empty `OZEN_RENDERER`), compared with `check
    --entry E` for the entry `E` that `debug entry` names (or with the input's own `--entry`), or with `debug
    entry`'s output when it cannot name one; a passing check of `E` wants node started and exit 0. Each command
    gets the flags the registry lists it for (`read_by`, from `cli_flags.py`), so P3-2's corrected cells reach the
    lane with no copy (D21). Over the goldens and samples at P2-3: 1,828 inputs, 1,185 renders, of which 544 take
    the entry `debug entry` names, 112 the input's own `--entry`, 529 a default `debug entry` cannot name (an
    ambiguous default or a load error), and 2 start node (the whole project fails, the entry's check passes);
    `formats: 1828 inputs, 0 differ`. The whole goal took 2.8 s wall on this machine (one run).
  - The changes of `G-CE-SAME` are 699 runs, each `CONTEXT | render`, each only `stdout` (status 1 on both builds):
    the comparison's node stand-in (`cat`) printed the result's JSON at the range start, and prints nothing now,
    since node is not started; `render` prints `check`'s text. Compared alone (the build of P2-2's end against
    `HEAD`, on `HEAD`'s inputs, no line), these are the only 699 differences: `compare: 2915 contexts, 91184 runs,
    699 differ`. 89 of the contexts already had a `CONTEXT | *` line of P2-1 or P2-2 (55 single-file builds, 29
    `--entry` builds, 2 bundle modules, 2 new goldens of P2-1, 1 unlisted project); the `render` line is the more
    specific and none of those lines goes stale.
  - Red-first: `tests/cli/render-errors.sh` and `renderers/test/cli-guard.test.mjs` are added in their own commits,
    before the code, and fail there; the cases `render-same` and `render-differs` change
    `scripts/test-check-format-same.sh`, which red-first does not read (it reads added files only); at the parent of
    the lane they gave `check-format-same: 18 cases, 2 failed` (by hand).
  Corrections of §4 found there:
  - S44: holds as written; `E` is the entry the core resolved with its module (`--entry E` beside the target the
    command was given). When the core cannot take a default, `render` prints what `debug entry` prints (P2-2).
  - S46: the guard also refuses a result whose named `entry` has no `ir` item (it rendered another dish).
  - §4.14 Phase 2: the `render` lines are 699 `CONTEXT | render` lines, not `* | render`: a line of the context `*`
    needs `except`, `info-only`, `same-diff:` or `mask`, and the range start's output (the result's JSON, through the
    comparison's `cat`) and `HEAD`'s (`check`'s text) share no pattern such a rule could name.
  - §4.15 and `G-CE-SURFACE`: P2-3 touched `cli/src/main.c`, `renderers/cli.mjs`, `renderers/test/cli-guard.test.mjs`
    (new), `scripts/check-format-same.py`, `scripts/test-check-format-same.sh` and `tests/cli/render-errors.sh` (new),
    as §7 lists; no file of `core/`.
  - R5 (the cost of the lane): measured above; the lane adds a `debug entry` and a `check` beside each `render`, not
    only a `render`.
- **Found by P3-1.**
  - `take_options` (`cli/src/main.c`) reads the registry's `REPEAT`: a row of `REPEAT_ONCE` given twice, in any mix of
    its long and short forms, is `cli: --X given twice` (the long form); a valued flag that is the last argument, or
    whose next argument is a registry flag (`find_flag`), is `cli: --X needs a value`; an empty value is `cli: --X names
    nothing`. `--prefer` is a list like `--emit`: its row's `KIND` is the new `FLAG_LIST`, and an empty item or an item
    named twice of either is `cli: --X names nothing` or `cli: --X names ITEM twice`; `--emit`'s `list[256]` is gone
    (the items are read in place). A refusal is printed and the command returns 2 before any command runs, so nothing
    is written (S19).
  - `--help` is read by `help_first` in `main` before `take_options`: with `--help` or `-h` anywhere (a valued flag
    takes the next argument as its value unless it is a registry flag), the usage is printed with exit 0, unless an
    unknown flag is among the arguments, which is `cli: unknown option: --bogus`, exit 2. `init` is read the same way
    now: `init --bogus --help` printed the usage with exit 0 at the range start (its own scan for `--help`) and is
    exit 2 now.
  - `init` reads `--name` through `take_options` (`opt.name`), so `init a --name x --name y`, `--name ""` and a
    missing value are the same refusals; another flag given to `init` still prints the usage until P3-2 (S26).
  - `--allow`, `--warn`, `--deny` keep their names in arrays that grow (`level_names`, `level_kinds`, `level_flags`),
    with no cap (S66). Two names are the same diagnostic when they are the same text, or when `ozni_diag_lookup`
    reads one as a code whose name is the other; the message prints the diagnostic's name and the flags in the order
    given: `cli: criticalPath given to --deny and --allow` for `--deny SCH009 --allow criticalPath`, and `cli:
    criticalPath given twice to --deny` for `--deny SCH009 --deny criticalPath`.
  - A code alone is no level name, at the range start and now: `core/src/levels.c`'s `known` reads a diagnostic's
    name, a category of three capitals, a group or a check, so `check --deny SCH009` is `NAM017 unknownDiagnostic`
    (exit 1). §3's "`--deny SCH009 --allow criticalPath` denies in either order" is not the range start's behaviour:
    there the deny is `NAM017` and the allow hides `SCH009`. D7's refusal of a code and its name stands (the two
    still name one diagnostic). S13's not-applicable example `--allow ASM --deny ASM010` is `NAM017` for the code; the
    table's line is `--allow ASM --deny estimatedDuration` (ASM010's name), green at its parent and excused in
    `scripts/red-first-exceptions.txt`.
  - §3's "none gives a flag twice but `--allow`, `--warn` and `--deny` with different names" missed
    `tests/golden/safety/cli-allow-saf.ozen`, whose one run gave `--allow SAF --warn SAF` (the same category to two
    flags), which D7 refuses. The golden runs the two flags apart (`// args: check --allow SAF`, `// args: check --warn
    SAF`); each run prints what the one run printed, one line lower. Its old context and the two new ones are lines
    of §9.
  - `scripts/compare-outputs.py`'s global path `option.missing-value` (`check --kitchen`) printed the usage and now
    prints `cli: --kitchen needs a value` (exit 2 on both builds); a line of §9.
  - `tests/cli/flag-matrix.sh` writes `out/kept.txt` in each line's project and wants a line whose status is 2 to
    leave the folder as it was (S19, S9's side effect); `tests/cli/es-flag-values.sh` wanted the usage for `check
    rice.ozen --estimates` and wants `cli: --estimates needs a value` now (changed in its own commit before the code).
  - Red-first: the 83 new run lines of `flag-cases.tsv` (the `twice` and `empty` aspects, 55 `n/a: until Phase 3`
    lines replaced) and `tests/cli/help-first.sh` fail at their parent; `G-CE-CLI-FLAGS` counts 25 `n/a: until Phase 3`
    lines left, all `unread`, for P3-2.
  - `scripts/check-emit-same.py`'s build lane checked each built entry with `check ARGS --format json --entry ENTRY`,
    where ARGS are the input's own arguments, so the 160 runs of inputs that give `--entry` gave it twice and were
    refused (`G-API-EMIT-SAME` failed at the code). The lane drops the input's `--entry` first (`without_entry`):
    `build --entry X` builds X only (S35), so the entry checked is the same. The self-test case
    `entry-given-once` of `scripts/test-check-emit-same.sh` (a stand-in that refuses a second `--entry`) came first and
    failed at its parent. The other tools (`compare-outputs.py`, `check-format-same.py`, `check-ir-invariant.py`) give
    no flag twice: `G-CE-SAME`, `G-API-FORMATS` and `G-API-IR-INVARIANT` pass.
  - Left as it is, out of this plan's files: `core/src/levels.c` reports `SAF002 fixedSeverity` for a command-line
    level through a 64-bit mask (`by < 64`), so a SAF selector given as the 65th or a later level name keeps SAF's
    severity fixed but prints no `SAF002` line. S66 holds (the 65th name is read); the missing line is a silent drop
    for plan E's one judgment of limits or P4-2's audit.
  Corrections of §4 found there:
  - S13: the example `--deny SCH009 --allow criticalPath` holds as a refusal, with the message naming the
    diagnostic by its name; "where today the deny wins in either order" (D7) is not the range start's behaviour (above).
    The not-applicable example is `--allow ASM --deny estimatedDuration`.
  - S64: `init` with an unknown flag beside `--help` exits 2 as every command does (it printed the usage).
  - §4.14 Phase 3: P3-1 adds `<global> | option.missing-value` and the three lines of `safety/cli-allow-saf`.
  - §4.15 and `G-CE-SURFACE`: P3-1 touched `cli/src/flags.def`, `cli/src/main.c`, `tests/cli/flag-cases.tsv`,
    `tests/cli/flag-matrix.sh`, `tests/cli/help-first.sh` (new), `tests/cli/es-flag-values.sh`,
    `tests/golden/safety/cli-allow-saf.ozen` and `.out`, `scripts/check-emit-same.py`,
    `scripts/test-check-emit-same.sh`, `scripts/red-first-exceptions.txt`; §7's row of P3-1 lacks the last seven
    (`check-emit-same.py` and its self-test are in P3-2's row); no file of `core/`.
- **Found by P3-2 and P3-3.**
  - §4.6's cells, confirmed cell by cell (the draft of §4.6 holds the evidence): the project's debug (`debug modules`,
    `definitions`, `entry`) reads `--kitchen`, `--options` and the condition flags, whose FILE values and conditions
    become the sources `<kitchen>` and `<options>` of its run, and `--record`, under which the load checks annotations
    (`tests/golden/defs/annotation-forms.ozen`: `debug definitions --record` is `TYP001`, exit 1); `--fixes` is read by
    every command that prints the analysis's diagnostics as text: `check` in text, `build` (`ir.txt`), `render` and
    `bundle` (their error lines) and the checking debug in either format of `debug schedule`. The other cells hold.
    D9's example "`debug modules --kitchen K`" holds for a kitchen named, not for a FILE. P2-3's "P3-2 refuses `render
    --fixes`" is superseded: `render` reads it, and its error output is `check --entry E --fixes`'s.
  - The forms are rows of the registry: `OZEN_FORMAT(ID, NAME, BIT)` (`text`, `json`, `sarif`) and `OZEN_FORM(LONG,
    COMMANDS, FORMATS, MESSAGE)`: `--format` with `build` in `sarif`, with `debug schedule` in `text` and `json`;
    `--emit` with `check` in `json`; `--fixes` with `check` in `text`. A run's format is the value of its first
    `--format`, `text` without one. `scripts/cli_flags.py` reads both (`reads`, `kept`, `kept_argv`), and
    `check-cli-flags.py` reports a form that names no flag row (through the parser's problems).
  - `take_options` (`cli/src/main.c`) refuses an unread flag where it stands, after the flag-level refusals of P3-1
    (given twice, a missing or empty value, an empty or repeated list item) and before its value is read: `check --kind
    recipe --kitchen a --kitchen b` reports `--kind`, and `check --emit bogus` reports `--emit` (the range start
    printed the usage); `check --format json --emit bogus` still prints the usage (S18), and an unknown `--format` value
    is not judged by a form, so `build --format bogus` prints the usage. The command and the format are found first by
    `scan_args`, which replaces `help_first`'s loop (the same reading of the arguments: a valued flag takes the next
    argument unless it is a registry flag). With no command found (`ozen --strict`, `ozen --kind x`), no flag is
    judged and the usage is printed; at the range start `ozen --kind x` was `cli: --kind applies to render only`.
  - `init` reads its flags through the registry like every command: `init a --kitchen home` is S20's refusal (S26),
    and `--name` given to another command is `cli: --name applies to init only`, where it was `cli: unknown option:
    --name`.
  - `tests/cli/flag-matrix.sh` with one argument gives every flag (its long form, with the value `x` when it takes one)
    to every command its row does not list but `--version` (D23's own refusal, `tests/cli/version.sh`), in a project of
    its own, and wants exit 2, a first line `cli: FLAG applies to …` and the folder unchanged: 383 runs at P3-2's end;
    it prints `flag-matrix: N lines, M commands outside the rows, F failed`. With a table (red-first's run) it skips
    them.
  - The table's 25 `n/a: until Phase 3` lines (all `unread`) became 43 `unread` cases, and one more `--kind` case pins
    the order (S68): 44 new lines, each failing at its parent (`scripts/check-red-first.sh main..HEAD`: `9 commits, 2
    with expectations, 0 excused, 0 not red, 0 stale`, so no line of `scripts/red-first-exceptions.txt` is needed);
    `G-CLI-FLAGS` counts 0 `until Phase 3` and the table has 50 `unread` lines.
  - The comparison tools (D21): `compare-outputs.py` builds each context path's argv with `kept_argv`, so a context's
    `--entry`, `--allow`, `--warn` and `--deny` no longer reach `debug definitions` (and the levels not `debug entry`),
    and the two text emit paths are gone: 2,059 contexts × 2 = 4,118 runs fewer (`compare: 2916 contexts, 87107 runs`
    at P3-3's end, against 91,184 at P2-4). `check-format-same.py`'s three formats and its render and `debug entry`
    lanes take the flags each reads (`in_format`, `read_by` through `kept`); `check-emit-same.py` runs `--emit` with
    JSON only (its text and SARIF runs are the run without `--emit`) and gives every run through `kept_argv`
    (`G-API-EMIT-SAME`: `emit-same: 1251 contexts, 16850 runs, 0 differ`). `check-ir-invariant.py` passes only flags
    `check --format json` reads and is unchanged. No input's argument line (2,003 lines of `tests/golden`, `samples`
    and `renderers/test/inputs`) gives an unread flag, so no `as-written:` run is refused (S27).
  - `test-compare-outputs.sh`'s `share-rounding` counted the two text emit paths (63 runs of a one-file context, now
    61, 34.4% allowed); it changed in its own commit before the tool.
  - `--version` (D23, P3-3): `main` refuses it beside any other argument wherever it stands, after `--help`, with
    `cli: --version takes no other argument` (the name from its command row); `ozen check --entry --version` is the
    same refusal (the value is the command's text).
  - `--fail-alloc-at`'s row is `USAGE_HIDDEN` (P3-3); `help-registry.sh` wants it the only hidden row and absent from
    `--help`. `cli/README.md` still describes it (its line 238 at writing); D17 wants the README not to print it, which
    P4-1's work on `cli/README.md` carries out.
  - `G-CE-CLI-FLAGS` became `G-CLI-FLAGS` with the gate `lint` and no tools (P3-3); `scripts/goals.sh --lint` runs it
    (`lint: 51 goals`, about 6.6 s on this machine with a build in the background).
  - The changes of `G-CE-SAME` at P3-3's end are 4 runs, all of `<global>`: `usage`, `option.format-unknown` and
    `option.estimates-unknown` (the usage's `bundle [ENTRY|DIR]` line and no `--fail-alloc-at N`) and
    `option.emit-unknown` (`check --emit bogus` is the refusal of `--emit` outside JSON); with their lines,
    `compare: 2916 contexts, 87107 runs, 0 differ, 3352 allowed, 0 stale, 3.8% allowed`.
  Corrections of §4 found there:
  - §4.6: the cells of the project's debug for `--kitchen`, `--options`, the condition flags and `--record`, and the
    row of `--fixes` (the draft of §4.6).
  - S22: `--fixes` is refused with `check --format json` and `--format sarif` only.
  - S26: holds; `--name` outside `init` is S20's refusal.
  - S27: the tools drop by command and form (`kept_argv`), not by command alone.
  - S68: holds for an unread flag before a flag given twice; a flag-level refusal comes before the value's meaning.
  - §4.14 Phase 3: P3-2 adds `<global> | option.emit-unknown`; P3-3 adds `<global> | usage`, `<global> |
    option.format-unknown` and `<global> | option.estimates-unknown`; no input's run changes.
  - §4.15 and `G-CE-SURFACE`: P3-2 touched `cli/src/flags.def`, `cli/src/main.c`, `tests/cli/flag-cases.tsv`,
    `tests/cli/flag-matrix.sh`, `scripts/cli_flags.py`, `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`,
    `scripts/check-format-same.py`, `scripts/test-check-format-same.sh`, `scripts/check-emit-same.py`,
    `scripts/test-check-emit-same.sh`, `tests/cli/lr-emits-same.sh`, `tests/cli/record-emit.sh` and `docs/gates.md`
    (§7's row lacks `tests/cli/flag-matrix.sh` and `docs/gates.md`; `scripts/check-ir-invariant.py` and `ci/goals.tsv`
    did not change); P3-3 touched `cli/src/flags.def`, `cli/src/main.c`, `tests/cli/help-registry.sh`,
    `tests/cli/version.sh` (new), `ci/goals.tsv` and `docs/gates.md` (§7's row lacks `docs/gates.md`; the table did not
    change); no file of `core/`.
- **Found by P4-1.**
  - The confirmation of §3.1 for P4-1: `grep -n 'entry' docs/concept.md` prints nothing (`grep -ci 'entry\|entries'`
    is 0), so plan G left no entry rule there and `docs/concept.md` does not change. The other documents that state
    an entry rule are `cli/README.md` and `reference/language.md`; `reference/ai-guide.md:68` and `:154` and
    `reference/agents-template.md` stay true.
  - `cli/README.md` already had the table of the `--emit` values with the key each adds (plan G), so
    `tests/cli/readme-emit.sh` passed at its own commit (`27ad0a05`) and is a line of
    `scripts/red-first-exceptions.txt`; removing `record`'s row makes it fail. The README's `--emit` paragraph said
    "On SARIF, on text output and on other commands it changes nothing" and its `--fixes` paragraph "It acts on `check`
    and on the `debug` modes", both untrue after P3-2; both were rewritten with the rules paragraph.
  - `G-DOCS-EXAMPLES`' count for `cli/README.md` was 6 at P4-1 (plan G had added examples), not 2 as §3 and S55 say:
    the new example makes it 7 (`ci/goals.tsv`), not 3.
  - The README's block of commands is the usage's 19 command lines (with `ozen --version` and `ozen --help`, which
    `readme-usage.sh` reads as command lines of `--help`), each with a comment.
  - `tools/jsoncheck/validate.py --schema FILE DIR` labels its summary `sarif: N files, M invalid` whatever the
    schema, and `tools/` is outside the plan's files (S57), so `api_schema`'s pattern for the index is
    `^sarif: ([1-9][0-9]*) files, 0 invalid$`; `api_schema` also wants as many files validated as samples built (a
    sample whose build writes no index fails). All 12 samples have a `package.ozen`; `G-API-SCHEMA` adds 25 items (12 samples built, 12 files valid, 1 count).
  - `build_one` writes `module`, `entry` and `dir` through `put_json_string` (`"` and `\` escaped, a byte below 0x20
    as `\u00XX`); the probe on a package with `a"b.ozen` and `c\d/e.ozen` gave invalid JSON at the parent. No input of
    the comparison has such a name, so no output changes (§4.14 Phase 4 holds).
  Corrections of §4 found there:
  - S51: the case `index-schema-broken` is four cases of `scripts/test-rules-build.sh`: `index-schema-broken` (no
    `entries`), `index-schema-no-status`, `index-schema-extra-key` and `index-missing` (a build that writes no
    index); the existing `api-schema-*` cases count 3 items more.
  - S55: the count of `cli/README.md`'s examples goes from 6 to 7.
  - §4.15 and `G-CE-SURFACE`: P4-1 touched `schemas/index.schema.json` (new), `scripts/rules_build.py`,
    `scripts/test-rules-build.sh`, `cli/src/main.c` (`put_json_string`, `build_one`), `cli/README.md`,
    `ci/goals.tsv`, `reference/language.md` (one row), `tests/cli/out-index-escape.sh`, `tests/cli/readme-usage.sh`,
    `tests/cli/readme-emit.sh` (new) and `scripts/red-first-exceptions.txt` (§7's row of P4-1 lacks the last); no
    file of `core/`, and not `docs/concept.md`.
- Taken at `7afe2769` (`ozen 0.8.0`, the estimates `0.4.0`) with `scripts/build-core.sh --only core-gcc-release`, on
  copies of `samples/curryRice`, `samples/T1` and of the findings' inputs in a scratch folder. Plans A, G, B1 and B2
  run between this writing and the range start; P0-1 takes these facts again and corrects what moved.
- **The flags** (`cli/src/main.c`): `flag_rows[]` (`:205`–`:241`) has 27 rows; `--help`/`-h`, `--no-spans` and
  `--rules` are compared by `strcmp` in `take_options` (`:339`–`:347`), and `init` parses its own arguments (`--name`,
  `init`, `:1638`–`:1650`; `main` looks for `--help` among them, `:1725`–`:1733`), so the command accepts 31 flags.
  `--version` is a positional to `take_options` (`:329`) and a command to `main` (`:1752`): `ozen --version --strict`
  prints the version, `ozen --version --version` the usage, and `ozen check --version` checks the whole project with
  `--version` as its target (the audit's H5). Other flag texts of `main.c` are the renderer's arguments
  (`:1252`–`:1258`, `:1275`: `--kind`, `--lang`, `--dialect`, `--stage`, `--output`, `--std`, `--project`, `--dep`). A
  valued flag takes the next argument whatever it is: `check --entry --strict` checks the entry `--strict`.
  `level_names[64]` (`:185`) caps the `--allow`, `--warn` and `--deny` names at 64; a 65th prints the usage. A valued flag's value is stored by `*row->slot
  = argv[++i]` (`:357`–`:358`), so a second occurrence replaces the first without a word; `--emit` ORs its bits
  (`:387`–`:410`); `--allow`, `--warn` and `--deny` append (`:370`–`:386`); a switch sets a boolean.
- **Given twice** (probes `ce/twice`, from the findings' `registry/r07` and `lang/p36`): `--options wheatFree --options
  plain` checks with `plain` (`result ok`) and the reverse with `wheatFree` (`SAF004`); `--entry toast --entry lunch`
  checks `lunch`; `--kitchen small --kitchen big` uses `big`; `--servings 2 --servings 5` gives 5; `--lang ja --lang
  en` renders English; `--format json --format text` prints text; `--estimates off --estimates on` is on; `--allow
  criticalPath --deny criticalPath` denies and the reverse allows; `--deny SCH009 --allow criticalPath` denies in
  either order (a code and its name); `init a --name x --name y` names the package `y`.
- **Naming nothing**: `--emit ""` and `--emit ,` with `--format json` print the result without a section and exit 0;
  `--prefer ""` runs as without it; `--prefer fewerWashes,fewerWashes` keeps both (`debug options`); `--entry ""`
  prints `result ok errors=0 warnings=0 infos=0`; `--allow ""` is `NAM017 unknownDiagnostic` (exit 1); `--kitchen ""`
  and `--options ""` are `cli: kitchen not found:` and `cli: options not found:` (exit 2); `--format ""` and
  `--estimates ""` print the usage (exit 2).
- **Unread flags** (D8-12; probes `ce/unread`): `render --format sarif`, `render --emit ir`, `render --fixes`, `build
  --emit record`, `debug ir --format json` run as without the flag, while `debug schedule --format json` prints the
  schedule as JSON (`core/src/run.c:16`; read by `scripts/collect-schedules.sh:35` for `G-SCHED-CHECK`, and the
  comparison's path `debug.schedule.json`); `check --format sarif --emit ir,schedule,steps,
  record` prints the same SARIF as without `--emit` (probe `ce/emit-sarif`); `build --format json` writes the same
  `out/index.json` as without it (probe `ce/build-json`); `bundle --kitchen small` and `bundle --servings 3` write the
  same bundle as without them, while `bundle --deny ASM` refuses it (the bundle is checked); `debug definitions
  --entry toast` and `debug modules --entry toast` print the same as without `--entry`; `check --emit schedule` and
  `check --emit steps` in text print the same as `check` (two inputs). The audit's probes add: `debug options
  --record` prints nothing more; `--strict`, `--record`, `--allow`, `--warn`, `--deny` and `--estimates` change no
  output of `debug definitions`, `modules` or `entry` (`--deny QQQ` gives no `NAM017` there); `debug ast` reads
  `--max-input-bytes` and `--fail-alloc-at` only; `unbundle` and `debug std-check` give the same output with
  `--max-steps 1` and `--max-depth 1`; `--fail-alloc-at` stops `debug fields`, `annotations` and `embedded-std`
  (`ozen: out of memory`, exit 2); `debug modules --kitchen nosuch` is `cli: kitchen not found` while a found kitchen
  changes nothing it prints. `--fixes` is read by the text output: `check
  --fixes` prints `fixes=[…]` (`tests/golden/diag/fix-suggestion.ozen`, `core/src/render.c:176`), while
  `--format json --fixes` prints the same as `--format json`. `unread_flag` (`:288`–`:308`) refuses only the flags
  after the `render:` line of the usage (`--kind`, `--lang`, `--dialect`, `--stage`, and `--output` outside `render`,
  `bundle`, `unbundle`).
- **The entries** (probes `ce/entry-forms` on `samples/curryRice` and `samples/T1`):
  - `check` with a target: `check` (`:1540`–`:1587`) sets the entry only when `split_target` gives a module and a
    name (`:1553`–`:1556`); so `check cookedRice` (a module with one recipe), `check curry`, `check sashimi` and `check
    nosuch` all check the whole project with exit 0 (D8-1), while `check curryRice.cookedRice` checks the recipe and
    `check curryRice.nosuch` prints `result ok … infos=0`.
  - `--entry nosuch`: `check` prints `result ok errors=0 warnings=0 infos=0` (exit 0), with `"entry":"nosuch"` in the
    JSON; `debug ir`, `debug schedule`, `debug record` the same; `build --entry nosuch` builds all 4 entries of T1 and
    exits 0 (`build` reads `--entry` only beside a target, `select_entries`, `:934`–`:936`); `render --entry nosuch`
    prints `render: Cannot read properties of undefined (reading 'nodes')` and exits 2 (D8-3); `bundle --entry
    nosuch` and `debug entry --entry nosuch` print `NAM010 noEntry` (exit 1).
  - A target naming nothing: `build nosuch`, `render nosuch`, `bundle nosuch` print `cli: no entry matches nosuch`
    (exit 2).
  - `debug entry` ignores a target that is not a file: `debug entry sashimi` and `debug entry nosuch` on T1 print
    `entry menu buriDinner` (D8-5), while `debug entry sashimi.ozen` reads that file alone and prints `entry recipe
    sashimi`.
  - A FILE target inside a package is read alone by `check` and `debug` (`load_project`, `:478`): `check
    buriDinner.ozen` on T1 gives 3 `NAM007 unknownModule` for its imports; `render FILE` and `build FILE` in a
    package read the package and take the file's module (`:1229`, `:1060`). Outside a package a FILE is the project:
    of the single-file goldens, 1,081 have one entry, 434 more than one, 115 none (the audit's H4). The findings' `NAM009` on curryRice is not reproduced: the sample now has one menu.
  - `check --entry X` and `check` differ for the same project: with one menu `lunch`, `check --options wheatFree
    al.ozen` prints `SAF004` and `infos=0`, `check --entry lunch …` prints `SAF004` and 3 information lines; the
    whole project's check is not the entry's check, which is why `render` (which takes an entry) shows lines `check`
    without `--entry` does not.
  - The text scan (`collect_entries`, `:817`–`:863`): it takes `recipe` or `menu` at the start of a line, in any file
    but `package.ozen`, so a `recipe ghost` inside a `"""` string is built (`status: ok`, no diagnostic) and an
    indented `recipe indented`, whose check has `SAF001 undercooked`, is not built (probe `ce/scan`, the findings'
    `impl/i05`). In the inputs of the comparison (1,903 `.ozen` files), 2 have an indented `recipe` or `menu` and none
    has one at the start of a line inside a string.
  - The core's rule (`ozni_render_entry`, `core/src/resolve.c:2042`–`:2104`): the project's own definitions whose
    name is the spec (or all, without one), menus first; one is the entry, none `NAM010`, several `NAM009` with the
    names sorted. Its arrays hold 64 (`:2045`); with 66 recipes and no menu, `debug entry` lists 64 names in `NAM009`
    (probe `ce/many`). It is called by `check.c:93` (`OZNI_MODE_ENTRY`) and `bundle.c:406`.
  - A run with an entry compares names: `run.c:43` (`is_entry` by `str_is` on the text), `run.c:252`,
    `sema.c:9319` (`ozni_sema_entry_reached`), `bundle.c:465` (`e->name == entry`, by interned name) and `bundle.c:565`
    (sets `set.entry` from a bundle's header, written unqualified at `bundle.c:509`); `render.c:252` prints
    `set.entry` as given. The default rule prefers menus even when a name is given: a menu `x` in one module and a
    recipe `x` in another give the menu, not `NAM009`. The package's `entry:` field sets
    `set.entry` when none is given (`resolve.c:346`–`:358`).
- **`render`'s errors** (probe `ce/render-errors`): on `tests/golden/safety/allergen-angle.ozen` with `--options
  wheatFree`, `render` prints on standard error `info ASM007 provisionalValue`, `info ASM004 unlimitedEquipment`,
  `info ASM007 provisionalValue`, `error SAF004 allergen` and exits 1 (from `renderers/cli.mjs:29`–`:33`), where
  `check` prints `error SAF004 allergen al.ozen:13:16-13:48 args=["wheat", "bowl"]: allergen` and the `result` line;
  a syntax error is printed in `check`'s form on standard output, because the default entry is found by a text run
  (`pick_entry`, `:1129`–`:1137`). The C side pipes the result to node whatever its status (`:1282`–`:1293`).
- **`debug`'s status** (probe `ce/debug-status`): `debug ir`, `schedule`, `steps`, `record`, `requires` and
  `definitions` on the findings' `r01` (`NAM014`), `debug schedule` and `ir` on `r04` (`KIT002`), and `debug ir` on a
  syntax error exit 1; `debug ast` on a syntax error exits 1. `debug std-check --fail-alloc-at N` for N from 3 to 10
  prints `error MAC004` and `result error` and exits 0 (the audit's M9).
- **`out/index.json`'s text** is written by `fprintf` without escaping (`build_one`, `:1045`–`:1050`): a module file
  named `a"b.ozen` makes the index invalid JSON (the audit's L1).
- **`build` with two FILEs** outside a package: `build --entry toast r07-cli.ozen r07-cli-second.ozen` prints `ozen:
  no FILE given and no package.ozen in this folder` and exits 2 (`build`, `:1060`: one FILE is read only when
  `nargs == 1`); `check` with two FILEs prints the usage (exit 2).
- **The usage** (`put_usage`, `:243`–`:281`): `ozen bundle [ENTRY] [-o FILE]` (`:248`), while `cli/README.md:14`
  says `[ENTRY|DIR]` and the command enters a folder (`bundle`, `:1353`–`:1365`); `--fail-alloc-at N` is printed
  (`:235`). `cli/README.md`'s block of commands (`:9`–`:21`) has no `embedded-std` or `embedded-estimates`.
- **`--fail-alloc-at`** is named by `tests/golden/diag/out-of-memory.ozen:1`, `scripts/compare-outputs.py:20`,
  `scripts/check-format-same.py:16`, `:21` and `scripts/test-check-format-same.sh:76`; no document names it.
- **The emit names**: `core/src/emit.def` maps `schedule` to the key `schedules` (`:3`); `schemas/result.schema.json`
  (`:2595`) and `renderers/lib/schedule.mjs:21` read `schedules`. `--emit` is written 96 times in tests and samples,
  `--format` 140 times (the findings' `docs/d16`).
- **`out/index.json`** is written by `build` (`:1084`–`:1097`) with `schemaVersion: 1`; `schemas/` has only
  `result.schema.json` and `vendor/`; `tests/cli/out-layout.sh:25` pins its text; `renderers/test/book-from-index
  .test.mjs:16` reads it.
- **The copies of the flag list**: `scripts/compare-outputs.py:14`–`:21` (`OUTPUT_VALUED`, `OUTPUT_BARE`, `VALUED`),
  `scripts/check-format-same.py:14`–`:21` (`VALUED`, `CHOOSING`, `DROPPED`; `VALUED` lacks `--name`),
  `scripts/check-emit-same.py:16` (`OUTPUT_FLAGS`), `scripts/check-ir-invariant.py:19` (`PASSED_FLAGS`) and
  `scripts/run-golden.sh:90` (a `case` of passed flags). `compare-outputs.py`'s `plan_runs` adds a context's flags to
  every path: 453 runs each of `debug.definitions` and `debug.entry` carry `--kitchen`, `--options` or a condition
  flag, 222 of `debug.definitions` carry `--entry`, and `debug.schedule.json` runs 1,815 times, of 80,582 runs over
  2,561 contexts (the audit's H2, at plan 8's end). `check-format-same.py` keeps a `check` line's own flags, `--fixes`
  among them, and adds `--format json` and `sarif`; `check-emit-same.py` keeps `--fixes` too; so the goldens
  `diag/fix-suggestion` and `stages/make-fix` would fail `G-API-FORMATS` and `G-API-EMIT-SAME` under D9 without D21. The comparison runs `check --emit schedule` and `check --emit steps` in text as the paths
  `check.text.emit-schedule` and `check.text.emit-steps` (`scripts/compare-outputs.py:32`–`:33`), and
  `scripts/check-emit-same.py:93`–`:95` runs every `--emit` with `--format text`, `json` and `sarif`.
- **The inputs' arguments**: of the 1,597 `// args:` and `args` lines of `tests/golden`, `samples` and
  `renderers/test/inputs`, none gives a flag twice but `--allow`, `--warn` and `--deny` with different names (5 lines),
  none gives `--emit` without `--format json`, two give `--fixes` without `--format` (`diag/fix-suggestion`,
  `stages/make-fix`, both text), and none gives `--format`, `--emit` or `--fixes` to `build`, `render` or a `debug`
  command.
- **The CLI cases**: `tests/cli` has 57 cases, run by `G-CLI-TESTS` (gate `linux`, `scripts/run-cli-tests.sh
  build/core-gcc-release/ozen tests/cli`, `cli: 57 cases, 0 failed, 0 skipped` at `7afe2769`). The brief's
  `G-CORE-CLI` is this goal; no goal of that name exists. The cases that pin a message this plan changes:
  `entry-ambiguous.sh` (`cli: several entries; choose one of: brunch, lunch`), `entry-colon.sh` (`cli: use a module
  path, not file:name`, kept), `render-entry.sh` (`NAM009` for an ambiguous default, kept), `out-layout.sh` (the index
  text, kept), `jc-flags.sh` (the render-only refusals, kept), `entry-forms.sh:37` (`side.lunch` read as the module
  `side`, D10), `lr-emits-same.sh:39` (`check --emit ir` in text) and `record-emit.sh:24` (`--format sarif --emit
  record`), both refused by D9, and `jc-help.sh` (`check soup.ozen --help` exits 0, kept). `scripts/run-cli-tests.sh` takes exactly two arguments
  (and `--tools FILE`); `scripts/check-red-first.sh:94` passes `--only NAME`, which makes it print the usage and exit
  2 (probe `ce/only`); plan A's D21 mends it before the range start (D22). `scripts/check-red-first.sh`'s
  `expectation_kind` (`:51`–`:61`) knows `tests/cli/*.sh` and the golden files, not a table a case reads.
- **The documents' examples**: `ci/goals.tsv:16` wants `^readme: (2) examples` of `cli/README.md`
  (`G-DOCS-EXAMPLES`).
- **The layers**: `scripts/layers.txt:71`–`:74` give the files of `cli/src` the layer `entry`; a new file of
  `cli/src` needs its line (`docs/gates.md:93`). `core/ozen.map` exports only `recipe_build`,
  `recipe_default_config` and `recipe_free_string`.
- **Plan B2** changes `core/src/resolve.c:679` (a std ingredient overridden, Q4), 1,300 lines before the entry code
  this plan edits (`:1990`–`:2105`); B1 may change the readers of `core/src/resolve.c` too. Their line numbers are
  taken again at the range start (§3.1).

### 3.1 To confirm at the start of a phase

- P0-1: that plan B2 has ended and `v0.9.0` is published (`gh release view v0.9.0`); the range start is `HEAD~1` of
  the commit that starts this plan; the facts of §3 taken again at the range start (the lines of `cli/src/main.c` and
  of `core/src/resolve.c`'s entry code after B1 and B2, the count of CLI cases, the 31 flags), with §3, §4 and §4.14
  corrected where they moved; that plan A's `run-cli-tests.sh --only` and red-first's run at the commit (its S105,
  S106) are on `main` (D22), the form of `scripts/red-first-exceptions.txt` and the gate of the comparison's `*-TIME`
  successor (Q12), and §5 follows it.
- P1-2: that `put_usage` from the registry prints byte for byte the range start's usage (`<global> | usage` with no
  line in §9 yet).
- P2-1: that the readers of §3 are the only places that compare an entry with a name (`grep -nE
  'set\.entry|->entry\b|entry ==|== entry|su->entry|pu->entry' core/src/*.c`); how a qualified spec reaches the run
  (a resolved definition in the context, D10); that the parser keeps the entries of a file whose recovery continues,
  and which checks stop the listing (D13).
- P2-2: the inputs of the comparison whose `build` changes (the two indented entries, the inputs with a syntax error)
  and the contexts whose `render` changes (those whose result has an error), counted and written as §9's lines.
- P3-2: each cell of §4.6, by reading the code path of the command for the flag and by one case; a cell found wrong
  is corrected in §4.6 and the registry together; the paths of the comparison tools after the drop of unread flags
  (D21), run once on both builds at the range start's inputs.
- P4-1: the entry rules left in documents outside `cli/README.md` and `reference/language.md` after plan G (`grep -n
  'entry' docs/concept.md`), corrected where they say what D10 changed.

---

## 4. Behaviour

### 4.1 The registry (D5, D21, D23)

- **S1** Every flag the command accepts is a row of `cli/src/flags.def`, including `--help`/`-h`, `--no-spans`,
  `--rules` and `--name`; no string `"--word"` or `"-x"` (one dash, one letter) appears in `cli/src/*.c` outside the
  registry's expansion.
- **S2** `ozen --help` prints the usage's command lines and every registry row that is not hidden, in the registry's
  order and line breaks; it is the same text as at the range start but for D17's row and D20's `bundle` line.
- **S3** Every flag named by a role set of `scripts/compare-outputs.py`, `scripts/check-format-same.py`,
  `scripts/check-emit-same.py` or `scripts/check-ir-invariant.py`, or by the `case` of passed flags of
  `scripts/run-golden.sh`, is a registry flag; the Python tools take the valued flags from `scripts/cli_flags.py`, so
  `--name` is among them.
- **S62** Every command row of the registry (`OZEN_COMMAND`) is a line of the usage and a branch of `main`, and every
  line of the usage is a command row; `tests/cli/flag-matrix.sh`'s loop over the commands reads the command rows.
- **S63** Every argument `render` passes to `renderers/cli.mjs` is a row `OZEN_RENDERER_ARG` and a key
  `renderers/cli.mjs` accepts (its `opts` or `dep`).
- **S64** `--help` anywhere among the arguments prints the usage on standard output and exits 0 before any other
  refusal, including a flag given twice, an empty value and an unread flag (`check --format bogus --help`, `check
  --lang en --help` and `--help --help` exit 0, as `tests/cli/jc-help.sh` wants for `check soup.ozen --help`); an
  unknown flag beside `--help` still exits 2 (`cli: unknown option: --bogus`), as today.
- **S65** `ozen --version` prints `ozen VERSION` and exits 0; `--version` with any other argument (`ozen --version
  --strict`, `ozen --version --version`, `ozen check --version`) is refused with `cli: --version takes no other
  argument`, exit 2.
- **S66** The names given to `--allow`, `--warn` and `--deny` have no cap of 64: a 65th different name is read.

### 4.2 The lint and the cases (D6, D22)

- **S4** `scripts/check-cli-flags.py` fails, naming the flag and the aspect, when a registry row has no line of
  `tests/cli/flag-cases.tsv` for one of `twice`, `empty`, `unknown`, `unread`.
- **S5** `tests/cli/flag-matrix.sh` runs every case line and fails naming the line when the exit status or the first
  line of the output does not match.
- **S6** The lint fails on a line that names a flag the registry does not have, or an aspect not among the four.
- **S7** `G-CLI-FLAGS` is a row of `ci/goals.tsv` with the gate `lint` and no tools after P3-3, and passes with
  `cli-flags: N flags, 4N aspects, 0 missing, 0 stale, 0 unregistered`.
- **S8** An `n/a` line has a reason; an `n/a` line without one fails the lint.
- **S61** `scripts/check-red-first.sh` runs a commit's new lines of `tests/cli/flag-cases.tsv` alone through
  `flag-matrix.sh`, at the commit and at the parent, as plan A's form runs a new CLI case (`run-cli-tests.sh --only`,
  plan A's S105 and S106), and reports a line green at the parent as not red.

### 4.3 A flag given twice (D7)

- **S9** A valued flag given twice, in any mix of its long and short forms (`-k a --kitchen b`), is refused with
  `cli: --kitchen given twice` and exit 2; the message names the long form whichever was typed.
- **S10** `--options wheatFree --options plain` (N8-10) is refused; no order of the two can check without the diner's
  allergy.
- **S11** A switch given twice is refused the same way (`cli: --strict given twice`); `--help` is S64's.
- **S12** `--allow`, `--warn` and `--deny` with different diagnostics accumulate as at the range start (the golden
  lines of §3 run unchanged), and a category beside one of its codes (`--allow ASM --deny ASM010`) keeps its meaning.
- **S13** The same diagnostic given twice over `--allow`, `--warn` and `--deny`, by the same text or by its code and
  its name (`--deny SCH009 --allow criticalPath`), is refused: `cli: NAME given to --allow and --deny`, or `cli: NAME
  given twice to --allow` for the same flag, exit 2.
- **S14** `init` refuses `--name` given twice the same way.

### 4.4 A value that names nothing (D8)

- **S15** A valued flag whose value is empty is refused with `cli: --X names nothing` and exit 2; this includes
  `--entry ""` and `--allow ""`.
- **S16** A list value with an empty item (`--emit ,`, `--emit ir,`, `--prefer a,,b`) is refused with `cli: --X names
  nothing`.
- **S17** A list value that names an item twice (`--emit ir,ir`, `--prefer fewerWashes,fewerWashes`) is refused with
  `cli: --X names ITEM twice`.
- **S18** A value that names something unknown keeps its range start's answer (the usage for `--format`,
  `--estimates`, `--emit`; `cli: kitchen not found: X`; a diagnostic of `<options>` for a condition flag's value;
  `NAM017` for a diagnostic name), each pinned by an `unknown` line of the table.
- **S67** A valued flag whose next argument is a registry flag (`check --entry --strict`), or that is the last
  argument (`check --kitchen`), is refused with `cli: --entry needs a value`, exit 2.

### 4.5 Exits and order

- **S19** A refused argument writes nothing: no file under `out/`, no bundle, no `-o` file, no package of `init`.
- **S68** The arguments are read from the left; the first refused one is the one reported, and only one line is
  printed (`check --kitchen a --kitchen b --emit ""` reports `--kitchen` given twice).

### 4.6 The commands a flag applies to (D9)

The registry's `COMMANDS`, as read from the code at `7afe2769` with the audit's probes (§3), confirmed by P3-2 cell by
cell at `cd30483b` (the code path of each command for the flag, and a run of every command with and without each flag
on copies of `samples/T1`, `samples/T2` and a package holding `tests/golden/diag/fix-suggestion.ozen`, then of every
golden and sample for the project's debug); the cells P3-2 corrected are marked "(P3-2)". A flag given to a command
not in its row is refused; a row `OZEN_FORM` of `cli/src/flags.def` names the formats in which a command reads a flag,
and a flag given in another format is refused with the form's message.

| Flags | Read by |
| --- | --- |
| `--kitchen`/`-k` | `check`, `build`, `render`, checking debug, the project's debug (P3-2) |
| `--servings`/`-s`, `--cooks`/`-c`, `--serve-at`/`-t`, `--cleanup`, `--prefer` | `check`, `build`, `render`, checking debug, the project's debug (P3-2), `debug options` |
| `--options` | `check`, `build`, `render`, checking debug, the project's debug (P3-2), `debug options` |
| `--entry` | `check`, `build`, `render`, `bundle`, checking debug, `debug entry` |
| `--strict`, `--allow`, `--warn`, `--deny`, `--estimates` | `check`, `build`, `render`, `bundle`, checking debug, `debug options` |
| `--record` | `check`, `build`, `render`, `bundle`, checking debug, the project's debug (P3-2) |
| `--format` | `check` (`text`, `json`, `sarif`), `build` (`sarif`), `debug schedule` (`text`, `json`) |
| `--emit` | `check --format json` |
| `--fixes` | `check` in text; `build`, `render`, `bundle` and checking debug in any format (P3-2) |
| `--max-input-bytes` | every command that reads a source: `check`, `build`, `render`, `bundle`, `unbundle`, checking debug, the project's debug, `debug ast` |
| `--max-depth`, `--max-nodes`, `--max-steps` | `check`, `build`, `render`, `bundle`, checking debug, the project's debug |
| `--fail-alloc-at` | every command that allocates through the core: all but `init`, `debug options` and `--version` |
| `--kind`, `--lang`, `--dialect`, `--stage` | `render` |
| `--output`/`-o` | `render`, `bundle`, `unbundle` |
| `--no-spans`, `--rules` | `debug ast` |
| `--name` | `init` |
| `--help`/`-h` | every command (S64) |

The forms (rows `OZEN_FORM`, with their messages):

| Flag | Command | Formats | Message |
| --- | --- | --- | --- |
| `--format` | `build` | `sarif` | `cli: build takes --format sarif only` |
| `--format` | `debug schedule` | `text`, `json` | `cli: debug schedule takes --format text and json only` |
| `--emit` | `check` | `json` | `cli: --emit applies to check --format json only` |
| `--fixes` | `check` | `text` | `cli: --fixes applies to text output only` |

The evidence for each cell (P3-2):

- Conditions, `--kitchen`, `--options` and the project's debug (corrected). `check()` in `cli/src/main.c` runs every
  mode through `run_prepare`, which adds a kitchen given as a FILE as the source `<kitchen>` and the condition flags (or
  an options FILE) as the source `<options>`; `debug modules` then lists the module `<kitchen>` or `<options>`, `debug
  definitions` lists their file and definitions, and `debug entry` parses them (probe: `debug modules --kitchen
  kitchen.ozen` and `--servings 3` on `samples/T1`, `T2` and the fix package print a `<kitchen>` or `<options>`
  module; `debug entry --serve-at 18:00` gives `SYN003 unexpectedToken <options>:2:14`, exit 1). By §0's definition
  ("for some input, its output or its status depends on the flag's value") the project's debug reads them. A kitchen
  or options given by NAME changes nothing these commands print, which is the case §0 and D9 cite (`debug modules
  --kitchen K`); a FILE value or a condition flag does.
- `--record` and the project's debug (corrected). `ozni_defcheck` runs in the load (`core/src/resolve.c`) and checks
  annotations under `set.record` (`core/src/defcheck.c`, `record = ... pr->c->set.record`); `debug definitions
  --record` and `debug entry --record` of `tests/golden/defs/annotation-forms.ozen` print `TYP001 dimension` and
  `TYP017 annotationTarget` with exit 1, where without it they print the definitions and the entry (a probe over the
  1,884 goldens and samples: the only input whose project debug output changes with `--record`). §3's "`--record`
  changes no output of `debug definitions`, `modules` or `entry`" holds for every other input.
- `--fixes` (corrected). The text of a diagnostic carries `fixes=[…]` when `set.fixes` is on (`core/src/render.c`,
  `ozni_render_check`), and a fix is made only by the analysis (`core/src/state.c`), so every command whose text
  output holds the analysis's diagnostics reads it: `check` in text; `build`, whose `ir.txt` is the text of `debug ir`
  (`build --fixes` of the fix package writes `fixes=["peel(onion)"]` in `out/onion/onionSalad/ir.txt`); `render` and
  `bundle`, which print `check`'s text for a result with an error (`render --entry onionSalad --fixes` and `bundle
  --entry onionSalad --fixes` print `fixes=["peel(onion)"]`); and the checking debug in either format of `debug
  schedule`, whose JSON is followed by the diagnostics as text lines (`debug schedule --format json --fixes`). `check
  --format json` and `--format sarif` print the same with and without it (the JSON always carries `fixes`,
  `core/src/render.c`). The project's debug prints only the load's diagnostics, which have no fix (no input changes).
  P2-3's note that "P3-2 refuses `render --fixes`" is superseded: `render` reads it, and its error output equals
  `check --entry E --fixes`.
- `--emit` (held). In text, `text_run` sets `set.schedule` for `--emit schedule` or `steps`, but `ozni_run_text`
  discards the buffer in `OZNI_MODE_CHECK`; SARIF drops the sections. A probe over the 1,884 goldens and samples ran
  `check`, `check --format text` and `check --format sarif`, each with every value of `--emit` and all of them, against
  the same run without it: 50,868 runs, no byte differs.
- `--format` (held). `build` reads only `format_is("sarif")` (`build_one`); `build --format json` and `--format text`
  write what `build` writes. `debug ir --format json` and `--format sarif` print what `debug ir` prints; `debug
  schedule --format sarif` and `--format text` print what `debug schedule` prints; `debug schedule --format json`
  prints the JSON schedule (`core/src/run.c`).
- `--strict`, `--allow`, `--warn`, `--deny`, `--estimates` (held). The levels are applied by `ozni_apply_levels` in
  `OZNI_MODE_CHECK` and the checking modes only; `--strict` is read by the analysis; `--estimates` is read at load
  (`c->est.on`) but no input of the 1,884 changes the project's debug with `--estimates on` or `off`, nor with
  `--strict`, `--deny ASM`, `--allow SAF`, `--warn TYP` or `--deny QQQ`.
- The limits (held). `debug ast` passes `&limits` to `ozni_debug_ast_text` (input bytes; the parser's depth, nodes and
  steps change nothing on the probes); `unbundle` reads `--max-input-bytes` only; `debug std-check`, the embedded
  files, `annotations` and `fields` read no limit; `debug options` reads an options FILE with the input-bytes limit
  set to its length and the default depth (`resolve_config`), so `--max-depth 1`, `--max-nodes 1`, `--max-steps 1` and
  `--max-input-bytes 1` print the same.
- `--fail-alloc-at` (held). Every command that allocates through `heap_alloc` reads it; `--fail-alloc-at 1` stops
  `debug embedded-std`, `embedded-estimates`, `annotations`, `fields` and `std-check` (`ozen: out of memory`, exit 2);
  `debug options` and `init` allocate with `malloc` only.
- `--entry` (held). `debug definitions` clears `set.entry` (`core/src/check.c`); `debug modules` does not resolve it.
- The render-only flags, `--output`, `--no-spans`, `--rules`, `--name` (held).

- **S20** A flag given to a command outside its row is refused: `cli: --X applies to A, B and C only`, exit 2.
- **S21** `--emit` with `check --format text` or `--format sarif`, or with no `--format`, is refused: `cli: --emit
  applies to check --format json only`.
- **S22** `--fixes` with `--format json` or `--format sarif` is refused: `cli: --fixes applies to text output only`.
- **S23** `build --format json` and `build --format text` are refused: `cli: build takes --format sarif only`;
  `build --format sarif` writes `diagnostics.sarif` as at the range start.
- **S24** The render-only refusals keep their messages (`cli: --lang applies to render only`, `cli: --output applies
  to render, bundle and unbundle only`; `tests/cli/jc-flags.sh` unchanged).
- **S25** `bundle` refuses `--kitchen`, `--options` and the condition flags, which it does not read (§3).
- **S26** `init` refuses every flag but `--name` and `--help` with S20's message (today the usage).
- **S27** No run of the comparison tools is refused: no `as-written:` line of the inputs, and no path, after D21's
  drop of the flags the path's command does not read (`G-CE-SAME` has no `differ:` whose new output is a `cli:`
  refusal; `G-API-FORMATS` and `G-API-EMIT-SAME` pass, `diag/fix-suggestion` and `stages/make-fix` among their
  inputs).
- **S69** `debug schedule --format json` prints the same JSON as at the range start (`G-SCHED-CHECK` and the
  comparison's path `debug.schedule.json`), and `debug schedule --format sarif` is refused.
- Corrections of these items found by P3-2:
  - S20: the message lists the commands in the order of the registry's command rows (`--kitchen`: `cli: --kitchen
    applies to check, build, render, debug modules, debug definitions, debug steps, debug requires, debug ir, debug
    schedule, debug record and debug entry only`).
  - S21: holds; `build --emit record` and `render --emit ir` are S20's refusal (`cli: --emit applies to check only`).
  - S22: `--fixes` with `check --format json` or `--format sarif` is refused; `build`, `render`, `bundle` and the
    checking debug read it in any format (above).
  - S23: holds (`build --format json`, `build --format text`).
  - S25: holds for `--kitchen`, `--options` and the condition flags.
  - S26: holds: `init a --kitchen home`, `--cleanup` and `--fail-alloc-at` are S20's refusal; `--name` outside `init`
    is S20's refusal too (`cli: --name applies to init only`), where it was `cli: unknown option`.
  - S27: holds: no `as-written:` line of the 2,003 argument lines of the inputs gives a flag its command does not read,
    and no path of the tools gives one after the drop (`G-CE-SAME` has no `differ:` that is a refusal).
  - S69: holds (`cli: debug schedule takes --format text and json only`).
  - New, for D9's order: a flag-level refusal (given twice, an empty or missing value, an empty or repeated list item,
    unread) comes before the meaning of its value, so `check --emit bogus` (no `--format json`) is `cli: --emit applies
    to check --format json only`, where the range start printed the usage; `check --format json --emit bogus` still
    prints the usage (S18). With no command found (`ozen --strict`, `ozen bogus --kind x`), no flag is judged and the
    usage is printed, where the range start refused a render-only flag.

### 4.7 Entries (D10, D11, D12, D24)

- **S28** A run whose entry spec names no entry gives `NAM010 noEntry` with the spec as its argument, an error, at the
  position the code gives today (the first file's `1:1`), in `check` (text, JSON, SARIF), `build`, `render`, `bundle`
  and every checking or project's `debug` command, with exit 1; through the bindings, `recipe_build` with
  `recipe_config.entry` naming no entry returns a result whose status is `error` with `NAM010` (a case of
  `core/tests/unit/test_api.c`).
- **S29** `--entry NAME` naming entries of two modules gives `NAM009 ambiguousEntry` with the qualified names
  `MODULE.NAME`, sorted; through the bindings too (`test_api.c`).
- **S30** `--entry MODULE.NAME` checks that entry only, through the CLI and the bindings; the result's `entry` is the
  resolved entry's `NAME`.
- **S31** A target `MODULE` with one entry or `MODULE.NAME` names the same entry for `check`, `render`, `bundle`,
  `debug entry` and every checking debug command; `check TARGET` prints the same as `check --entry RESOLVED` for that
  entry.
- **S32** A target that names no entry gives `NAM010` with the target (D8-1: `check nosuch` no longer checks the whole
  project with exit 0).
- **S33** A target naming a module with several entries gives `NAM009` listing them, in every command but `build`'s
  folder targets (`tests/cli/entry-ambiguous.sh`'s message becomes the diagnostic).
- **S34** `build` with no target builds every entry of the project's parsed modules: an indented `recipe` is built, a
  `recipe` inside a string is not.
- **S35** `build --entry NAME` with no target builds that entry only (D8-2).
- **S36** A project that cannot be listed (a syntax error) makes `build` print `check`'s diagnostics and exit 1, with
  `out/` as it was.
- **S37** The number of entries has no cap: with 66 recipes and no menu, `NAM009` lists 66 names, and `build` builds 66
  entries.
- **S38** `debug entry [TARGET]` prints `entry KIND NAME` of the entry the core resolves for the same arguments, and
  the same diagnostic when there is none or several.
- **S39** `check` with no target, no `--entry` and no package `entry:` checks the whole project as at the range start.
- **S40** `render` and `bundle` with no target and no `--entry` take the only menu, else the only recipe, as at the
  range start; `debug entry` prints it.
- **S41** `cli/src/main.c` has no scan of a source's text for `recipe` or `menu` (`collect_entries` and its helpers
  are gone).
- **S70** With a spec, a menu and a recipe of the same name in two modules give `NAM009`, not the menu.
- **S71** A dotted target that reads as a module and as a module with a name, each naming an entry, gives `NAM009`
  with both (`tests/cli/entry-forms.sh`'s `side.lunch` line becomes the diagnostic).
- **S72** The package's `entry:` field is used when no target and no `--entry` is given; a target or `--entry`
  overrides it; one that names no entry gives `NAM010` for `check`, `render`, `bundle` and `debug entry`; `build`
  builds every entry whatever it says.
- **S73** A bundle made with `--entry MODULE.NAME` from a package where two modules have `NAME` checks that entry
  when the bundle is checked, and its header names it so (`bundle.c`'s `entry:`).
- **S74** A target or `--entry` of `build` that gives `NAM010` or `NAM009` prints the diagnostic in text whatever
  `--format`, exits 1, and leaves `out/` as it was.
- **S75** Outside a package, a FILE target is the project: `check FILE` checks every entry of the file as at the
  range start, whatever their number (the single-file goldens unchanged in `G-CE-SAME`).
- **S76** Inside a package, a FILE target reads the package and names the file's module for `check`, `render`,
  `bundle` and `debug` alike: `check buriDinner.ozen` on a copy of `samples/T1` gives no `NAM007` and checks
  `buriDinner`.

### 4.8 `build` with several FILEs (D14)

- **S42** Outside a package, `build A.ozen B.ozen` reads both files as one project and builds the entries of both;
  `out/index.json` lists them.
- **S43** Outside a package, a FILE that does not exist among several is `ozen: cannot read X`, exit 2, nothing built.

### 4.9 `render`'s errors (D15)

- **S44** When the result of the entry `render` took has an error, `render` prints exactly what `check --entry E`
  prints with the same flags (E the resolved entry), on standard output, exits 1, and does not start the renderer.
- **S45** `render --entry nosuch` prints `NAM010` as `check --entry nosuch` does and exits 1 (D8-3).
- **S46** `renderers/cli.mjs`, given a result with no error whose entry has no steps, prints `render: the result has
  no entry` and exits 2.
- **S47** A result without an error renders as at the range start (`renderers/test/expected` unchanged).

### 4.10 `debug`'s status (D16)

- **S48** Each `debug` command that prints a result (checking debug, the project's debug, `std-check`) exits 1 when
  the result has an error and 0 when it has none; `debug ir --entry nosuch` exits 1 with `NAM010`; `debug std-check
  --fail-alloc-at 5` exits 1.

### 4.11 `--fail-alloc-at` (D17)

- **S49** `ozen --help` and `cli/README.md` do not print `--fail-alloc-at`; the flag works as at the range start
  (`tests/golden/diag/out-of-memory` unchanged).

### 4.12 Outputs and documents (D18, D19, D20)

- **S50** `out/index.json` of each sample's build validates against `schemas/index.schema.json`.
- **S51** The schema refuses an index without `entries`, with an entry lacking `status`, or with a key it does not
  name.
- **S77** `out/index.json` is valid JSON whatever the module's file name: a module file named `a"b.ozen` gives an
  index that `json.load` reads and the schema accepts.
- **S52** `cli/README.md` has a table of the `--emit` values with the key each adds, one row per line of
  `core/src/emit.def` (`schedule` adds `schedules`).
- **S53** The command lines of `ozen --help` are the lines of `cli/README.md`'s block of commands without their
  comments, in the same order.
- **S54** `--help` prints `ozen bundle [ENTRY|DIR] [-o FILE]`; the README's block names `debug embedded-std` and
  `debug embedded-estimates`.
- **S55** `cli/README.md` has a run example of `ozen check nosuch` whose output is `NAM010` (`G-DOCS-EXAMPLES`, its
  count of `cli/README.md`'s examples raised from 2 to 3 in `ci/goals.tsv`), and `reference/language.md`'s row of
  `debug entry` says it prints the entry `render` and `bundle` take, or the one a target or `--entry` names.

### 4.13 Boundaries

- **S56** Every output of the goldens, the samples and the renderer inputs that differs between the range start and
  `HEAD` is accepted by a `- Changed output:` line of §9, every such line is the line that at least one output that
  differs counts for, and nothing else differs (`G-CE-SAME`).
- **S57** No file of `stdlib/`, `estimates/`, `phrases/`, `spec/`, `bindings/`, `tools/`, `schemas/` but
  `schemas/index.schema.json`, or `renderers/` but `renderers/cli.mjs` and `renderers/test/cli-guard.test.mjs`
  changes, and no file of `core/` outside §4.15's list (`G-CE-SURFACE`).
- **S58** No commit message of the range, and no line it adds outside `plans/`, names a path under a home folder or
  the review's folder (`G-CE-PUBLIC`).
- **S59** `build` of `samples/T1` and `check` of `tests/golden/menus/output-contains.ozen` take at most 1.5 times as
  long at `HEAD` as at the range start (`G-CE-TIME`).
- **S60** `VERSION`, `stdlib/package.ozen`, `estimates/package.ozen` and `renderers/test/expected/` are the range
  start's (D2).

### 4.14 The changed outputs (predicted; §9 holds the lines)

- Phase 1: none (the registry prints the same usage, S2).
- Phase 2 (P2-1, P2-2, P2-3): `* | build`, `* | build.sarif` and `* | build.estimates-off` for the inputs whose
  entries the text scan and the parsed modules disagree on (2 with an indented entry, §3) and for those that cannot
  be listed (the goldens with a syntax error, 59 at writing: `build` prints the diagnostics and writes no `out/`);
  `* | render` for every context whose result has an error (`check`'s lines on standard output instead of short lines
  on standard error); the new goldens of P2-1 by context; for a directory golden of a package whose `// args:` or
  `args` line names a FILE, its `as-written:` path (D24). No line for the single-file inputs' `check`, `debug` or JSON
  paths: a FILE outside a package is the project as before (S75), and no input's context names a missing or shared
  entry (P2-2 confirms by the comparison).
- Phase 3 (P3-1 to P3-3): `<global> | usage` (the hidden `--fail-alloc-at`, the `bundle` line), `<global> | version`
  unchanged; the comparison's paths `check.text.emit-schedule` and `check.text.emit-steps` leave the tool and the
  other paths lose the flags their command does not read, on both builds alike (D21), so they give no line; no run
  is refused (S27).
- Phase 4: none (a schema file, the index's escaping, which changes no input's index, and documents).

### 4.15 Where the code goes

| Part | Files |
| --- | --- |
| D5, D23 | `cli/src/flags.def` (new: flags, commands, renderer arguments), `cli/src/main.c` (`put_usage`, `take_options`, `unread_flag`, `main`'s dispatch from the table), `scripts/layers.txt` |
| D6, D21 | `scripts/cli_flags.py` (new), `scripts/check-cli-flags.py` (new), `scripts/test-check-cli-flags.sh` (new), `scripts/selftests.txt`, `ci/goals.tsv` (`G-CLI-FLAGS`), `tests/cli/flag-cases.tsv` (new), `tests/cli/flag-matrix.sh` (new), `docs/gates.md` (the lint's paragraph) |
| D22 | `scripts/check-red-first.sh`, `scripts/test-check-red-first.sh` (and `scripts/run-cli-tests.sh`, `scripts/test-run-cli-tests.sh` only if plan A's `--only` is missing, §3.1) |
| D10 to D13, D16, D24 | `core/src/resolve.c` (the resolution and the list, replacing `ozni_render_entry`), `core/src/resolve.h`, `core/src/ozni.h`, `core/src/check.c` (the run's resolution, `OZNI_MODE_ENTRY`, `std-check`'s status), `core/src/run.c` (`is_entry` by definition), `core/src/sema.c` (`ozni_sema_entry_reached`), `core/src/bundle.c` (`:406`, `:465`, `:509`, `:565`), `core/tests/unit/test_api.c`, `cli/src/main.c` (`check`, `build`, `render`, `bundle`, `debug` through the core; the scan removed; `load_project`'s FILE in a package), `tests/golden/modules/entry-*` (new), `tests/cli/entry-*.sh` |
| D14 | `cli/src/main.c` (`build`'s FILEs), `tests/cli/build-files.sh` (new) |
| D15 | `cli/src/main.c` (`render`), `renderers/cli.mjs` (the guard), `renderers/test/cli-guard.test.mjs` (new), `scripts/check-format-same.py` (a lane comparing `render`'s error output with `check`'s), `scripts/test-check-format-same.sh` |
| D7, D8, D9 | `cli/src/flags.def`, `cli/src/main.c` (`level_names` without a cap), `tests/cli/flag-cases.tsv`, `scripts/compare-outputs.py` and `scripts/test-compare-outputs.sh`, `scripts/check-format-same.py` and `scripts/test-check-format-same.sh`, `scripts/check-emit-same.py` and `scripts/test-check-emit-same.sh`, `scripts/check-ir-invariant.py` (D21's drop of unread flags), `tests/cli/lr-emits-same.sh`, `tests/cli/record-emit.sh`, `ci/goals.tsv` (`G-API-EMIT-SAME`'s pattern if its count of runs is in it) |
| D17 | `cli/src/flags.def` (the hidden row) |
| D18, D20 | `cli/README.md`, `reference/language.md` (the row of `debug entry`), `cli/src/main.c` (`put_usage`'s `bundle` line), `ci/goals.tsv` (`G-DOCS-EXAMPLES`'s count), `tests/cli/readme-usage.sh` (new), `tests/cli/readme-emit.sh` (new), `docs/concept.md` (only if §3.1's P4-1 finds an entry rule left) |
| D19 | `schemas/index.schema.json` (new), `cli/src/main.c` (`build_one`'s JSON escaping), `scripts/rules_build.py` (`api_schema`), `scripts/test-rules-build.sh` |


---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-CE-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-CE-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those §9 records at P0-1 |
| `G-CE-CI` | the third block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-CE-SAME` | the first block below | one line `compare: N contexts, M runs, 0 differ, K allowed, 0 stale`, with no `removed:` or `stale:` line (S56), each output that differs counted for its one most specific line; `K` is 0 before Phase 2 |
| `G-CE-TIME` | `scripts/goals.sh --local G-CORE-SPEED` (plan A's standing goal, D3) | `goal G-CORE-SPEED: pass` (S59) |
| `G-CE-SURFACE` | the second block below | `surface: 0 0 0` (S57, S60) |
| `G-CE-PUBLIC` | `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh G-REPO-PUBLIC` (plan A's standing goal, D3) | `goal G-REPO-PUBLIC: pass` (S58) |
| `G-CE-CLI` | `scripts/run-cli-tests.sh build/core-gcc-release/ozen tests/cli` | `cli: N cases, 0 failed, 0 skipped`, N at least the range start's count plus the cases §5.2 adds |
| `G-CE-FLAGS` | `python3 -B scripts/check-cli-flags.py` | `cli-flags: 31 flags, 124 aspects, 0 missing, 0 stale, 0 unregistered` (S3, S4, S6, S7, S62, S63; 31 is §3's count, corrected by P0-1) |

```bash
CE=plans/ozen-cli-entries.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$CE")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-CE-SAME (S56): the range start's build on its own inputs, HEAD's build on HEAD's inputs; the lines of §9 allowed
sed -n 's/^- Changed output: //p' "$CE" > "$w/changed.txt"
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" --changed "$w/changed.txt" \
  "$w/base/ozen" "$w/new/ozen" tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|compare): '

# G-CE-TIME is plan A's G-CORE-SPEED (the table above, D3)
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
# G-CE-SURFACE (S57, S60): the folders the plan does not touch, core/ outside §4.15's files, and the versions
CE=plans/ozen-cli-entries.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$CE")
a=$(git diff --name-only "$START" HEAD -- stdlib estimates phrases spec bindings tools schemas renderers \
  ':!schemas/index.schema.json' ':!renderers/cli.mjs' ':!renderers/test/cli-guard.test.mjs' | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/README.md' ':!core/src/resolve.c' ':!core/src/resolve.h' \
  ':!core/src/ozni.h' ':!core/src/check.c' ':!core/src/run.c' ':!core/src/sema.c' ':!core/src/bundle.c' \
  ':!core/tests/unit/test_api.c' ':!core/tests/unit/tests.def' | wc -l)
c=$(git diff --name-only "$START" HEAD -- VERSION stdlib/package.ozen estimates/package.ozen renderers/test/expected | wc -l)
echo "surface: $a $b $c"
```

```bash
# G-CE-CI, G-CE-PUBLIC
CE=plans/ozen-cli-entries.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$CE")
# G-CE-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-CE-PUBLIC is plan A's G-REPO-PUBLIC over the range (the table above, D3)
```

`G-CE-SAME` runs the range start's comparison tool's paths as `HEAD`'s tool lists them: the two text emit paths that
D9 removes are not run on either build, so they give no line. If plan A has made the comparison or the time
standing goals by the range start (Q10, Q12), P0-1 replaces `G-CE-SAME`'s or `G-CE-TIME`'s block with the standing
goal's command and records it in §9.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CLI-FLAGS` (new) | `lint` | S1, S3, S4, S6–S8, S62, S63: the registry, the case table, the tools' role sets, the commands and the renderer's arguments |
| `G-CLI-TESTS` | `linux` | S5, S9–S26, S28–S49, S53, S54, S64–S68, S70–S76: `flag-matrix.sh` and the cases of §5.2 |
| `G-CORE-GOLDEN` | `linux` | S28–S33, S37, S38: the goldens `modules/entry-*` |
| `G-CORE-UNIT` | `linux` | S28: `test_api.c`'s entry that names nothing |
| `G-API-FORMATS` | `checks` | S27, S44: `render`'s error output equals `check`'s over the goldens and samples; the unread flags dropped from each lane |
| `G-API-EMIT-SAME` | `checks` | S21, S27: `--emit` compared in JSON only; text and SARIF still compared without `--emit` |
| `G-API-SCHEMA` | `checks` | S50, S51, S77: `out/index.json` against `schemas/index.schema.json` |
| `G-SCHED-CHECK` | `checks` | S69: `debug schedule --format json` read by `scripts/collect-schedules.sh` |
| `G-DOCS-EXAMPLES` | `checks` | S55: `cli/README.md`'s example of a target naming no entry (its count 3) |
| `G-REND-TESTS`, `G-REND-OUTPUTS` | `checks` | S46, S47: `cli-guard.test.mjs`; the rendered outputs unchanged |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `test-check-cli-flags.sh`, `test-check-red-first.sh`, `test-compare-outputs.sh`, `test-check-format-same.sh`, `test-check-emit-same.sh`, `test-rules-build.sh` |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` | `checks`, `lint` | the cases, the table's lines and the goldens red at their parent (with plan A's `--only` and D22's table kind); the green ones in `scripts/red-first-exceptions.txt` |
| `G-CORE-LAYERS` | `lint` | `cli/src/flags.def`'s line in `scripts/layers.txt` |
| `G-API-HEADER`, `G-API-EXPORTS` | `lint2`, `linux` | `core/include/ozen.h` and the exports unchanged (D12) |

A failing test is not weakened; its cause is found, and a disagreement with §4 is fixed in §4 with its reason.

### 5.2 Self-tests, cases and goldens

The cases are written first, at the parent of the change they pin, and fail there (`G-REPO-RED-FIRST`); a case
green when added is a commit of its own (D1). Each case's expected status and message are written by hand from §4,
not copied from the build that passes.

| Test | What it decides | Task |
| --- | --- | --- |
| `scripts/test-check-red-first.sh` `table-line-green` (a commit adding a line of `flag-cases.tsv` that passes at its parent is reported not red); the cases of `--only` are plan A's (`test-run-cli-tests.sh`, its S105) | S61 | P1-1 |
| `scripts/test-check-cli-flags.sh`: `ok` (a registry of 2 flags and a complete table: passes), `missing-aspect` (a flag without `empty`: fails naming it), `stale-line` (a line of a flag not in the registry), `bad-aspect` (`twize`), `na-without-reason`, `literal-in-c` (a `"--kitchen"` in a `.c` file beside the registry), `tool-unregistered` (a tool's role set naming `--bogus`), `golden-runner-unregistered` (`run-golden.sh`'s `case` naming `--bogus`), `command-not-in-usage` (a command row the usage lacks), `renderer-arg-unknown` (a renderer argument `renderers/cli.mjs` does not accept) | S1, S3, S4, S6, S8, S62, S63 | P1-3 |
| CLI case `tests/cli/help-registry.sh`: every non-hidden registry flag is in `--help`, in order; `--fail-alloc-at` is not (from P3-3); CLI case `help-first.sh` (S64: `check --format bogus --help`, `check --lang en --help`, `--help --help`, `check --kitchen a --kitchen b --help` exit 0 with the usage; `check --bogus --help` exits 2); CLI case `version.sh` (S65) | S2, S49, S64, S65 | P1-2, P3-1, P3-3 |
| `tests/cli/flag-cases.tsv` and `tests/cli/flag-matrix.sh`: the lines of Phase 1 pin the range start's behaviour of the `unknown` aspect and the render-only `unread` lines; Phase 2 adds `--entry`'s lines, Phase 3 every `twice`, `empty` (with the missing and swallowed value, S67) and `unread` line (S9–S26, S69), lines for the code-and-name alias (S13), for 65 different `--deny` names (S66) and for the order of two refusals (S68); the driver's loop over the commands outside each row (S20) | S5, S9–S26, S66–S69 | P1-3, P2-2, P3-1, P3-2 |
| red goldens `modules/entry-unknown` (`check --entry nosuch`, text, and `--format json`: `NAM010`), `modules/entry-two-modules` (a package of two modules each with `lunch`: `check --entry lunch` gives `NAM009 ["a.lunch", "b.lunch"]`, `check --entry a.lunch` checks one and its JSON `entry` is `lunch`), `modules/entry-menu-recipe` (a menu `x` and a recipe `x` in two modules: `--entry x` gives `NAM009`, S70), `modules/entry-package-field` (a package whose `entry:` names nothing: `NAM010`; a `--entry` overrides it, S72), `modules/entry-many` (66 recipes: `debug entry` lists 66), `modules/entry-debug-unknown` (`debug ir --entry nosuch`: `NAM010`, exit 1); green golden `modules/entry-whole-project` (`check` with no spec, unchanged: S39); `core/tests/unit/test_api.c` `entry_unknown`, `entry_ambiguous`, `entry_qualified` (S28–S30) | S28–S30, S37–S39, S48, S70, S72 | P2-1 |
| CLI cases `entry-target-forms.sh` (S31: `MODULE`, `MODULE.NAME` give the same entry for `check`, `render` with a node stand-in, `bundle`, `debug entry`, `debug ir`; `check TARGET` equals `check --entry RESOLVED`; S71: `side.lunch` both ways gives `NAM009`, with `entry-forms.sh`'s line changed), `entry-file-target.sh` (S75: a file outside a package with two entries is checked whole; S76: `check FILE` in a package reads the package and gives no `NAM007`, and `check`, `render`, `bundle`, `debug entry` take the same entry), `entry-target-unknown.sh` (S32: `check nosuch`, `build nosuch`, `render nosuch`, `bundle nosuch`, `debug entry nosuch`: `NAM010`, exit 1, and `check nosuch --format json` prints a JSON result), `entry-ambiguous.sh` changed to `NAM009` (S33), `build-entries.sh` (S34: an indented entry built, one in a string not; S35: `build --entry X`; S36: a syntax error: diagnostics, exit 1, `out/` kept; S37: 66 entries built; S74: `build nosuch --format sarif` prints `NAM010` in text, exit 1, `out/` kept), `bundle-qualified.sh` (S73), `entry-default.sh` (S40: `render`, `bundle` and `debug entry` agree), `debug-status.sh` (S48, `std-check` among them) | S31–S38, S40, S41, S48, S71, S73–S76 | P2-2 |
| CLI case `build-files.sh` (S42, S43) | S42, S43 | P2-2 |
| CLI case `render-errors.sh` (S44: an input with a type error and one with a safety error, `render` and `check --entry E` give the same stdout and exit 1; a node stand-in that writes a file is never run; S45: `render --entry nosuch`); `scripts/check-format-same.py`'s render lane and `scripts/test-check-format-same.sh` `render-differs` (a stand-in `ozen` whose render prints another line fails); `renderers/test/cli-guard.test.mjs` (S46); `G-REND-OUTPUTS` (S47) | S44–S47 | P2-3 |
| `scripts/test-compare-outputs.sh`, `scripts/test-check-format-same.sh` and `scripts/test-check-emit-same.sh` after D21's drop: `unread-dropped` (a context's `--kitchen` is not passed to `debug definitions`; a stand-in `ozen` that refuses it as D9 does passes), and the cases that named the text emit paths rewritten to JSON; `tests/cli/lr-emits-same.sh` and `tests/cli/record-emit.sh` rewritten to `--format json` | S21, S27 | P3-2 |
| `scripts/test-rules-build.sh` `index-schema-broken` (an index without `entries` fails `api_schema`); `G-API-SCHEMA`; CLI case `out-index-escape.sh` (a module file `a"b.ozen`: the index loads as JSON) | S50, S51, S77 | P4-1 |
| CLI cases `readme-usage.sh` (S53, S54) and `readme-emit.sh` (S52); `G-DOCS-EXAMPLES` with the new example and its count 3 (S55); the row of `debug entry` by `grep -c 'render and bundle take' reference/language.md` = 1 | S52–S55 | P4-1 |
| `G-CE-SAME`, `G-CE-SURFACE`, `G-CE-PUBLIC`, `G-CE-TIME` at each gate | S27, S56–S60 | every gate |

The machine checks cover the registry, the four aspects of every flag, the resolution of every form of entry spec in
every command, `render`'s errors, the debug status, the schema and the documents' tables; §8 holds what a person
reads: the wording of the messages and the paragraph of `cli/README.md` on the rules.

### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `G-CLI-FLAGS`; self-test `literal-in-c` | add `strcmp(a, "--bogus")` to `main.c` | P1-2, P1-3 |
| S1 | data | `G-CE-FLAGS` counts 31 flags | drop `--rules` from the registry and keep its `strcmp` | P1-2 |
| S2 | normal | `G-CE-SAME` `<global> \| usage` with no line at P1-4 | print the rows in another order | P1-2 |
| S2 | path | `help-registry.sh` | skip a row in `put_usage` | P1-2 |
| S3 | data | self-tests `tool-unregistered`, `golden-runner-unregistered`; `G-CE-FLAGS` | add `--bogus` to `check-ir-invariant.py`'s `PASSED_FLAGS` | P1-3 |
| S3 | data | `check-format-same.py` takes `--name` as valued from `cli_flags.py` (a `test-check-format-same.sh` case with `init --name x`) | keep the hand-written `VALUED` | P1-3 |
| S4 | normal | self-test `missing-aspect`; `G-CE-FLAGS` | delete one `empty` line of the table | P1-3 |
| S5 | normal | `flag-matrix.sh` | change one line's wanted status | P1-3 |
| S5 | boundary | `flag-matrix.sh` reports the line number of a failing line | make the driver stop at the first line without naming it | P1-3 |
| S6 | normal | self-tests `stale-line`, `bad-aspect` | a line for `--bogus` | P1-3 |
| S7 | data | `awk -F'\t' '$1=="G-CLI-FLAGS"{print $2,$4}' ci/goals.tsv` prints `lint -` after P3-3 | leave the gate `plan:` | P3-3 |
| S8 | boundary | self-test `na-without-reason` | accept a bare `n/a` | P1-3 |
| S9 | normal | table lines `twice` of every valued flag | store the second value as today | P3-1 |
| S9 | path | `-k a --kitchen b`, `-s 2 --servings 3`, `-o a -o b` | compare the long form only | P3-1 |
| S9 | side effect | `flag-matrix.sh` checks no file was written (S19) | refuse after `build` cleared `out/` | P3-1 |
| S10 | normal | table line `--options twice` with the p36 input, both orders | let the last win | P3-1 |
| S11 | normal | table lines `twice` of every switch | ignore a repeated switch | P3-1 |
| S12 | normal | `G-CE-SAME` on the 5 golden lines with `--deny a --deny b` | refuse any repeated `--deny` | P3-1 |
| S13 | normal | table lines `--allow X --deny X`, `--deny X --allow X`, `--allow X --allow X` | keep the last level | P3-1 |
| S13 | path | table lines `--deny SCH009 --allow criticalPath` and the reverse | compare the texts only | P3-1 |
| S13 | not applicable | `--allow ASM --deny ASM010` still runs (`flag-matrix.sh` line with status 0) | compare by category | P3-1 |
| S14 | path | table line `init a --name x --name y` | parse `init`'s flags apart from the registry | P3-1 |
| S15 | normal | table lines `empty` of every valued flag | accept `""` as today | P3-1 |
| S15 | path | `--entry ""` and `--allow ""` lines | let `""` reach the core | P3-1 |
| S16 | boundary | `--emit ,`, `--emit ir,`, `--prefer a,,b` | skip empty tokens as `strtok_r` does | P3-1 |
| S17 | boundary | `--emit ir,ir`, `--prefer fewerWashes,fewerWashes` | OR the bits as today | P3-1 |
| S18 | normal | table lines `unknown` (Phase 1, at the range start's behaviour) | change the usage's refusal of `--format bogus` to a run | P1-3 |
| S19 | side effect | `flag-matrix.sh` after each refused line: no `out/`, no `-o` file, no `package.ozen` written | refuse after writing | P3-1 |
| S20 | normal | the driver's loop over every command outside each row | drop one command from a row's refusal | P3-2 |
| S20 | data | P3-2's reading of each cell (§3.1), corrected in §4.6 | list `bundle` for `--kitchen` | P3-2 |
| S21 | normal | table lines `--emit` with text, SARIF and no `--format` | accept `--emit` with SARIF | P3-2 |
| S21 | path | `G-API-EMIT-SAME` with `--emit` in JSON only and its text and SARIF runs without `--emit` kept; `lr-emits-same.sh`, `record-emit.sh` rewritten | drop the text and SARIF runs entirely (the formats' comparison is lost) | P3-2 |
| S22 | normal | table lines `--fixes --format json`, `--fixes --format sarif` | accept them | P3-2 |
| S22 | not applicable | `check --fixes` text still prints `fixes=[…]` (golden `diag/fix-suggestion` unchanged in `G-CE-SAME`) | refuse `--fixes` in text | P3-2 |
| S23 | normal | table lines `build --format json`, `build --format text`; `out-layout.sh` with `--format sarif` | accept `--format json` on build | P3-2 |
| S24 | normal | `jc-flags.sh` unchanged | reword the render-only message | P3-2 |
| S25 | normal | table lines `bundle --kitchen`, `bundle --options`, `bundle --servings` | list `bundle` in the row | P3-2 |
| S26 | normal | table line `init --kitchen x` | let `init` print the usage | P3-2 |
| S27 | path | `G-CE-SAME` (no `differ:` whose new output is a `cli:` refusal), `G-API-FORMATS` and `G-API-EMIT-SAME` on `diag/fix-suggestion`, `stages/make-fix`; `test-compare-outputs.sh` `unread-dropped` | pass a context's `--kitchen` to `debug definitions` | P3-2 |
| S28 | normal | golden `modules/entry-unknown` (text and JSON) | keep the run's name filter that matches nothing | P2-1 |
| S28 | path | `entry-target-unknown.sh` over `check`, `build`, `render`, `bundle`, `debug *`; `test_api.c` `entry_unknown` through `recipe_build` | resolve only in the CLI | P2-1, P2-2 |
| S28 | path | `check --entry nosuch --format sarif` in `entry-target-unknown.sh` | print SARIF without the diagnostic | P2-2 |
| S29 | normal | golden `modules/entry-two-modules`; `test_api.c` `entry_ambiguous` | match by name and take the first | P2-1 |
| S30 | normal | golden `modules/entry-two-modules` (`--entry a.lunch` checks one; JSON `entry` is `lunch`); `test_api.c` `entry_qualified` | split at the last dot only; print the spec as given | P2-1 |
| S31 | path | `entry-target-forms.sh` | resolve a module target in the CLI as today | P2-2 |
| S31 | normal | `check TARGET` equals `check --entry RESOLVED` | drop the target in `check` as today | P2-2 |
| S32 | normal | `entry-target-unknown.sh` | check the whole project for an unknown target | P2-2 |
| S33 | normal | `entry-ambiguous.sh` (now `NAM009`) | take the first entry of the module | P2-2 |
| S34 | normal | `build-entries.sh` (indented built, in-string not) | scan the text as today | P2-2 |
| S35 | normal | `build-entries.sh` `--entry X` | ignore `--entry` without a target | P2-2 |
| S36 | boundary | `build-entries.sh` with a syntax error | build zero entries with exit 0 | P2-2 |
| S36 | side effect | `out/` of a previous build kept | clear `out/` before listing | P2-2 |
| S37 | boundary | golden `modules/entry-many` (66); `build-entries.sh` builds 66 | keep the arrays of 64 | P2-1, P2-2 |
| S38 | normal | `entry-target-forms.sh` (`debug entry TARGET`), golden `modules/entry-two-modules` with `debug entry` | ignore the target as today | P2-2 |
| S39 | not applicable | green golden `modules/entry-whole-project`; `G-CE-SAME` on `check` paths | resolve the default for `check` too | P2-1 |
| S40 | normal | `entry-default.sh` | let `bundle` take the first menu | P2-2 |
| S41 | data | `grep -c 'collect_entries\|word_at(t, len, i, "recipe")' cli/src/main.c` is 0 (P2-2's done condition) | keep the scan for `build` | P2-2 |
| S42 | normal | `build-files.sh` | read the first FILE only | P2-2 |
| S43 | boundary | `build-files.sh` with a missing FILE | build the others | P2-2 |
| S44 | normal | `render-errors.sh` (type and safety errors) | pipe the error result to node | P2-3 |
| S44 | path | `G-API-FORMATS`' render lane over the goldens and samples; `test-check-format-same.sh` `render-differs` | print the diagnostics on standard error | P2-3 |
| S45 | normal | `render-errors.sh` `--entry nosuch` | let node read a result without the entry | P2-3 |
| S46 | normal | `renderers/test/cli-guard.test.mjs` | remove the guard | P2-3 |
| S47 | not applicable | `G-REND-OUTPUTS`, `G-CE-SURFACE`'s third number | change `render.mjs` | P2-3 |
| S48 | normal | `debug-status.sh` (each command, an input with and without an error, `debug std-check --fail-alloc-at 5`); golden `modules/entry-debug-unknown` | return 0 from `emit_text`; leave `std-check`'s status | P2-1, P2-2 |
| S49 | normal | `help-registry.sh` (from P3-3); golden `diag/out-of-memory` unchanged | print the hidden row; drop the flag | P3-3 |
| S50 | normal | `G-API-SCHEMA` on the samples' builds | omit `dir` from the schema's required list and add a key to the index | P4-1 |
| S51 | boundary | `test-rules-build.sh` `index-schema-broken` | allow additional properties | P4-1 |
| S52 | data | `readme-emit.sh` (each line of `emit.def` has a row) | drop `record`'s row | P4-1 |
| S53 | data | `readme-usage.sh` | add a command to the usage only | P4-1 |
| S54 | normal | `readme-usage.sh`; `G-CE-SAME` `<global> \| usage` line | keep `[ENTRY]` | P3-3, P4-1 |
| S55 | data | `G-DOCS-EXAMPLES`; the `grep` of §5.2 | write the example's output by hand wrongly | P4-1 |
| S56 | normal | `G-CE-SAME` | change an output with no line | every gate |
| S57 | normal | `G-CE-SURFACE` | edit `stdlib/prelude.ozen` | every gate |
| S58 | normal | `G-CE-PUBLIC` | a home path in a commit message | every gate |
| S59 | normal | `G-CE-TIME` | parse every file twice in the listing | every gate |
| S60 | normal | `G-CE-SURFACE`'s third number | bump `VERSION` | every gate |
| S62 | data | self-test `command-not-in-usage`; `flag-matrix.sh` reads the command rows | add a command to `main` only | P1-2, P1-3 |
| S63 | data | self-test `renderer-arg-unknown` | pass `--theme` to the renderer | P1-3 |
| S64 | normal | `help-first.sh` | refuse a repeated flag before reading `--help` | P3-1 |
| S64 | not applicable | `help-first.sh` `check --bogus --help` exits 2 | let `--help` hide an unknown flag | P3-1 |
| S65 | normal | `version.sh` (`ozen --version` alone, and with `--strict`, twice, after `check`) | pass `--version` through as a positional | P3-3 |
| S66 | boundary | table line with 65 different `--deny` names: exit as with one | keep `level_names[64]` | P3-1 |
| S67 | normal | table lines `check --entry --strict`, `check --kitchen` (last) | take the next argument whatever it is | P3-1 |
| S68 | time and order | table line `check --kitchen a --kitchen b --emit ""` reports `--kitchen` | check the values before the repeats | P3-1 |
| S69 | path | `G-SCHED-CHECK`; table line `debug schedule --format sarif` refused; `G-CE-SAME` `debug.schedule.json` with no line | leave `debug schedule` out of `--format`'s row | P3-2 |
| S70 | normal | golden `modules/entry-menu-recipe` | keep menus first with a spec | P2-1 |
| S71 | normal | `entry-target-forms.sh` (`side.lunch`), `entry-forms.sh` changed | take the shorter module as today | P2-2 |
| S72 | normal | golden `modules/entry-package-field` | let the field name nothing silently | P2-1 |
| S72 | path | `entry-default.sh` with a package field and a target | let the field win over a target | P2-2 |
| S73 | path | `bundle-qualified.sh` | write the unqualified name in the header | P2-2 |
| S74 | side effect | `build-entries.sh` (`build nosuch --format sarif`: text, exit 1, `out/` kept) | clear `out/` before resolving | P2-2 |
| S75 | not applicable | `entry-file-target.sh` (two entries outside a package checked whole); `G-CE-SAME` on the single-file goldens | resolve a FILE outside a package to its module's entry | P2-2 |
| S76 | normal | `entry-file-target.sh` (`check buriDinner.ozen` in a copy of T1: no `NAM007`) | read the FILE alone in a package as today | P2-2 |
| S77 | boundary | `out-index-escape.sh` | write the module with `%s` as today | P4-1 |
| S61 | normal | `test-check-red-first.sh` `table-line-green` | leave the table out of `expectation_kind` | P1-1 |

The independent audit of the draft is recorded below this line, each finding added above or answered.

The audit of the draft (a subagent given §1, §4, §8 and the lists, with the sources and the build of `7afe2769`)
made 24 findings; all were taken:

- High: `debug schedule --format json` is read (H1): D9, §4.6, S69, §3. The comparison tools pass a context's flags
  to every path, so D9 would refuse thousands of runs (H2): D21 (the tools drop what a command does not read), S27,
  §3. `--fixes` and `--emit` would break `G-API-FORMATS`, `G-API-EMIT-SAME` and two CLI cases (H3): D9, D21, S21,
  S27, §4.15. A FILE target's meaning (H4): D24, S75, S76. The lint of S1 meets the renderer's arguments and
  `--version` (H5): D5's renderer list and S63, D23 and S65.
- Medium: a value that swallows the next flag (M1): D8, S67. §4.6's cells against the code (M2): the table split
  (`--record`, `--options`, the limit flags, `--fail-alloc-at`) and "reads" defined in §0 and D9; the project's debug
  does not read `--kitchen` by that definition, so it is refused, which needs no open decision. `--help` before the
  refusals (M3): S64. `check-format-same.py`'s `VALUED` lacks `--name`, and two more copies exist (M4): D21, S3.
  Red-first does not see a table line (M5): D22, S61. `G-DOCS-EXAMPLES`' fixed count (M6): S55, P4-1. The entry rules'
  gaps (M7): menus first with a spec (S70), a dotted target read two ways (S71), the package's field (S72), the
  result's `entry` (S30), a bundle from a qualified spec (S73), the bindings' `NAM009` and qualified spec (S29, S30).
  `build`'s output for a refused target (M8): D13, S74. `debug std-check`'s status (M9): D16, S48. A code and its name
  (M10): D7, S13. The entry rules in other documents (M11): §1's out of scope, §3.1's P4-1. The readers of an entry
  (M12): §3, §3.1's P2-1.
- Low: `out/index.json`'s escaping (L1): S77, D19's task. Fixed buffers (L2): `level_names[64]` is S66; `name[256]`
  leaves with the scan (S41); `--emit`'s `list[256]` cannot be exceeded once D8 refuses a repeated item (seven names,
  53 characters at most), so it is answered, not tested. The commands outside the registry (L3): D5's command list,
  S62. The position of `NAM010` and `NAM009` (L4): answered in S28: the first file's `1:1`, as `debug entry` and
  `bundle` give today; a span of the command line is no source position, and JSON and SARIF print the same span. The
  order of several refusals (L5): S68. §3's lines of `init` and `debug entry` with a FILE (L6): corrected. The
  formats' comparison in `check-emit-same.py` (L7): D9 keeps the runs without `--emit`, S21's row.
- §8: the item "whether the commands of §4.6 are right" was decidable by the code and moved to P3-2's confirmation;
  the item on messages keeps only their wording, since their form follows `jc-flags.sh`.

The audit of P4-2 (a subagent given §1, §3's lists, §4, §8, the cases and goldens of the range and the build of
`HEAD`, with probes on a package of three modules, one in a folder, and on a folder of loose files, each run also on
the range start's build) adds these rows:

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S13 | path | table line `--allow SAF --warn SAF` (a category over two flags) | compare only the names `ozni_diag_lookup` reads | P4-2 |
| S36 | boundary | `build-limit.sh` (`build --max-input-bytes 10`: `check`'s lines, exit 1, `out/` kept, no index) | list the entries of a project over a limit | P4-2 |
| S38 | normal | `entry-no-project.sh` (`debug entry` with no package and no FILE refuses as `render` does, exit 2) | load an empty project for `debug entry` | P4-2 |
| S66 | boundary | table line with `criticalPath` as the 65th `--deny` name: exit 1, `error SCH009` first | read the 65th name and drop it | P4-2 |
| S76 | path | `entry-file-path.sh` (a package's FILE as an absolute path, `../pkg/soup.ozen` and `side/../soup.ozen`: `check`, `check --format json`, `debug entry`, `debug ir`, `render`, `bundle`, `build` as for `soup.ozen`; a file outside the package is `NAM010`) | match the typed path with the folder walk's path only | P4-2 |

and finds and answers:

- Two faults, each fixed with its case first. A FILE target inside a package typed as an absolute path or through
  `..` was `NAM010` for every command (the core matched the typed text with the walk's path, and only a leading `./`
  was dropped), where D24 has it name the file's module; `cli/src/main.c` now rewrites such a target to its path from
  the package's folder before the core sees it (`package_targets`), resolving the file's folder and not the file, so
  a linked file keeps its name. `debug entry` with no package and no FILE loaded an empty project and printed `NAM010`
  at `std/package.ozen` with exit 1 (as at the range start), while `render`, whose entry it prints (D10), and every
  other command that takes an entry say `ozen: no FILE given and no package.ozen in this folder` with exit 2; only
  `debug definitions`, which lists std's definitions, keeps the empty project. Neither changes an output of the
  comparison: no argument line of the inputs names an absolute path or `..`, and no path runs `debug entry` without
  a file.
- Three claims held with no case that showed them, now pinned (the rows above, green at their parent and excused in
  `scripts/red-first-exceptions.txt`): the 65th level name takes effect (S66's line read 65 names, but a 65th dropped
  silently would pass it), a category given to two flags is refused (S13; `safety/cli-allow-saf` runs its two flags
  apart since P3-1), and `build` over an input limit prints `check`'s lines (S36; only `G-CE-SAME`'s allowed lines
  covered it, and an allowed line does not say what the new output is).
- Answered with no test: a second target (`check a b`, `render a b`, `bundle a b`, `debug entry a b`, `debug ir a b`)
  and a target of a command that takes none (`debug options foo`, `debug fields foo`, `debug modules soup`, `init a
  b`, `unbundle a b`) print the usage with exit 2, as at the range start, so no target is dropped; `--kitchen=home`
  and `--` are `cli: unknown option` with exit 2, so no value is dropped; an empty target (`check ""`, `build ""`,
  `debug entry ""`) and `--entry " "` are `NAM010` with the text, S32's answer for a target that names no entry (D8's
  refusal is a flag's value's); `--entry a:b` is `NAM010` while a target `a:b` is `cli: use a module path, not
  file:name` (`entry-colon.sh`), since the colon rule is a target's and a name with a colon names nothing (D11); a
  target beside an `--entry` that names nothing in it (`check soup --entry stew`) is `NAM010` with the `--entry`
  value, the spec of D11; `build --max-depth 2` builds each entry with `MAC002` and exit 1 while
  `--max-input-bytes 10` stops the listing, since the listing stops for the parse's stops (S36's correction) and a
  limit of the analysis is an entry's error; `build .` is `NAM010` (the range start's `cli: no entry matches .`),
  since a folder target is a module's folder and no target builds the project; a FILE outside the package named from
  inside it (`check ../outside/solo.ozen`) is `NAM010`, as a dependency's FILE is (§3, P2-2); `render` and `bundle`
  whose entry is `NAM010` write no `-o` file; `out/index.json` writes a byte below 0x20 as `\u00XX`
  (`put_json_string`), and `out-index-escape.sh` pins `"` and `\` only, since a file name with a control byte is
  not a module any input has.
- §8: both items stay with the person; what a command decides of them is pinned (the table's messages,
  `readme-usage.sh`, `readme-emit.sh`, `G-DOCS-EXAMPLES`). §3's note of P1-3 sends `render --lang xx`, `--dialect
  nosuch`, `--stage nosuch` and `render -o nodir/x.html` to §8, which has no such item: S18 decides them for this
  plan (a value that names something unknown keeps the range start's answer, pinned by the `unknown` lines), and
  whether the renderer refuses them is a question of `renderers/`, outside this plan's files (S57).
- Outside this plan's files, handed on: `core/src/levels.c`'s 64-bit mask, which prints no `SAF002` for a SAF
  selector given as the 65th or a later level name (§3, P3-1), to plan E's one judgment of limits.

---

## 6. Phases and tasks

Each phase gate runs `G-CE-PUSH`, `G-CE-SAME`, `G-CE-SURFACE`, `G-CE-TIME`, `G-CE-PUBLIC`, `G-CE-CLI`, `G-CE-FLAGS`
(from P1-4), `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-CE-CI` before the next phase. Reports name each
platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's mutation check (§5.3, "Break it by")
is part of each task's done condition: the break makes the test fail and the undo makes it pass, recorded as a
self-test case or one line of the commit message. A task that changes outputs writes their `- Changed output:` lines
in §9 before its phase gate; its red expected outputs, its green cases and its code are separate commits, in that
order, and the green commit's SHA is a line of `scripts/red-first-exceptions.txt` (D1).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | D7, D11, D14, D17, D18 and D24 were decided by the owner on 2026-12-17, as recommended (§2); P0-1 checks them again against the facts at the range start, and a decision a fact contradicts goes back to the owner before the commit; commit this file and the overview item (``- `plans/ozen-cli-entries.md`: the command's flags given twice, naming nothing or unread are refused, and one function of the core chooses the entry (plan C); goals `G-CE-*`. In progress.``, generated files included); record the range start and the not-run goals in §9; the confirmation of §3.1 for P0-1 | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-cli-entries.md` is 25, `grep -c '\[open\]$' plans/ozen-cli-entries.md` is 0 and `grep -c '^- \*\*Decision:' plans/ozen-cli-entries.md` is 25; the range start equals `git rev-parse HEAD~1` at that commit; the two commands of §5.3's check give nothing and 0; `G-CE-LINT` |
| P0-2 | Phase gate (push of the start) | `G-CE-CI` |

### Phase 1 — the registry and its gate

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D22: the case `table-line-green` of `scripts/test-check-red-first.sh` first; `tests/cli/flag-cases.tsv` as a kind of `expectation_kind` in `scripts/check-red-first.sh`, run at the commit and at the parent in plan A's form (S61); only if §3.1 found plan A's `--only` missing, `--only NAME` in `scripts/run-cli-tests.sh` with plan A's cases first | the self-tests fail at the parent and pass; `G-REPO-SELFTESTS`; `scripts/check-red-first.sh` on a commit adding a line of `flag-cases.tsv` green at its parent reports it not red |
| P1-2 | D5: `cli/src/flags.def` with the 31 flag rows (`COMMANDS` as §4.6, `REPEAT` and `HIDDEN` unused until Phase 3), the command rows and the renderer's arguments; `put_usage`, `take_options`, `unread_flag` and `main`'s dispatch from it, `--help`, `--no-spans`, `--rules` and `init`'s `--name` through it, the renderer's arguments from its list; its line in `scripts/layers.txt`; `help-registry.sh`; the confirmation of §3.1 (S1, S2, S62) | `G-CE-SAME` with no line of §9; `G-CORE-LAYERS`; `G-CE-CLI`; `G-CORE-BUILD` |
| P1-3 | D6, D21: the self-test cases first, then `scripts/cli_flags.py` and `scripts/check-cli-flags.py`, its line of `scripts/selftests.txt`, the row `G-CLI-FLAGS` with the gate `plan:plans/ozen-cli-entries.md`, `tests/cli/flag-cases.tsv` with the `unknown` lines and the render-only `unread` lines at the range start's behaviour and every other pair `n/a: until Phase 3` (the lint accepts such a reason; P3-3 removes them), `tests/cli/flag-matrix.sh`; the valued flags of `compare-outputs.py`, `check-format-same.py`, `check-emit-same.py` and `check-ir-invariant.py` from `cli_flags.py`; the lint's paragraph in `docs/gates.md` (S3–S6, S8, S18, S63) | the self-test fails at the parent and passes; `G-CE-FLAGS` passes with the count of `n/a: until Phase 3` lines printed; `G-CE-SAME` with no line; `G-API-FORMATS`; `G-API-EMIT-SAME`; `G-CE-CLI`; `G-REPO-SELFTEST-COVERAGE` |
| P1-4 | Phase gate | `G-CE-PUSH`, `G-CE-SAME`, `G-CE-SURFACE`, `G-CE-TIME`, `G-CE-PUBLIC`, `G-CE-CLI`, `G-CE-FLAGS`, `G-CE-CI` |

### Phase 2 — the entries

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | D10, D12, D16 (the core): the red goldens and the unit cases of §5.2 first, then the green golden, each in a commit; the resolution and the list in `core/src/resolve.c` with their declarations in `core/src/ozni.h` and `core/src/resolve.h`, `ozni_render_entry` replaced (no menus first with a spec); the run's resolution of `set.entry` and the package's `entry:` (`core/src/check.c`, `run.c`, `sema.c`), `bundle.c` through it; `std-check`'s status; the new goldens' lines in §9; the confirmation of §3.1 (S28–S30, S37–S39, S48, S70, S72) | its goldens and cases fail at the parent and pass; `G-CORE-GOLDEN`; `G-CORE-UNIT`; `G-API-HEADER`; `G-CE-SAME` with the lines of §9 |
| P2-2 | D10, D11, D13, D14, D24 (the command): the CLI cases of §5.2 first (`entry-ambiguous.sh`'s and `entry-forms.sh`'s new expectations among them), the `--entry` lines of `flag-cases.tsv`; then `check`, `build`, `render`, `bundle` and `debug` through the core's resolution and list, the text scan and its helpers removed, a FILE target (D24), `build`'s FILEs (D14), a refused `build` target (S74), the qualified bundle (S73); the lines of §9 for `build` and the package goldens' FILE lines; the confirmation of §3.1 (S31–S36, S40–S43, S71, S73–S76) | its cases fail at the parent and pass; `grep -c 'collect_entries' cli/src/main.c` is 0; `G-CE-CLI`; `G-CORE-GOLDEN`; `G-SAMPLE-CHECK`; `G-CE-SAME` with the lines of §9 |
| P2-3 | D15: `render-errors.sh`, `cli-guard.test.mjs` and the case `render-differs` of `test-check-format-same.sh` first; `render` prints `check`'s text for the entry on an error result and does not start node; the guard in `renderers/cli.mjs`; the render lane of `scripts/check-format-same.py`; the lines of §9 for `render` (S44–S47) | its cases fail at the parent and pass; `G-API-FORMATS`; `G-REND-TESTS`; `G-REND-OUTPUTS`; `G-CE-CLI`; `G-CE-SAME` |
| P2-4 | Phase gate | `G-CE-PUSH`, `G-CE-SAME`, `G-CE-SURFACE`, `G-CE-TIME`, `G-CE-PUBLIC`, `G-CE-CLI`, `G-CE-FLAGS`, `G-CE-CI` |

### Phase 3 — the flags

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D7, D8: the `twice` and `empty` lines of `flag-cases.tsv` (with the missing value, the alias, 65 names and the order) and `help-first.sh` first, replacing their `n/a: until Phase 3`; the registry's `REPEAT`, `--help` read first, the refusal of a second occurrence, of an empty or missing value, of an empty or repeated list item, and the rule of the same diagnostic over `--allow`, `--warn`, `--deny` through `ozni_diag_lookup`; `level_names` without a cap; `init`'s `--name` (S9–S17, S19, S64, S66–S68) | the lines fail at the parent and pass; `G-CE-FLAGS`; `G-CE-CLI`; `G-CE-SAME` |
| P3-2 | D9, D21: the `unread` lines and the self-tests' `unread-dropped` first; the confirmation of §3.1 (each cell of §4.6); `unread_flag` from the registry's `COMMANDS` and forms (`--emit` with JSON, `--fixes` in text, `build --format sarif`, `debug schedule --format json`); the comparison tools drop each path's unread flags, the two text emit paths leave `scripts/compare-outputs.py`, `scripts/check-emit-same.py` runs `--emit` in JSON only and keeps its runs without `--emit`; `lr-emits-same.sh` and `record-emit.sh` rewritten (S20–S27, S69) | the lines fail at the parent and pass; `G-API-EMIT-SAME`; `G-API-FORMATS`; `G-SCHED-CHECK`; `G-REPO-SELFTESTS`; `G-CE-FLAGS`; `G-CE-CLI`; `G-CE-SAME` |
| P3-3 | D17, D20, D23 (the usage): the hidden row of `--fail-alloc-at`, `put_usage`'s `bundle [ENTRY|DIR]` and `--version` as a command, with `help-registry.sh`'s check of the hidden row and `version.sh` first; the `<global> \| usage` line of §9; the row `G-CLI-FLAGS` to the gate `lint`, with no `n/a: until Phase 3` line left (S2, S7, S49, S54, S65) | `G-CE-FLAGS` with 0 `until Phase 3`; `awk` of S7 prints `lint -`; `G-CORE-GOLDEN` (`diag/out-of-memory`); `G-CE-CLI`; `G-CE-SAME` |
| P3-4 | Phase gate | `G-CE-PUSH`, `G-CE-SAME`, `G-CE-SURFACE`, `G-CE-TIME`, `G-CE-PUBLIC`, `G-CE-CLI`, `G-CE-FLAGS`, `G-CE-CI` |

### Phase 4 — the schema, the documents, the audit and the end

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | D18, D19, D20: `test-rules-build.sh` `index-schema-broken`, `out-index-escape.sh`, `readme-usage.sh` and `readme-emit.sh` first; `schemas/index.schema.json`, `api_schema`, and `build_one`'s JSON escaping; `cli/README.md` (the block of commands, the rules' paragraph with its run example, the emit table) and `G-DOCS-EXAMPLES`' count of its examples in `ci/goals.tsv`; `reference/language.md`'s row of `debug entry`; the confirmation of §3.1 (the entry rules left in `docs/concept.md`) (S50–S55, S77) | the cases fail at the parent and pass; `G-API-SCHEMA`; `G-DOCS-EXAMPLES`; `G-DOCS-LINKS`; `G-CE-CLI`; the `grep` of §5.2 |
| P4-2 | Audit: a subagent reads §1, §4, §8, the lists of §3 and §4.6, the cases and goldens written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3's check give nothing and 0; the goals of each fix |
| P4-3 | Last gate | `G-CE-PUSH`, `G-CE-SAME`, `G-CE-SURFACE`, `G-CE-TIME`, `G-CE-PUBLIC`, `G-CE-CLI`, `G-CE-FLAGS`, `G-CE-CI` |
| P4-4 | The commit that records the end in §9, moves this file to a line of `plans/README.md` and removes the overview item; push (D25) | after it, `test ! -e plans/ozen-cli-entries.md`, `grep -c 'ozen-cli-entries' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-cli-entries.md' plans/README.md` is 1, `grep -c 'plan:plans/ozen-cli-entries.md' ci/goals.tsv` is 0, `G-CLI-FLAGS` passes in `scripts/goals.sh --lint`, `G-CE-PUBLIC`, and `G-CE-CI` |

§5.3's check (the plan's own consistency, run at P0-1 and P4-2):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-cli-entries.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-cli-entries.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-cli-entries.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `scripts/check-red-first.sh`, `scripts/test-check-red-first.sh` (and `scripts/run-cli-tests.sh`, `scripts/test-run-cli-tests.sh` only if plan A's `--only` is missing) |
| P1-2 | P0-2 | `cli/src/flags.def`, `cli/src/main.c`, `scripts/layers.txt`, `tests/cli/help-registry.sh` |
| P1-3 | P1-2 | `scripts/cli_flags.py`, `scripts/check-cli-flags.py`, `scripts/test-check-cli-flags.sh`, `scripts/selftests.txt`, `ci/goals.tsv`, `tests/cli/flag-cases.tsv`, `tests/cli/flag-matrix.sh`, `scripts/compare-outputs.py`, `scripts/check-format-same.py`, `scripts/check-emit-same.py`, `scripts/check-ir-invariant.py` (their valued flags), `docs/gates.md` |
| P1-4 | P1-1, P1-3 | this file (§9) |
| P2-1 | P1-4 | `core/src/resolve.c`, `core/src/resolve.h`, `core/src/ozni.h`, `core/src/check.c`, `core/src/run.c`, `core/src/sema.c`, `core/src/bundle.c`, `core/tests/unit/test_api.c`, `tests/golden/modules/entry-*`, `scripts/red-first-exceptions.txt`, this file (§9; §3 for the facts found) |
| P2-2 | P2-1 | `cli/src/main.c`, `tests/cli/entry-*.sh` (`entry-forms.sh`, `entry-ambiguous.sh` changed), `tests/cli/build-entries.sh`, `tests/cli/build-files.sh`, `tests/cli/bundle-qualified.sh`, `tests/cli/debug-status.sh`, `tests/cli/flag-cases.tsv` (`--entry`), `scripts/red-first-exceptions.txt`, this file (§9) |
| P2-3 | P2-2 | `cli/src/main.c` (`render`), `renderers/cli.mjs`, `renderers/test/cli-guard.test.mjs`, `scripts/check-format-same.py`, `scripts/test-check-format-same.sh`, `tests/cli/render-errors.sh`, this file (§9) |
| P2-4 | P2-3 | this file (§9) |
| P3-1 | P2-4 | `cli/src/flags.def`, `cli/src/main.c`, `tests/cli/flag-cases.tsv`, `tests/cli/help-first.sh` |
| P3-2 | P3-1 | `cli/src/flags.def`, `cli/src/main.c`, `tests/cli/flag-cases.tsv`, `scripts/cli_flags.py`, `scripts/compare-outputs.py`, `scripts/test-compare-outputs.sh`, `scripts/check-format-same.py`, `scripts/test-check-format-same.sh`, `scripts/check-emit-same.py`, `scripts/test-check-emit-same.sh`, `scripts/check-ir-invariant.py`, `tests/cli/lr-emits-same.sh`, `tests/cli/record-emit.sh`, `ci/goals.tsv` (if `G-API-EMIT-SAME`'s pattern names a count), this file (§4.6) |
| P3-3 | P3-2 | `cli/src/flags.def`, `cli/src/main.c` (`put_usage`, `--version`), `tests/cli/help-registry.sh`, `tests/cli/version.sh`, `ci/goals.tsv` (`G-CLI-FLAGS`'s gate), `tests/cli/flag-cases.tsv`, this file (§9) |
| P3-4 | P3-3 | this file (§9) |
| P4-1 | P3-4 | `schemas/index.schema.json`, `cli/src/main.c` (`build_one`), `scripts/rules_build.py`, `scripts/test-rules-build.sh`, `cli/README.md`, `ci/goals.tsv` (`G-DOCS-EXAMPLES`), `reference/language.md` (one row), `docs/concept.md` (if §3.1 finds a rule), `tests/cli/readme-usage.sh`, `tests/cli/readme-emit.sh`, `tests/cli/out-index-escape.sh` |
| P4-2 | P4-1 | this file; for its findings, the files of the part they concern |
| P4-3 | P4-2 | this file (§9) |
| P4-4 | P4-3 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files, `ci/goals.tsv` (no `plan:` row left) |

P1-1 and P1-2 touch no file in common and run beside each other, each in its own worktree. P1-3 edits the comparison
tools that P3-2 edits again, in order. Phase 2's and Phase 3's tasks all edit `cli/src/main.c` (and Phase 3's the registry and the case table) and run in order. P2-1 is the core
and P2-2 its caller; P2-3 reads the entry P2-2 resolves.

---

## 8. Handed to the user

- The wording of the new messages (`cli: --X given twice`, `cli: --X names nothing`, `cli: --X names ITEM twice`, `cli: --X needs a value`, `cli: --emit applies to check --format json only`, `cli: --fixes applies to text output only`, `cli: build takes --format sarif only`, `cli: --version takes no other argument`); their form (`cli: --X applies to A, B and C only`) follows `jc-flags.sh` — Reason a command cannot decide: whether a sentence reads clearly to a person is a person's reading; the cases pin the text once chosen.
- The paragraph of `cli/README.md` on the rules and the table of the emit names — Reason a command cannot decide: the cases check that the table covers `emit.def` and that the example runs, not that the paragraph is clear.

---

## 9. Record

Only four kinds of line: the range start, the phase gates, the changed outputs (`- Changed output: CONTEXT | PATH |
REASON`, the order `scripts/compare-outputs.py` reads, written by the task that changes them) and the end. Facts found
while working change §3, §4 and §5 directly.

- Range start: a12ebfd096e645a6a7c06e2a918e7d4b35853057
- Not run on this machine (`G-CE-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0-2: push `a397a029` (the start); ci.yml run 50255622091 and agents.yml run 50255622252 succeeded.
- Phase gate P1-4: `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CE-SAME` `compare: 2891 contexts, 90682 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CE-SURFACE` `surface: 0 0 0`; `G-CE-CLI-FLAGS` pass; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `a1772136`; ci.yml run 50270504756 and agents.yml run 50270504736 succeeded.
- Phase gate P2-4: `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CE-SAME` `compare: 2915 contexts, 91184 runs, 0 differ, 3293 allowed, 0 stale, 3.6% allowed`; `G-CE-SURFACE` `surface: 0 0 0`; `G-CE-CLI-FLAGS`, `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `09833083`; agents.yml run 50288975731 succeeded, ci.yml: see below.
- Phase gate P3-4: `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CE-SAME` `compare: 2916 contexts, 87107 runs, 0 differ, 3352 allowed, 0 stale, 3.8% allowed`; `G-CE-SURFACE` `surface: 0 0 0`; `G-CLI-FLAGS` (gate `lint`) `cli-flags: 31 flags, 124 aspects, 0 missing, 0 stale, 0 unregistered`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `dda5959d`; ci.yml run 50304042428 and agents.yml run 50304042450 succeeded (P2-4's ci.yml run 50288975755 succeeded too).
- Last gate P4-3 (after P4-1 and the audit P4-2): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CE-SAME` `compare: 2916 contexts, 87107 runs, 0 differ, 3352 allowed, 0 stale, 3.8% allowed`; `G-CE-SURFACE` `surface: 0 0 0`; `G-CLI-FLAGS` pass; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `42d8f915`; ci.yml run 50314205436 and agents.yml run 50314205135 succeeded.
- End (2026-12-18): the command's flags live in one registry (`cli/src/flags.def`) that the usage, the parser and the lint `G-CLI-FLAGS` read; a flag given twice, a missing or empty value, an empty or repeated list item and a flag the command does not read are refused, `--help` is read first and `--version` stands alone; one function of the core (`ozni_project_entry`) resolves `--entry`, a bundle's `entry:` and a target to an entry of the project's own modules, `NAM010` and `NAM009` with `MODULE.NAME`, and every command takes its entry from it; `build` builds every entry and stops on a project it cannot list; `render` prints `check`'s lines for an error and the renderer refuses a result without its entry; the comparison tools pass only the flags a run reads; `out/index.json` has a schema and escapes its strings; `cli/README.md` holds the usage's commands and the rules. 1,413 changed outputs, each a line above. Handed on: `levels.c`'s 64-bit mask of `SAF002` (plan E), `build_one`'s fixed buffers, and the renderer's silent acceptance of unknown values (§5.3's audit).
- Changed output: <global> | option.missing-value | a valued flag that is the last argument is refused with cli: --kitchen needs a value, where the usage was printed (D8)
- Changed output: <global> | usage | the usage names bundle's folder, ozen bundle [ENTRY|DIR] [-o FILE] (D20), and no longer prints the hidden --fail-alloc-at N (D17)
- Changed output: <global> | option.emit-unknown | check --emit bogus without --format json is refused with cli: --emit applies to check --format json only before its value is read, where the usage was printed (D9)
- Changed output: <global> | option.format-unknown | the usage it prints names bundle's folder (D20) and no longer prints the hidden --fail-alloc-at N (D17)
- Changed output: <global> | option.estimates-unknown | the usage it prints names bundle's folder (D20) and no longer prints the hidden --fail-alloc-at N (D17)
- Changed output: tests/golden/decl/package.ozen | * | the golden moved to decl/package/, a folder of its own, since a loose package.ozen made tests/golden/decl a package for every FILE of it (D24)
- Changed output: renderers/test/inputs/dims.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/eggs.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/lr-choice.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/lr-dish-label.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/record.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/same-pot.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/small.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/until.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: renderers/test/inputs/waves.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/absorbs-amount.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/absorbs-field.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/absorbs-portion.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/absorbs-safety.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/absorbs-volume.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/extend-undefined.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/joins-not-joining.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/joins-not-marked.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/joins-second-food.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/joins-timed.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/separates-ends.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actiondef/separates-field.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/boil-from-cold.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/boil-medium.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/capacity-from-amount.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/capacity-mixture.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/dissolve-one-food.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/error-in-unused-variant.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/freeze-misuse.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/freeze-misuse.ozen --kitchen small | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/freeze.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/lid-only-simmer.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/no-overload.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/season-absorbs.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/actions/season-pcs.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/assemble-amount.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/builtin-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/choose-word.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/enum-other-enum.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/equipment-kind.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/item-lists.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/item-sorts.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/lid-values.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/make-sort.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/refused-use.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/serve-duplicate.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/too-many.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/argcheck/tuple-more.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/args/food-arithmetic.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/args/make-arg-dimension.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/args/quantity-arithmetic.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/exclusive-kitchen.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/make-arg-range.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/optional-ranged.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/servings-make-invalid.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/servings-make-own-range.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/servings-make-positional.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/servings-make-zero.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/servings-menu-header.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/bounds/types-json-exclusive.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/assembly-traits.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/bound-equals-list.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/coarser-once.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/contains-leaves.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/convert-traits.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/display.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/effect-each-axis.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/effect-lost-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/effect-lost-mixture.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/effect-none-declared.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/effect-partial.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/effect-raise.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/empty-and-until.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/leaf-without-axis-outputs.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/leaf-without-axis.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/list-as-whole.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/part-exact.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/part-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/reach-place.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/reach-whip.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/requirement-leaves.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/trait-as-type.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/traits.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/types-by-leaf.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/composite/wash-tofu.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/config/kitchen-annotation.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/config/options-typed-not-options.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/control/servings-unknown-condition.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/control/servings-zero-condition.ozen -s 0 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/annotation-args.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/annotation-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/annotation-property.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/annotation-targets.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/check-plain-type.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/check-reserved-type.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/fields-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/fields-known.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/fields-sort.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/fields-unknown.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/kind-follow-vessel.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/kind-leaves-lines.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/kind-plate-vessel.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/kind-variant.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/kitchen-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/marker-in-parts.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/name-param-requirement-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/name-plate-vessel.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/trait-arg-missing.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/trait-enum-arg.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/defs/value-slots.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/diag/check-codes.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/diag/fix-suggestion.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dim/base-unit-redefine.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dim/deny-strict-annotation.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dim/unit-cycle.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/check-levels.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/check-levels.ozen --allow hearty | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/check-levels.ozen --deny filling | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/check-levels.ozen --warn hearty | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/check-names.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/check-report.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/check-unknown.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/concentration-bounds.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/concentration-media.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/concentration-seasoned.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/concentration-unitless.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/concentration-unknown.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/concentration.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/decl.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/dish-names.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/empty.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/entry-unplated.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/entry.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/field-values.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/food-contains.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/food-mismatch.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/food-undefined.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/liquid-bowl.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/liquid-false-water.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/liquid-flat.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/liquid-order.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/made-twice.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/modules.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/name-as-word.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/not-liquid.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/reserved-names.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/serve-annotation.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/serve-chilled.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/serve-frozen.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/serve-held.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/serve-hold.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/serve-leaves.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/shared.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/dish/value-after-menu-step.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/annotations.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/axis-values.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/calibration.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/calls.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/checks.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/codes-stay.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/concentration.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/deep-records.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/enum-values.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-action.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-dish.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-ingredient-estimates.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-ingredient-heating.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-ingredient-props.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-ingredient.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-kind-props.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-kind.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-kitchen home.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-part-props.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-part.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-source.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-trait.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-variant.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/fields-vessel.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/finer.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/kitchen-entries.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/not-duplicates.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/options --options opts.ozen --cooks 2 opts.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/options --options opts.ozen opts.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/options opts.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/parameters.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/part-names.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/read-first-concentration.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/read-first-doneness.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/read-first-levels.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/type-fields.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/duplicates/variants.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/egg/ne-set.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/egg/served-raw.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/egg/shell.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/bad-data-no-estimate.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/cut-unsized.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/definitions-section.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/done-any-size.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-composite.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-heated.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-levels.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --allow liquidBoilsAway | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny EST | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-levels.ozen --deny liquidBoilsAway | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-menu.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-name-hidden.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-not-judged.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-other-enum.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-overflow.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-rate-twice-reversed.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-rate-twice.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-released-liquid.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-same.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/evaporation-uncovered.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/expect-no-data.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/extend-other-field.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/extend-twice.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/extend-undefined.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/inline-and-extend.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/levels.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/levels.ozen --deny shortHeating --deny hazardWait | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/liquid-dry.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/liquid-order.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/liquid-substituted.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/model-incomplete.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/off-bad-data.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/off-bad-data.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/order-deny.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/order-medium.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/order-no-data.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/order-overlap.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/order-time.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/properties-twice.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/properties.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/rise-boiling.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/rise-none.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/rise-not-heat.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/rise-written.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/rise.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/schedule-per-dish.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/section-annotations.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/section-dims.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/section-hardness-value.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/section-heating-keys.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/section-source.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/section-unknown-field.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/std-whole.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/thickness-field.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/until-stage-value.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/value-zero-at.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/value-zero-done.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/wait-menu.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/wait-short.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/wait-sum.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/whole-at.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/whole-thickness.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-default.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-enough.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-leaves.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-menu.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-no-rise.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-par.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-range.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-rounding.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/estimates/written-until.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/ir/waves-in-ir.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-diamond.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-form.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-fuel.ozen --options today --max-steps 4 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-many.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-no-code.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-operand.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-operand.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-severity.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/check-without-kitchen.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/cleanup-without-kitchen.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/cooker-capacity.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/misspelled-cleanup.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/negative-count.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/pan-capacity.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/range-bounds.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/range-open-ended.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/unitless-capacity.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/kitchen/unknown-field.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/langitems/reserved-each-kind.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/levels/duplicate-fixed annotated.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/levels/unended-name.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/levels/unended-name.ozen --allow unended | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/levels/unended-name.ozen --deny unended | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/levels/unended-name.ozen --warn unended | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/limits/depth-exact.ozen --max-depth 2 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/limits/input-exact.ozen --max-input-bytes 54 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/limits/internal-diners-exact.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/limits/internal-makeDepth-exact.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/limits/internal-recipeParams-exact.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/limits/nodes-exact.ozen --max-nodes 5 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/bound-list-edges.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/bound-list-ended.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/list-by-name.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/list-portions.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/unended-divided.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/unended-ends.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/unused-in-make-only.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/linear/unused-in-make.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/buy-states.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/make-bare.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/make-buy-swap.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/make-servings-per-serving.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/multiple-outputs.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/output-contains.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/output-properties.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/output-type-checked.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/output-type-default.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/output-type-explicit.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/split-pass.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/waves.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/menus/while-warm-strict-ok.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/mix/contents-shown.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/modules/entry-multiple.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/modules/entry-one-menu.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/modules/entry-whole-project.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/modules/forward-reference.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/modules/local-overrides-import.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/modules/no-entry.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/modules/unknown-module.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/names/duplicate-definition.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/names/lid-local-enum.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/names/new-words.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/names/std-removed-unused.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/names/unit-recipe-name.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/parts/part-trait-clash.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/people/choice-use.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/people/count-once.ozen --options four | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/people/diners-count.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/people/unpicked-checked-options.ozen --options two | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/people/unpicked-checked.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/people/zero.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/pipe/nodes-exact.ozen --max-nodes 7 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/continuation-decl.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/continuation-menu.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/marks-off-record.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/marks-off.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/marks-wrong-place.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/none-default.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/origin-servings.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/schedule-none-sibling.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/servings-missing.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/servings-ways.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/source-missing.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/supplied-wrong-target.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/unstated-name.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/unstated-place-off.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/record/unstated-place.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/removed/heating-bare.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/removed/props-hardness.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/removed/props-heating.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/removed/raw-edible.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/removed/safe-doneness.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/result/alias-type.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/result/checked-in-make.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/result/declaration-kind.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/result/dissolve-declared.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/result/nested-make.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/result/shape.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/result/written-states.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-angle.ozen --options wheatFree | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-kind-forms.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-kind-known.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-kind-known.ozen --options allergic | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-kind-named.ozen --options wheatFree | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-kind-trait-parent.ozen --options wheatFree | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-kind-unknown.ozen --options wheatFree | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-paren.ozen --options wheatFree | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/allergen-two.ozen --options both | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/beef-potato.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/derived-hazard.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/hazard-dirt-only.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/joins-allergen.ozen --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/joins-raw.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/lightly-cooked.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/lightly-cooked.ozen --allow SAF | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/lightly-cooked.ozen --allow lightlyCooked | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/made-then-changed.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/min-doneness-default.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/min-doneness-hazard-raw.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/min-doneness-part-mixture.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/min-doneness-part.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/min-doneness-served.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/min-doneness-transition.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/minced-beef.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/raw-edible-derived.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/raw-edible-rule.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/raw-rice-potato.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/requirement-allergen.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/requirement-allergen.ozen --allow axisValue | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/soil-conversion.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/soil-served.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/soil-served.ozen --allow soilServed | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/tuple-result.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-fields.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-parent.ozen --options wheatFree | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-parent.ozen --options wheatFree --allow NAM | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-type.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-type.ozen --allow NAM --allow SAF | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-type.ozen --allow undefined | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/safety/unknown-unused.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/sched/simmer-lid.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/sched/too-many-cooks-exact.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/sched/too-many-cooks.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/serve/chilled-no-dish.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/body-marker.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/buy-dim.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/calibration-keys.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/convert-hazard.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/field-typo.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/heating-keys.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/kitchen-entry.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/kitchen-section.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/make-args.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/make-not-recipe.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/part-over.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/plate-on-kind.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/props-dim.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/props-enum.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/silent/props-typo.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/stages/made-lints-no-entry.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/stages/make-no-result-food.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/stages/make-no-result.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/stages/no-entry-all.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/axes-reached.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/axis-contradiction.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/axis-unreachable.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/boil-water.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/cooked-rice-alias.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/dissolve-requirement.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/effect-time.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/identity-effects.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/lacks-not-set.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/skin-cut-refused.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/skin-edible-cut.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/temp-initial.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/whipped-alias.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/whipped-alias.ozen --options milkFree | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/whipped-plate.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/whole-size-not-pieces.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/whole-size-std.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/state/whole-size.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/syntax/omit-parens.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/syntax/paren-newline.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/syntax/string-utf8-passthrough.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/alternatives.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/bare-part.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/combination.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/compare-range.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/compare-time.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/contained.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/named-positional.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/part-trait.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/partly.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/same-text.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/state-compare.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/state-exact.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/state-has.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/value-arg-alias.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/value-arg-count.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/typeargs/value-arg-name.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/until/water-first.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/alternative-capacity.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/boiled-water-flat.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/count-short.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/fallback-order.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/frozen-liquid.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/menu-capacity.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/menu-capacity.ozen --kitchen home -s 2 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/mixture-overflow.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/shared-capacity.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/shared-capacity.ozen --kitchen home -s 1 | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/shared-leftover.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/split-mixture.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/vessels/volume-bounds.ozen --kitchen home | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/wash/drain-twice.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/wash/soil-dirt-follows.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/wash/soil-removed.ozen | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: tests/golden/wash/wait-or-wash.ozen --kitchen home --options today | * | build FILE outside a package reads the file as the project and builds each of its entries, where it refused a file of several or none (D14, D24)
- Changed output: samples/T1 --kitchen home --entry buriDinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T2 --kitchen home --options family --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T3a --kitchen noCooker --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T3a --kitchen noCooker --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T3b --kitchen withDishwasher --cleanup afterMeal --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T3b --kitchen withDishwasher --entry curryRice --cleanup afterMeal | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T3b --kitchen withDishwasher --entry dinner --cleanup afterMeal | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T4 --entry karubiDon | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T4 --entry rawKarubi | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/T4 --kitchen home --entry karubiDon | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/curryRice --cooks 1 --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/curryRice --cooks 2 --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/curryRice --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/curryRice --kitchen home --cooks 2 --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/curryRice --kitchen home --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/dishLunch --kitchen home --entry lunch | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/dishLunch --kitchen home --entry lunch --strict | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuB --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuB --kitchen home --cooks 2 --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuB --kitchen home --entry curryRice | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuC --kitchen home --cooks 2 --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuC --kitchen home --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuD --kitchen home --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuD --kitchen home --options family --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuE --kitchen home --cooks 2 --entry juiceTime | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: samples/menuE --kitchen home --entry juiceTime | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/modules/qualified-make --entry dinner | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | * | build --entry NAME with no target builds that entry only, where it built every entry (D10, S35)
- Changed output: tests/golden/bounds/exclusive-range-lower.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/bounds/exclusive-space.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/defs/meta-syntax-error.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/diag/code-and-name.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/diag/depth-exceeded.ozen --max-depth 3 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/diag/out-of-memory.ozen --fail-alloc-at 3 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/duplicates/syntax-first.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/estimates/json-syntax-error.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-annotation --max-depth 2 --options home limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-annotation --max-nodes 5 --options home limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-annotation --max-steps 1 --options home limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-annotation --max-steps 1 limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-annotation --options home options.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-annotation annotated.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-annotation options.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --allow SYN syntax.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --allow SYN twice.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --allow unexpectedToken syntax.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 --allow MAC limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-depth 2 limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 --allow SYN limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-input-bytes 20 limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 --allow nodeLimit limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-nodes 5 limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 --allow MAC limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --max-steps 1 limits.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/levels/stops-fixed --warn unexpectedToken syntax.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits-shared/bundle-over.ozen --max-input-bytes 211 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits/depth-over.ozen --max-depth 2 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits/input-over.ozen --max-input-bytes 54 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits/internal-diners-over.ozen --options today | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits/internal-makeDepth-over.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits/internal-recipeParams-over.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits/nodes-over.ozen --max-nodes 3 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/limits/steps-over.ozen --max-steps 1 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/menus/serve-time-in-code.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/modules/import-star.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow NAM | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --allow SYN | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow NAM | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --kitchen home --options wheatFree --allow SYN | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow NAM | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-error-safety-broken --entry brokenLunch --options wheatFree --allow SYN | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-syntax-fixed | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-syntax-fixed --allow SYN | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/packages/dep-syntax-fixed --allow unexpectedToken | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/pipe/bad-target-list.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/pipe/bad-target-make.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/pipe/bad-target-quantity.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/pipe/nodes.ozen --max-nodes 6 | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/quantity/per-serving-misplaced.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/record/continuation-alone.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/record/continuation-block-first.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/alias-spec.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/conversion.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/heating-builtin.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/heating-forms.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/heating-own-action.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/recover-block.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/recover-line.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/reserved-words.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/toss.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-any-use.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-for.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-kitchen-options.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-link.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-macro.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-parallel.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-quote.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-requires.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-resource.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-splice.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-tool.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-uses-for.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-variant-steps.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/removed/word-where.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/silent/branch-binding.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/argument-order.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/bad-escape.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/ident-nonascii.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/member-placement.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/number-too-large.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/recover-multiple.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/reserved-word.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/unexpected-character.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/unterminated-comment.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/unterminated-string.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/syntax/utf8-invalid.ozen | * | build, and render with --entry, of a project the core cannot list (a syntax error or an input over a limit) print the check's diagnostics and exit 1; build writes no out/ (D13)
- Changed output: tests/golden/bundle/allergen-kind.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/annotation-scope.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/build-standalone.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/dep-error-bundled.ozen --allow NAM | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/dish-bundled.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/estimates-evaporation-bundled.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/estimates-properties-bundled.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/local-import-rejected.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/relative-import.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/std-module-rejected.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/std-version-bad.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/std-version-check.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/std-version-incompatible.ozen | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/limits-shared/bundle-exact.ozen --max-input-bytes 212 | * | build names a bundle's entries by their parsed modules, not by the file's name (D13)
- Changed output: tests/golden/bundle/import-two-versions | * | two modules hold a recipe soup: build checks each entry by its definition, where a name checked both (D10)
- Changed output: tests/golden/decl/action.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/alias.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/axis-shape-user.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/axis.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/dimension.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/dirt.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/enum.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/import.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/ingredient.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/kind.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/kitchen.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/local.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/menu.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/module.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/phrases.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/property.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/recipe.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/rule.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/source.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/trait.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/type.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/unit.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/vessel.ozen | * | the golden decl/package.ozen moved to decl/package/, so the range start read this folder as a package for build and render
- Changed output: tests/golden/decl/bundle.ozen | * | a bundle's entry: field that names nothing is NAM010 for every command but build, which lists every entry (D10, S72)
- Changed output: tests/golden/duplicates/bundle-header.ozen | * | a bundle's entry: field that names nothing is NAM010 for every command but build, which lists every entry (D10, S72)
- Changed output: tests/golden/decl/package package.ozen | * | the moved golden decl/package/, a package whose FILE target package.ozen names the package itself (D24)
- Changed output: tests/golden/modules/entry-debug-unknown.ozen --entry nosuch | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-many.ozen | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-menu-recipe | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-menu-recipe --entry b.lunch | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-menu-recipe --entry lunch | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-package-field.ozen | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-package-field.ozen --entry soup | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-two-modules --entry a.lunch | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-two-modules --entry b.lunch | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-two-modules --entry lunch | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/modules/entry-unknown.ozen --entry nosuch | * | a new golden of plan C's P2-1, whose spec names no entry, several or a qualified one (D10, D11)
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen | * | a recipe whose name is refused (NAM024) defines no entry, so build lists none (D13)
- Changed output: tests/golden/names/dirt-allergen-reserved.ozen --allow reservedName | * | a recipe whose name is refused (NAM024) defines no entry, so build lists none (D13)
- Changed output: tests/golden/packages/dep-allergen-kind deps/bakery/bread.ozen | * | check FILE in a package reads the package and names the file's module; a dependency's file names no entry: NAM010 (D24)
- Changed output: tests/golden/packages/dep-diag-suppressed | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-line | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-line --allow PKG | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-line --allow dependencyErrors | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-line --allow unended | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-line --deny vagueAmount | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-line --options lax | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-make | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-make --allow NAM | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-error-make --allow SAF | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-own-allow | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-own-allow --allow unended | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-saf-shown | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-shadow-std | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-shadow-std --allow NAM | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-shadow-std --allow reservedName | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-warnings-only | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: tests/golden/packages/dep-warnings-only --deny vagueAmount | * | a dependency's recipes and menus are no entries: build, render, bundle and debug entry leave them out (D10, the entries of the project's own modules)
- Changed output: renderers/test/inputs/dims.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: samples/T2 --kitchen home --options mixedUp --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: samples/T4 --entry rawKarubi | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/convert-no-args.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/duplicate-takes.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/duplicate.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/effect-form.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/effect-parameter-value.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/food-param.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/ingredient-param.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/list-param.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/out-tuple-part.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/separates-not-duplicate.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/source-takes.ozen --entry gohan | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/takes-call.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/takes-missing-variant.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/takes-not-needed.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/takes-parameter.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/takes-range.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/takes-zero.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/time-name.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/unattended-action.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/unattended-takes.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actiondef/unattended-variant.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actions/boil-cold-water.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actions/boil-no-water.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actions/composite-types.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actions/cook-rice-no-water.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/actions/freeze.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/api/diag-json-fields.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/api/entry-made-errors.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/api/local-not-listed.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/api/sarif-mapping.ozen --entry onionSalad | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/api/types-json.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/argcheck/choose-word.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/argcheck/default-once.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/argcheck/definition-member.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/argcheck/item-lists.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/argcheck/list-for-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/argcheck/sorts.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/composite.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/continues-after.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/count-param.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/default-unchecked.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/food-arithmetic.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/food-arithmetic.ozen --allow TYP | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/food-arithmetic.ozen --allow foodArithmetic | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/issue1.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/make-arg-dimension.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/mass-for-length.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/named-arg.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/pipe-arg.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-reversed-amount.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-reversed-size.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-reversed-takes.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-reversed-time.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-reversed-units.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-units-dimension.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-units-mixed.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/range-units-steps.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/recipe-default-once.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/unitless-time.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/user-dimension.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/variable-arg.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/args/volume-for-time.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-expression.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-negative.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-per-serving-unknown.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-per-serving-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-range-negative.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-range-units.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-range-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-wrong-dim.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/amount-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/composite-range.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/dimension-before-range.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/exclusive-count.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/exclusive-empty.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/exclusive-from.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/exclusive-interval.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/exclusive-upper-over.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/issue2.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/make-arg-range.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/range-units-negative-time.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-flag-dimension.ozen -s 3ml | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-flag-header-range.ozen -s 0 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-flag-invalid-amounts.ozen -s 0 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-flag-negative.ozen -s -1 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-flag-over-header.ozen -s 25 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-flag-zero.ozen -s 0 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-header-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-invalid-amounts.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-make-invalid.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-make-own-range.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-make-positional.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-make-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-menu-header.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-options-zero.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-own-range.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/servings-typed-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/size-negative.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/size-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/soak-default.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/time-negative.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bounds/time-zero.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bundle/annotation-scope.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/bundle/dish-bundled.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/cleanup/food-wash-not-dishwasher.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/cleanup/store-to-fridge.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/composite/assembly-order.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/composite/assembly-type.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/composite/convert-list.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/composite/convert-several.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/composite/leaf-without-axis-below.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/composite/trait-as-type.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/calibration-known.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/level-flag-order-allow.ozen --deny TYP --allow vagueAmount | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/level-flag-order-deny.ozen --allow vagueAmount --deny TYP | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/level-flag-order-json.ozen --deny TYP --allow vagueAmount | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/level.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/lists-json.ozen --options today --deny unended | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-bad-field.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-bad-value.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-cooks-error.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-cooks-error.ozen --options today --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-decl.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-no-bind.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-recipe-people.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-sort-diner-items.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-sort-lists.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-sort-names.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-sort-scalars.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-typed.ozen --entry gohan --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/options-untyped.ozen --entry gohan --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/severity-conflict.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/severity-flag-json.ozen --options today --warn vagueAmount | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/severity-order.ozen --options today --deny unended --deny vagueAmount | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/severity-saf-block.ozen --options lax | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/typed-options-cooks-zero.ozen --entry gohan --options today -c 0 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/config/typed-options-servings.ozen --entry gohan --options today -s 5 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/condition-on-an-unknown-name.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/if-definition.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/if-else.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/kitchen-local-name.ozen --entry gohan | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/kitchen-nested-member.ozen --entry porkGinger | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/kitchen-no-entry.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/kitchen-unwritten-field.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/kitchen-written-field.ozen --entry main --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/repeat-count.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/repeat-unknown.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/repeat-zero-body.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/skip-in-made.ozen --entry top | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/skip-make-after.ozen --entry main | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/untaken-annotation.ozen --entry main | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/untaken-argument-name.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/untaken-arity.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/untaken-default-argument.ozen --entry main | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/untaken-dimension.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/untaken-refused.ozen --entry main | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/control/untaken-sort.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/cue/attended.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/cue/state-unchanged.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/deepfry/after-simmer.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/deepfry/burner.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/deepfry/oil-consumed.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/deepfry/preheat-oil.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/deepfry/same-temp.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/defs/fields-false.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/defs/hands-builtin.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/defs/kind-follow-unit.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/defs/meta-ignored-schedule.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/defs/meta-ignored.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/defs/name-builtins.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/defs/param-angle-ok.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/annotation-scope.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/expect-suppresses.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/expect-unfulfilled.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/nested-annotations.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/precedence.ozen --deny unended | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/select-by-name-prefix-group.ozen --warn LIN --deny strict | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/severity-override.ozen --deny unended --allow vagueAmount | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/diag/unknown-diagnostic.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dim/add-mismatch.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dim/density-missing.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dim/rational-quarter.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dim/strict-group-extended.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dim/unknown-unit.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/check-codes.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/check-report.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/check-report.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/concentration-alias.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/concentration-trait.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/concentration.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/decl.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/definitions.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/liquid-false-water.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/liquid-flat.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/liquid-order.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/made-twice.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/serve-annotation.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/serve-chilled.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/serve-frozen.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/serve-held.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/serve-hold.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/serve-hold.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/serve-leaves.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/shared.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/dish/value-after-menu-step.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/duplicates/allow-lists.ozen --options both | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/duplicates/fields-kitchen --kitchen home.ozen tea.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/duplicates/not-duplicates.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicFirst | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/duplicates/read-first-diners.ozen --entry lunch --options allergicSecond | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/beat-in-shell.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/beat.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/composite-in-shell.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/crack-boiled.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/crack-dirt.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/crack-twice.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/crack.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/cut-in-shell.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/fry-in-shell.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/list-alt-mixed.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/list-bound.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/list-fail.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/list-ok.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/list-pipe.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/list-trait-fail.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/mix-in-shell.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/mix-list-in-shell.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/mixture-chicken-par.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/mixture-same-type-other-doneness.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/mixture-same-type.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/ne-match.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/egg/peel-raw.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/json-off.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/json-unused.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/line-unsourced.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/liquid-single-order.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/liquid-single.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/options-field-type.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/options-flag-wins.ozen --options other | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/options-flag-wins.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/options-off.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-deny-category.ozen --deny EST | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-deny-flag.ozen --deny unevenAddition | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-deny-options.ozen --options careful | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-direct.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-equal.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-leaves.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-no-hardness.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-no-heat.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-off.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-once.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/order-second.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/sarif.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/schedule-kept.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/schedule-lowered.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/section-inline.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/until-mixture-hull.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/until-nested.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/estimates/until-target.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/eval/fuel-short.ozen --max-steps 8 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/eval/runtime-value-in-if.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/ir/servings-changes-ir.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/kitchen/capacity-unknown-unit.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/kitchen/no-variant-left.ozen --kitchen bare | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/kitchen/recipe-arg-range.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/kitchen/requires-unmet.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/check-stops.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/level-1-human-only.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/options-file-names --options extra.ozen main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/options-names.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/options-unknown-name.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/options-unknown-name.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/provisional-assumed.ozen --entry gohan | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/retired-names.ozen --allow unusedValue --warn leftoverPart --deny lightlyCookedEgg | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/retired-names.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/small-tools-field.ozen --entry greenSalad --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/small-tools-names.ozen --entry greenSalad --kitchen listed | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/small-tools-names.ozen --entry greenSalad --kitchen none | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/stops-fixed --allow MAC cycle.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/levels/stops-fixed --allow internalLimit cycle.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits-shared/kitchen-over --max-input-bytes 115 -k kitchen.ozen soup.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-actionParams-exact.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-actionParams-over.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-actionVariants-exact.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-actionVariants-over.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-aliasDepth-exact.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-aliasDepth-over.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-containsDepth-over.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-dimensions-exact.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-dimensions-over.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-diners-over.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-unitDepth-exact.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/internal-unitDepth-over.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/steps-exact.ozen --max-steps 47 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/limits/steps-unknown-time.ozen --entry dinner --kitchen home --options today --max-steps 100 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/bound-list.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/double-use.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/exact-amount.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/joins-used-again.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/leftover-part.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-after-combine.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-alias.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-allow-double-use.ozen --options lax | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-allow-double-use.ozen --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-allow-double-use.ozen --options wheatFree --allow doubleUse | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-bound-after-use.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-item-used.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-literal-used.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/list-used-twice.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/shortage.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/store-discard-silent.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unended-ingredient.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unended-value.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-alias.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-allow.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-divided.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-expr.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-if.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-in-make-alone.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-in-make-only.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-in-make.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-ingredient.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-let.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-non-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-part.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/linear/unused-store-discard.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/menus/split-pass.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/mix/amount-sum.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/mix/mixture-hazard-allergen.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/ambiguous-unused-ok | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/duplicate-import | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/entry-menu-recipe --entry b.lunch | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/entry-two-modules --entry b.lunch | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/forward-reference.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/import-shadows-axis --entry gohan | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/name-from-path | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/options-names | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/options-names --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/prelude-implicit.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/qualified-call-state.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/qualified-call.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/qualified-type-safety.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/qualified-unit-unknown.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/modules/qualified-unit.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/arity-missing.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/arity-unknown.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/axis-param-names.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/method-call-chain.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/method-call.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/not-callable-ingredient.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/not-callable-recipe.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/value-field-param.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/names/value-field.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options bare | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options misnamed | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options misspelt --allow axisValue | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options named | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options record | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options single | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options unstated | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options vague | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-diner-allergy --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --kitchen home --options wheatFree --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry bakeryLunch --options wheatFree --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --kitchen home --options wheatFree --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry butcherLunch --options wheatFree --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --kitchen home --options wheatFree --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/packages/dep-error-safety --entry farmLunch --options wheatFree --allow SYN | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/parts/alias-hazard-any.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/parts/alias-name-in-diag.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/parts/alias-one-not-fatty.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/parts/part-on-partless.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/parts/unended-part.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/allergy-choice.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/allergy-made.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/allergy-second-allergen.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/allergy-second-item.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/allergy-shared.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/allergy-undefined-record-fields.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/allergy-unmatched.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/choice-index-per-dish.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/choice-json.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/choose-buy-amount.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/choose-servings.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/choose-zero.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/count-menu.ozen --entry dinner --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/count-option.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/count-recipe.ozen --entry gohan --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/diner-allergies-not-list.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/diner-picks-sorts.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/diner-type.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/diner-without-picks.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/diners-count-flag.ozen --entry dinner --options today -s 4 | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/even-split-servings.ozen --entry lunch | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/make-for-the-diners.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/make-unfit.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/member-after-an-error.ozen --entry bowl | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/options-servings.ozen --entry plain --options four | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/pick-kind.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/pick-undefined.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/pick-unoffered.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/picks-buy.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/picks-estimates-name.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/picks-make.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/picks-two.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/plate-count.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/plate-default-vessel.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/plated-twice.ozen --entry lunch | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/recipe-entry.ozen --entry plainRice --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/servings-equal-to-people.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/people/vessels-for-the-diners.ozen --entry lunch --options today --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/pipe/ast-rules.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/pipe/ast.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/quantity/ingredient-dimension.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/quantity/servings-unknown.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/quantity/undetermined-amount.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/quantity/undetermined-once.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/quantity/undetermined-size.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/buy-inline.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/continuation-menu.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/cue-added-steps.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/cue-not-marked.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/default-every-dimension.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/default-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/marks-wrong-place.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/none-default-package | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/origin-plate.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/plate-supplied.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/position-nested-blocks.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/position-plate-coverage.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/position-plate.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/unstated-place-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/unstated-place-tool.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/unstated-servings-per.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/unstated-unused.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/record/until-unstated.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/removed/options-string.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/removed/retired-select.ozen --allow parallelConsume --warn quotePlacement --deny whereUnsatisfied --warn untilTime | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/result/label-kept.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/result/nested-make.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/result/tuple-count.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allergen-angle.ozen --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allergen-in-portion.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allergen-kind-known.ozen --options allergic | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allergen-kind-named.ozen --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allergen-kind-trait-parent.ozen --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allergen-paren.ozen --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allergen-two.ozen --options both | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/allow-saf-stays-error.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/cli-allow-saf.ozen | debug.ast | the golden has two args lines where it had one (D7), so its lines are one lower
- Changed output: tests/golden/safety/cli-allow-saf.ozen --allow SAF | * | its one run with --allow SAF --warn SAF, which D7 refuses as the same diagnostic given to two flags, became two runs, one per flag, so its lines are one lower; render of its error result prints what check --entry prints (D15)
- Changed output: tests/golden/safety/cli-allow-saf.ozen --warn SAF | * | its one run with --allow SAF --warn SAF, which D7 refuses as the same diagnostic given to two flags, became two runs, one per flag, so its lines are one lower; render of its error result prints what check --entry prints (D15)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow TYP | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options bare --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-fields.ozen --options misnamed --allow unknownArgument | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockAllow main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockExpect main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options blockWarn main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldAllow main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldExpect main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options fieldWarn main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemAllow main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemExpect main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options itemWarn main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options lax.ozen main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options laxAllow main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options laxWarn main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow TYP main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow axisValue main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --allow hush main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options today --warn axisValue main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-kept --options today main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-options-type.ozen --options flat --allow axisValue --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-options-type.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-options-type.ozen --options today --allow axisValue | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-other-enum.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options misnamed --allow unknownArgument | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options plain | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-record.ozen --options typo --allow axisValue | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options hostVague --allow axisValue | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow TYP | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options unstated --allow unstatedPlace | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-allergy-vague.ozen --options vague --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options counted --allow TYP | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options named --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/diner-list-bad-item.ozen --options single --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/joins-allergen.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/joins-raw.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/list-raw.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchGreens --options wheatFree --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchMade --options wheatFree --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/make-list-allergen.ozen --entry lunchTyped --options wheatFree --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/min-doneness-mixture.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options given.ozen --allow unknownArgument main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options known main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options misnamed --allow unknownArgument main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options misnamed main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow NAM --allow SAF main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options misspelt --allow unknownArgument main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options misspelt main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/options-diners-typo --options typed --allow unknownArgument main.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchList --options wheatFree --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/plate-list-allergen.ozen --entry lunchTuple --options wheatFree --allow type | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/plate-raw-buy.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/undercooked-pork.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry bothMisspelt --allow NAM | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry breadLunch --options wheatFree --allow undefined | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry nestedStir --allow undefined | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-alias.ozen --entry stirFry --allow undefined | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry dirtMisspelt --allow undefined | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry dirtNotDirt --allow declarationKind | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry fieldMisspelt --allow unknownField | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry fieldTwice --allow duplicateArgument | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry leavesMisspelt --allow unknownField | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/safety/unknown-fields.ozen --entry valueMisspelt --allow axisValue | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/samepot/bowl-continue.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/samepot/same-vessel-fail.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/calibration.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/capacity-impossible.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/hardness-order-warn.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/heat-model.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/heat-thickness-by-cut.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/objective-order.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/oven-range-one-unit.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/person-attributes.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/prefer-fewer-tools.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/prefer-fewer-washes.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/prefer-less-waiting.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/prefer-steady-pace.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-arg-temp.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-backward.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-basic.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-cooled.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-hotter-backward.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-hotter.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-ir.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-json.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-lookahead.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-max-temp-equal.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-max-temp-mixed.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-max-temp.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-no-max-temp.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-no-preheat-time.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-occupies.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-reuse-backward.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-reuse.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-same-temp.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-short-prep.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/preheat-unattended.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/priority-longest-path.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/property-defaults.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/property-override.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/range-duration-upper.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/store-discard-in-schedule.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/unknown-time-certain.ozen --entry dinner --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/variant-tie-order.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/sched/veg-before-meat.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/fridge-capacity-when-written.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-backward.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-basic.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-ir.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-json.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-kakiage.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-on-alias.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-range.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/serve/use-within-two-consumers.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/allergy-plain.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/assemble-raw.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/builtin-args.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/choose-plate.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/convert-allergen.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/default-dim.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/default-enum.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/definition-as-value.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/duration-name.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/effect-axis.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/effect-form.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/effect-value.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/enum-other.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/enum-quantity.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/food-for-time.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/if-enum.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/if-unknown.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/lettuce-fry.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/level-diners.ozen --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/list-non-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/local-unchecked.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/make-args.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/make-inner.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/menu-no-serve.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/mixture-shell.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/people-mismatch.ozen --entry dinner --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/picks-undefined.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/picks-unmatched.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/plate-no-vessel.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/plate-word.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/positional-swap.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/quantity-for-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/record-as-value.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/repeat-kitchen-typo.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/result-tuple.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/serve-after.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/servings-mismatch.ozen --entry lunch --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/string-for-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/tuple-fewer.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/silent/vessels-with-diners.ozen --entry dinner --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/definitions-first --entry gohan | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/entry-only.ozen --entry gohan | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/made-lints-entry.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/made-lints-every-make.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/made-lints-no-entry.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/make-entry-only.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/make-fix.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/make-no-result-value.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/make-trail-json.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/make-trail-sarif.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/stages/no-entry-all.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/blend-after-pureed.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/coated-twice.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/cut-coarser.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/cut-finer.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/lacks-effect.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/lacks-requirement.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/level-compare.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/ordered-ge.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/ordered-no-regress.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/peel-missing.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/prep-set-args.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/user-axis.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/state/whipped-alias.ozen --options milkFree | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/typeargs/coated-food.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/typeargs/compare-enum.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/typeargs/effect-compare.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/typeargs/requirement-args.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/typeargs/value-arg-alias.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/typeargs/value-arg-definition.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/typeargs/value-arg-dimension.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/axis-not-declared.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/food-data-later.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/food-first-below.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/level-axis.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/list-time.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/missing-time.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/mix-until.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/not-later.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/other-operator.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/same-value.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/unordered-axis.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/until/value-only.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/boiled-water-flat.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/count-short.ozen --kitchen home | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/frozen-liquid.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/liquid-vessel-order.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/missing-own-vessel.ozen --entry don | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/missing-plate-empty.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/missing-plate-item-in-error.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/missing-shared-without-on.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/missing-vessel-of-an-alternative.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/missing-vessel-of-the-second-dish.ozen --entry dinner | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/vessels/shared-leftover.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/wash/allergen-not-relaxed.ozen | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/wash/compat-rules.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)
- Changed output: tests/golden/wash/hazard-not-relaxed.ozen --kitchen home --options today | render | render of an entry whose result has an error prints what check --entry prints for it on standard output and does not start node, where it passed the result to the renderer (D15)

---

## 10. Risks

- **R1. Plans B1 and B2 move the lines**: the entry code of `core/src/resolve.c` and the readers of `set.entry` may
  move or change before the range start (B2 edits `resolve.c:679`); P0-1 takes the lines again (§3.1), and P2-1 reads
  the code as it is then.
- **R2. A script that relied on a lenient flag**: a user's script that gives `--emit schedule` with text, `--format
  json` to `build`, or a flag twice stops with exit 2. The changes reach users only in `0.10.0` (D2), whose release
  notes can name them; no input of the repository does any of them but the two text emit paths of the comparison,
  which D9 removes.
- **R3. The listing of a damaged project**: a file whose parse stops early loses the entries after the error, so
  `build` of a project with a syntax error no longer writes the other entries' results (D13). Every one of them was
  that syntax error's result already; the cost is the missing `out/` folders, named in §9's `build` lines.
- **R4. The bindings see a new error**: an app that passed an `entry` that names nothing got an empty `ok` result and
  now gets `NAM010` (S28). The wasm and platform jobs run the bindings' inputs, all of which name an existing entry
  (`bindings/inputs.txt`); the change is the intended one.
- **R5. The render lane doubles a run**: `G-API-FORMATS` gains one `render` per error input; the inputs are those the
  goal already runs, and the renderer is not started for them (S44), so the cost is a check each.
- **R6. A cell of §4.6 is wrong**: a flag a command reads through a path not seen in §3 would be refused; P3-2 reads
  each cell and runs a case, and `G-CE-SAME` would show a refused `as-written:` line of an input that uses it.
- **R8. The comparison drops flags**: D21 makes the tools drop, per path, the flags the registry says the path's
  command does not read; a wrong cell of §4.6 would then hide a flag from a path that does read it, on both builds.
  P3-2 confirms each cell (§3.1), and `G-CE-SAME` runs the same argv on both builds, so the drop cannot itself make a
  difference appear or vanish between them.
- **R7. Red-first for the CLI cases**: until plan A's `--only` (its D21) is on `main`, `scripts/check-red-first.sh`
  counts every new CLI case as red, and until D22's table kind exists it does not see a line of `flag-cases.tsv`;
  P0-1 confirms plan A's change, and P1-1 comes before the first case of the plan (and adds `--only` itself only if
  plan A's is missing).
