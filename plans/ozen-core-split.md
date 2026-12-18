# The core split: the check in files and parts of its own, with no output changed (plan D)

- Written: 2026-12-17
- Source: plan D of the owner's eighth revision of the structure review, decided on 2026-12-17 (its questions Q1
  to Q14, all as recommended): the criteria U3 (one fact in one place) and the layers (check, analysis, schedule,
  output, driver), applied to the core's code without changing what it does. Facts of the review outside the
  repository are cited as "findings" by their identifiers (I8-8, I8-10 to I8-14 for the implementation; L12 and L13
  for the language's list); probes written for this plan are cited as "probe `cs/NAME`", kept in a scratch folder,
  not in the repository.
- Repository: `atsuki-seo/Ozen`, on `main`. The plan runs after plan C (`plans/ozen-cli-entries.md`) and before
  plans E (`plans/ozen-one-judgment.md`) and F (`plans/ozen-estimates-boundary.md`), in the chain A, G, B1, B2,
  `0.9.0`, C, D, E, F, `0.10.0` (Q8, Q14). E and F are written against this plan's files and parts (§4.3, §4.4).
- Rules: `.rulesync/rules/overview.md` (language, layers, "every new check runs at a gate", plans, publishing),
  `docs/gates.md` (goals, tiers, the comparison of outputs, the layers of the core), `core/README.md` (the layers).
  The method is pstack's Refactoring playbook: pin the behaviour first, subtract before adding, move every caller
  and delete the old path in the same wave, and prove the outputs equal on the real artifact. The standing goals of
  the earlier plans are prerequisites and are not redefined here.

## 0. How to read this plan

- This plan changes no output. Every output of the goldens, the samples and the renderer's inputs is the same at
  `HEAD` as at the range start, with no line allowed to differ (`G-CS-SAME`: `0 differ, 0 allowed`); §9 holds no
  `- Changed output:` line. A difference found on the way is either undone or, when it is a fault the split
  reveals, named in §1's "Out of scope" for plan E, and the step that would make it stays as it is.
- It has four parts, ordered by what they depend on (D4). **Pins and subtraction** (Phase 1): the characterization
  goldens for what Phase 4 touches, the functions that need not be extern made static, and `core/src` no longer a
  public include folder (L12). **The files** (Phase 2): `core/src/sema.c` (9,686 lines at the range start) is moved,
  function by function and without a change of body, into the files of §4.3 (I8-13), and the tools that named `sema.c`
  follow. **The state** (Phase 3): `struct sema` (115 members) becomes the parts of §4.4, one per layer and concern;
  the notes one function leaves in it for another become arguments; `run.c` calls the stages in the layers' order as
  far as the outputs allow (I8-14); the longest functions are cut into named stages; and the layer check learns the
  parts (the standing gate). **Strings to structure** (Phase 4): the scheduler's identities of a step built from
  printed text become keys of values (I8-10), the field names written by hand come from the field tables (I8-11), and
  the duplicated JSON and decimal writers become one each (I8-12). Phase 5 measures (L13), audits and ends.
- Each task ends in a command whose result decides it. The goals `G-CS-*` (§5) check only what the plan reaches;
  they run by hand and leave with this file. A rule that outlives the plan is a row of `ci/goals.tsv` (§5.1): the
  layer check over the parts (`G-CORE-LAYERS`), the field names (`G-CORE-FIELD-NAMES`), the one writer
  (`G-CORE-WRITERS`) and the include folders (`G-CORE-INCLUDES`).
- The independent audit of the draft (37 findings, all taken or answered; §5.3, end) found that the analysis and the
  schedule already write the check's state (D21's scope, S52), that the notes' lifetimes cross nested blocks (P3-2's
  harness), that the timed recipe had left the path that succeeds (§5's generator), and that several goals could pass
  without checking (`G-CS-MOVE`'s declarations and renames, `G-CS-ORDER`'s helpers, `G-CS-SHAPE`'s `g`, the lints'
  false findings on keywords, fraction digits and the existing `-Icore/src` of `nofloat`).
- Every decision of §2 is `[decided]`. The six that only the owner's preference settled (D7, D9, D12, D14, D16,
  D20) were decided by the owner on 2026-12-17, as recommended, with the alternative and the reason kept; the others
  carry the rule or fact that settles them. P0-1 checks the six again against the facts at the range start.
- A mutation check is kept as a self-test case, or as one line of the commit message when it breaks the
  implementation. §9 holds only the range start, the phase gates and the end.
- Words: a **move commit** changes where functions are, not what they do: every function of its parent is in the
  commit with the same body once the renames of D8 are applied (`G-CS-MOVE`); a **part** is a member of `struct
  sema` whose type groups the state of one layer and concern (§4.4); a **note** is a member that one function sets
  for another function of the same call to read and that is reset before the next call (D10); a **pin** is a golden
  added to hold an output the existing goldens do not reach, green at its parent by design.

---

## 1. Goal and scope

**Goal.** A person or an agent that opens the core's check finds each concern in a file of its own and each layer's
state in a part of its own, and the compiler refuses a file that reaches into a layer to its right. Nothing a user
sees changes: the same input gives the same bytes on every path the comparison runs. The places where a later stage
rebuilt the identity of a step from printed text, where a field's name was copied by hand, and where two writers did
one job are gone, so plans E and F change one place where they would have changed two.

### In scope

- **Splitting `sema.c`** (I8-13): the files of §4.3, moved without a change of body (D8), with the tools and lists
  that name `sema.c` (D6).
- **The parts of `struct sema`** (I8-13): §4.4's parts, the right layers' parts opaque to the left (D9); the notes
  become arguments (D10); the longest functions cut into stages (D11).
- **The order of `run.c`** (I8-14): check, analysis, schedule, output, as far as the comparison stays at 0 (D13);
  the narration of the steps (D14).
- **Keys of values** (I8-10): the identity of a cut (`core/src/plan.c:324`), the burner of a heated step (`:747`) and
  the food of a wash mark (`core/src/sema.c:3582`) (D15).
- **Field names from the tables** (I8-11) (D16).
- **One writer** (I8-12, the part that changes no output): the JSON name writers and the decimal writers (D17).
- **`core/src` not public** (L12) (D18).
- **The definition checks' two paths** (I8-8, the part that changes no output) (D19).
- **The cost of the check** (L13): measured before and after, and kept (D20).
- **The gate** (R8.6): `scripts/check-layers.py` over the parts, a standing lint (D21); a cap on a file's size (D12).

### Out of scope (why)

- **Anything that changes an output**: plan E (`plans/ozen-one-judgment.md`) merges the two definition checkers'
  judgments (I8-8, I8-2, I8-7), the people of a dish (I8-3), the built-ins' typing (I8-6), the limits (I8-9) and the
  liquids' temperature (L8). This plan moves their code into the files of §4.3 and leaves their behaviour.
- **The four string writers that escape differently**: `ozni_buf_json` (`core/src/buf.c:63`) writes a control
  character as `\u00XX`, `ozni_buf_quoted` (`buf.c:48`) escapes only `"`, `\` and a line break, `jstr`
  (`core/src/defs.c:16`) writes `\n` and `\t` as two-character escapes, and `put_json_str` (`core/src/plan_out.c:28`)
  escapes nothing. Making them one changes the output of a text that holds such a character (U2), so it is plan E's;
  this plan merges only the writers that print the same bytes (D17).
- **The limits a structured key would lift**: the cut key's 512 bytes, the wash key's 256 bytes and the dirt mark's
  256 bytes (§3) are kept as conditions of the new keys (D15); removing them is I8-9, plan E (the dirt mark's, I8-1,
  is plan B2's and may be gone at the range start).
- **The estimates' requests and results** (I8-4: the check builds seven kinds of request and chooses the model, and
  the estimates write their times into the IR and the record): plan F. This plan moves the request queue into the
  part `asks` (§4.4), changes nothing it holds, and lists the estimates' writes into the check's parts in §4.9.
- **The bindings, the CLI's own code, the renderer, the std, the estimates' data and the documents for users**: no
  file of `bindings/`, `renderers/`, `stdlib/`, `estimates/`, `phrases/`, `reference/`, `schemas/` or `spec/`
  changes; of `cli/`, only `cli/src/main.c`'s `#include` lines and `cli/CMakeLists.txt` (D18).
- **A version or a release**: D2.
- **Unit tests for `sema`, `state`, `ledger`, `plan` and `estimate`** (I8-15): the split makes them possible; writing
  them is not part of a plan that changes no behaviour, and the goldens are the pin (D6).

---

## 2. Decisions

### D1. Where to work, commits and pushing [decided]

- **Decision:** on `main`, as `.rulesync/rules/overview.md` says. Each phase ends with a gate that runs
  `scripts/goals.sh --push-local`, `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads the CI runs of the push
  before the next phase; the first gate is the push of the start (P0-2). Every commit passes the pre-commit lint
  (`scripts/goals.sh --lint`), so a commit that adds a file adds its line of `scripts/layers.txt`, and a commit that
  moves a function updates the lists that name its file. Commits are cut by the playbook's order: a subtraction
  commit, then the move commits, then the reshape, then the cleanup. A pin (a golden green at its parent by design) is
  a commit of its own, named in `scripts/red-first-exceptions.txt` with the sentence "why it cannot fail first" in the
  form plan A leaves (Q11): "a characterization pin of a plan that changes no output holds at its parent". A
  self-test case of a new rule fails at its parent (`G-REPO-RED-FIRST`). (Settled by the repository's rules and
  plans 7, 8 and C.) (Confirmed at P0-1, 2026-12-18: the form plan A leaves is `SHA cannot fail first because
  REASON` (§3), so a pin's line is `SHA cannot fail first because a characterization pin of a plan that changes no
  output holds at its parent`, with the pin commit's full SHA, and it is written in the commit after the pin, since
  the line must name a commit of `HEAD`'s history.)

### D2. Version and release [decided]

- **Decision:** no version changes: `VERSION`, `stdlib/package.ozen` and `estimates/package.ozen` stay as plan C leaves
  them (the estimates at `0.5.0`, which plan G sets and `0.9.0` carries), and `G-CS-SURFACE` holds them. (Settled by
  R8.6, whose row for plan D keeps the version, Q7: `0.10.0` at the end of F, with the estimates `0.6.0`, and the
  owner's decision X1 of 2026-12-17 on the estimates' versions.)

### D3. Goal prefix, range start, the comparison and the form of the goals [decided]

- **Decision:** the goals are `G-CS-*`; the range start is the `HEAD` of `origin/main` just before the commit that
  starts this plan, recorded in §9. `G-CS-SAME` compares the range start's build on the inputs of a worktree of the
  range start with `HEAD`'s build on `HEAD`'s inputs, over `tests/golden`, `samples` and `renderers/test/inputs`
  (`scripts/compare-outputs.py --base-inputs`) with no `--changed` file: it passes only at `0 differ, 0 allowed, 0
  stale`. A pin added by the plan is an input the range start's build runs too, and gives the same output. The plan's
  goals run by hand at the tasks and the phase gates; the new lints are rows of `ci/goals.tsv` with the gate
  `plan:plans/ozen-core-split.md` from the task that writes them and the gate `lint` once every row holds. If plan A has
  made the comparison, the time or the public paths standing goals by the range start, P0-1 replaces `G-CS-SAME`'s,
  `G-CS-TIME`'s or `G-CS-PUBLIC`'s block with the standing goal's command and records it in §9. (Settled by the
  overview's Plans, the brief's done condition (no difference and no allowed line), and the form of plans 7, 8 and C.)
- Re-decided at P0-1 (2026-12-18): plan A left `G-CORE-SPEED` and `G-REPO-PUBLIC` (§3), so `G-CS-TIME` is
  `scripts/goals.sh --local G-CORE-SPEED` and `G-CS-PUBLIC` is `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh
  G-REPO-PUBLIC`, as plan C did (S8, S9, §5); A left no standing comparison, so `G-CS-SAME` keeps its block, whose
  summary line now ends `, 0.0% allowed`. The new lints are rows of `ci/goals.tsv` with the gate `lint` from the task
  that writes them, named `G-CORE-*` from the start: `scripts/check-gates.py lists` wants a goal of a plan gate to
  carry the plan's prefix (`G-CS-`), which would mean a rename at the end, and each of these lints holds when its
  task ends (its done condition), so no row of this plan has a `plan:` gate (S51 and D22 hold from the start).
  Reason: one rule for time and for public paths, the standing goals', and no row renamed for a gate it does not
  need; the alternative, `G-CS-*` rows at the plan gate renamed `G-CORE-*` at P5-4, is what plan C did for a lint
  that did not hold until its last phase.

### D4. Order of the stages [decided]

- **Decision:** pins, subtraction and the include folders (Phase 1: D6, D7, D18) → the files (Phase 2: D8, D19) → the
  state (Phase 3: D9, D10, D11, D13, D21) → strings to structure (Phase 4: D14 to D17) → measure, audit and end (Phase
  5: D12, D20, D22). (D20's third command moved to Phase 1 at P0-1, D20.) (Settled by the overview's rule "order the
  work by what it depends on" and the playbook: the pins come before any structure moves; the subtraction comes before
  the moves, so dead code is not moved; the files come before the parts because a move commit can be checked function
  by function (`G-CS-MOVE`) only while the bodies are unchanged, and the parts then change bodies file by file; the
  layer check over the parts comes with the parts, since a commit with parts and without the rule would pass the lint
  unseen; Phase 4 edits the bodies of the files Phase 2 made and the parts Phase 3 made.)

### D5. What plan D does and leaves [decided]

- **Decision:** the plan does the items of §1's "In scope" and nothing that changes an output. When a step of a task
  would change an output that a comparison input reaches, the step is not taken: the task keeps the range start's
  behaviour, and §4.9 names the step for plan E with the input that shows the difference. (Settled by R8.6: plan D
  changes no behaviour and plan E does, and the playbook: "If the cleanup reveals a missing feature or a real bug, split
  it out and ship the structural change first against the pinned contract.")

### D6. The pins [decided]

- **Decision:** the behaviour is pinned by: `G-CS-SAME` (every path of `scripts/compare-outputs.py` on the goldens,
  the samples and the renderer's inputs, 0 allowed); the standing goals that run the built command
  (`G-CORE-GOLDEN`, `G-CORE-UNIT`, `G-CLI-TESTS`, `G-API-FORMATS`, `G-API-EMIT-SAME`, `G-CORE-OOM`, the
  `determinism` job, and the `wasm` and platform jobs in CI); `G-CS-SAME` once more with `CC=clang` at the gates of
  Phases 3 and 5, so that a read of memory a note struct left unset (D10) shows on a second compiler; `G-CS-MOVE` on
  every move commit; harnesses that compute the old and the new form side by side and stop on a disagreement, for the
  notes (P3-2) and the keys (P4-1); and new pins written before Phase 4 for the outputs Phase 4 touches that no
  golden reaches (§4.1: the two sides of the cut key's 512 bytes and of the wash key's 256 bytes). No existing test
  file changes (`G-CS-SURFACE`): an expected output that had to change would be an output that changed, and a
  changed signature of an `ozni_` function the unit tests call would not build. (Settled by the playbook's step 1,
  "Type check and lint are not a pin", and R8.6's "no difference, nothing allowed".)

### D7. The comparison beyond the repository's inputs [decided]

- **Decision:** at each phase gate from Phase 2 on, `G-CS-MUTANTS` runs the comparison of `G-CS-SAME` over the
  mutants that plan B2's safety sweep (`G-CORE-SAFETY-SWEEP`) makes from the goldens, written to a scratch folder,
  and passes at `0 differ, 0 allowed`; P0-1 writes its block from the sweep tool's interface at the range start
  (§3.1). (Decided by the owner, as recommended, 2026-12-17; reason: the goldens hold the forms their authors thought
  of; the findings' sweep made 2,678 mutants of which 729 changed a safety judgment, so the mutants reach error paths
  and orders of diagnostics that the goldens do not, and the files and parts of Phases 2 and 3 rewire exactly those
  paths; the alternative, the goldens, the samples and the renderer's inputs only, is what plans 7, 8 and C compared
  and costs nothing more, but a fault on a path no golden reaches would be found later, by B2's sweep in CI only when
  it changes a safety judgment.)
- At P0-1 (2026-12-18): the sweep tool takes `--ozen BUILD` and makes its mutants in a temporary folder that it
  deletes, with no option to write them (§3); `G-CS-MUTANTS`' block (§5) loads `HEAD`'s `scripts/safety-sweep.py` as
  a module and writes the same mutants (6,132 of 539 cases at the range start, the count the sweep prints) as
  packages of a scratch folder that both builds run, which takes about 5 minutes; the sweep tool does not change.
  The decision holds.
- **Tasks it changes:** P0-1 (the block), every phase gate from P2-4.

### D8. The files of the check [decided]

- **Decision:** `core/src/sema.c` is split into the files of §4.3: `sema.c` keeps the helpers every file of the check
  uses, and `units.c`, `food.c`, `ir_record.c`, `allergen.c`, `config.c`, `require.c`, `call.c`, `eval.c`, `serve.c`,
  `dish.c`, `record.c`, `decl.c` and `entry.c` are new; the tracking of values moves into the existing `ledger.c`. Every
  new file is of the layer `check`. The declarations stay in `core/src/sema_int.h`, grouped by file under one comment
  line each, as the declarations of `state.c` and `ledger.c` are today (there is no `state.h` or `ledger.h`). A function
  that moves keeps its body; a `static` function that becomes used by another file is renamed with the prefix
  `ozni_sema_` (`core/tests/check-symbols.sh` refuses an exported symbol without `ozni_`), and every caller is renamed
  in the same commit, with no alias left. Where that name is taken (`ozni_sema_enum_has` wraps the `static enum_has` at
  `sema.c:4165`–`:4169`), the one-caller wrapper is collapsed first (P1-2), or the move takes another name and its
  commit message has a line `Renamed: OLD -> NEW`, which `G-CS-MOVE` reads. A `static` name defined in two files at the
  range start (`bind`, `compare`, `enter`, `lowest_doneness`, `report_cycle`, `reversed_in`, `type_field`, `word`) keeps
  its file's copy apart: `G-CS-MOVE` compares both sides with the prefix `ozni_sema_` removed from the renamed names.
  The functions move in move commits only (`G-CS-MOVE`); the exact function-to-file table is made by P2-2 from the range
  start's functions and §4.3's rule of each file, and written in §4.3. (Settled by R8.6's split of `sema.c` into 14
  files, the findings' map of the split, and the repository's conventions: short lower-case file names of one concern,
  `state.c` and `ledger.c` declared in `sema_int.h`, the `ozni_` prefix.)

### D9. The shape of the parts [decided]

- **Decision:** `struct sema` holds `pr`, `c` and the parts of §4.4 and nothing else. The parts of the check layer
  (`eval`, `unitset`, `config`, `irb`, `recs`, `asks`, `plates`, `washing`, `narration`) are members by value whose
  types are defined in `core/src/sema_int.h`. The parts of the layers to its right are pointers to types the check
  does not define: `settled` (`struct sema_estimates *`, defined in `core/src/estimate.h`, analysis), `sched` (`struct
  sema_sched *`, defined in `core/src/plan.h`, schedule) and `outputs` (`struct sema_outputs *`, defined in
  `core/src/run.c`, driver). A check file that reads a member of `settled`, `sched` or `outputs` does not compile,
  since `sema_int.h` declares those types and does not define them; the output functions take the buffer they write
  as an argument instead of reading `s->out`. (Decided by the owner, as recommended, 2026-12-17; reason: the
  compiler then enforces what the layer check reads from the text today (the `ask` rule over `s->steps`,
  `s->requires`, `s->ir_print`, `s->schedule`, `s->record_print` and `s->ir_keep`, `scripts/check-layers.py:23`),
  the change is one type per part and one prefix per member access, and plans E and F can name a part where they
  would name a member.)
- **Alternative:** every part by value in `sema_int.h`, and the layer check alone refuses a file that names a part of
  a layer to its right. Fewer pointers, but the rule is a text scan only, which `core/README.md` says misses a part
  passed as an argument.
- **Alternative:** no `struct sema` across the layers: each layer's functions take only their parts as arguments
  (`plan.c` takes `const sema_ir *` and `sema_sched *`, not `sema *`). The strongest separation, but every one of
  about 400 functions of the check changes its signature in the same wave, and the move check of Phase 2 cannot
  follow it.
- **Tasks it changes:** P3-1, P3-3.

### D10. The notes become arguments [decided]

- **Decision:** the 18 members of `struct sema` that one function sets for another function of the same call to read
  (§4.4's last row: the `until:` notes `attend`, `until_unknown`, `until_pending`, `until_request`, `until_axis`,
  `until_value`, `until_text`, `until_food` and `time_unstated`, which `core/src/state.c:1256`–`:1328` sets and
  `call_action` reads and resets at `core/src/sema.c:4933`–`:5020`; the vessel notes `vessel_file`, `vessel_node`,
  `vessel_note` and `vessel_ok`, set by the block at `:6330`–`:6346` and read by `call_action` at `:4973`–`:4976`; the
  alternative notes `alt_assigned` and `alt_diners`, set at `:8206`–`:8209` and read by `eval_make` at
  `:7627`–`:7630`; and the requirement notes `volume_bound`, `volume_missing` and `req_missing`, `:3418`–`:3475`,
  `:3922`–`:3923` and `:5522`–`:5525`; the range start's lines, P0-1) leave the struct. Each group becomes a struct of
  its own passed by pointer (`until_note`, `vessel_hint`, `alt_note`, `need_note`, §4.4; no member of `core/src` has
  these names) from the function that makes it to those that read it, and is reset where the range start reset the
  members. `hold_seq` stays: it counts across calls. The notes' lifetimes cross nested calls: `eval_make` calls
  `ozni_sema_eval_block` (`sema.c:7836`), whose end clears `vessel_node` and `vessel_note` (`:6345`–`:6346`), so a
  `stir` after a `make` in a statement marked `@sameVessel` reads the cleared note; the argument form keeps that, and
  P3-2's harness (the members and the arguments computed side by side, stopping on a disagreement) shows it on every
  comparison input. (Settled by the brief's scope, which makes the hidden passing between functions (`until_*`,
  `alt_*`, `vessel_*`) arguments, and D5.)

### D11. Long functions [decided]

- **Decision:** no function of `core/src` is longer than 250 lines at the end of the plan, measured as
  `scripts/check-layers.py`'s function pattern measures a body (§3: eight functions are longer than 200 lines at
  writing, from `schedule_steps`, 589 lines, to `cleanup` of `sched.c`, 206 lines; the six over 250 are cut). A long
  function is cut into stages named for what they do, each a `static` function of the same file taking the state it
  needs as arguments, so the long function reads as the list of its stages. A cut that the comparison shows to change an
  output is not made (D5). (Settled by the brief's scope, which cuts the long functions as far as no output changes,
  with 250 as the line that holds the two functions it names and the four others that pass it.)

### D12. A cap on a file's size [decided]

- **Decision:** a standing lint `G-CORE-SIZE` (`scripts/rules_core.py size`, gate `lint`) refuses a `.c` file
  of `core/src` or `cli/src` longer than 2,500 lines, with no list of exceptions, and prints the longest file and the
  longest function. (Decided by the owner, as recommended, 2026-12-17; reason: the split is undone a function at a
  time, and a cap that names the file on the day it passes is cheaper than a second split; 2,500 holds every file
  after the split (§3: `parse.c` has 2,461 lines, `resolve.c` 2,105, `state.c` 2,048, and §4.3's largest new file
  about 1,300), so the lint is green on its first day; the alternative, no cap, with `G-CORE-LAYERS` printing the
  longest file in its last line, followed Q10's spirit of no budget of lines but leaves the size to review.)
- Checked at P0-1 (2026-12-18): the longest files are `parse.c` 2,461 lines, `resolve.c` 2,286 (plan C added the
  entry API) and `state.c` 2,085, and §4.3's largest new file is `eval.c`, about 1,410 lines, so the lint is still
  green on its first day; `parse.c` has 39 lines of room. The decision holds.
- **Tasks it changes:** P5-1.

### D13. The order of `run.c` [decided]

- **Decision:** `eval_entry` (`core/src/run.c:37`–`:166`) becomes a list of calls in the layers' order: the check of the
  entry (its start, its body, its end: the plate, the entry's wrap, the plating and the assumptions), the estimates
  once, the schedule, then the outputs asked for. Its direct writes into the check's state (the 20 tables and counters
  reset at `:41`–`:83`) become one function of the check, `ozni_sema_begin_entry`, and the narration's reset one
  function `ozni_sema_end_entry`; the tables `ozni_sema_std` and `ozni_sema_run` set up (`run.c:168`–`:240`, about 25
  writes `s.NAME = …`) become `ozni_sema_init`, a function of the check. The entry's heading (`recipe NAME`,
  `:57`–`:62`) is an output written to the driver's buffer before any check; it moves to the outputs' stage, just before
  the requirements, which keeps the bytes, since no check writes that buffer (the narration has its own) and an
  allocation that fails discards the buffer (`check.c`'s `if (!steps || c.oom)`). A call that cannot move without a
  difference in `G-CS-SAME` (for example the second `settle_estimates`, `:155`, if the requests the wrap adds at `:147`
  change an estimate) stays where it is, and §4.9 names it for plan E with the input that shows it. The layer check
  gains a rule for the driver's order only if every call moved (P3-4 decides it by the result; the rule is then a row of
  D21's self-tests). (Settled by the brief's scope, one order as far as no output changes, and D5.)

### D14. The narration of the steps [decided]

- Measured at writing (probe `cs/narration`): a build whose `narrating()` (`core/src/sema.c:78`) returns false
  takes 0.0268 s against 0.0272 s for `check` of a recipe of 40 chains in one pot, 0.0689 s against 0.0678 s for 80
  chains in two pots of 40 (both exit 0; §5's generator), and 0.0117 s against 0.0120 s for
  `tests/golden/menus/output-contains.ozen` (best of 5): the narration's cost is within the timings' noise, at most
  2.5 % of a check.
- **Decision:** keep building the narration on every check, in the check's part `narration` (an `ozni_buf`),
  and leave its printing to the driver as today; the cost is measured, and the check still does not read which
  outputs were asked for. (Decided by the owner, as recommended, 2026-12-17; reason: the waste the findings name
  (I8-14) is within the noise of the timings, and either other form either reads the request under another name (a
  buffer given only when `--emit steps` is asked: the second blind spot of `core/README.md`'s layer check) or
  rewrites the narration's 7 writers as records and a printer; the alternative, rows of values in the check's part
  printed by the output layer when asked, takes the text out of the check (the third blind spot of the layer check)
  at the cost of a printer that must give the same bytes for every golden's `debug steps` and `--emit steps`.)
- Checked at P0-1 (2026-12-18; a scratch build of the range start with `narrating()` returning false, against the
  same build unchanged, `scripts/build-plain.sh`, best of 5, twice): 0.0355 s against 0.0354 s for 40 chains in one
  pot, 0.0696 s against 0.0696 s for 80 chains in two pots of 40, and 0.0121 s against 0.0124 s for
  `output-contains`: the narration's cost is still within the noise. The decision holds.
- **Tasks it changes:** P4-4.

### D15. Keys of values [decided]

- **Decision:** the scheduler's three identities read values, not printed text:
  - the identity of a cut (`cut_key`, `core/src/plan.c:324`–`:357`: the label and the IR node's text without its
    `%N` references and its output, interned) becomes a key made of the node's label, its action and its arguments as
    the IR holds them (`ir_args`, `ir_meta`), compared as values; a node whose range start text key would hold 512
    bytes or more gets no key, as `:357` gives today (`len < sizeof buf`: 511 bytes keep a key, 512 do not; D5;
    lifting it is I8-9, plan E);
  - the burner of a heated step (`memcmp(mode.p, "stovetop>", 9)`, `:747`) is decided by the requirement's mode
    argument compared with a new language item `stovetop` (`core/src/lang_items.def`);
  - the food of a wash mark (`food_key`, `core/src/sema.c:3582`–`:3596`: `TYPE/STATE` interned, falling back to the
    type alone when the type's length plus the state's plus 1 passes 256 bytes) becomes a pair of names (the type,
    the lowest doneness), with the same fallback on the same lengths.
  The dirt mark's name (`dirt_marks`, `sema.c:3625`–`:3634`: `dname(kind)` written into `char buf[256]`, the mark
  dropped when it does not fit) is I8-1, which plan B2 changes; if it is still text at the range start, P4-1 keys it
  by the dirt and the kind as values with the same condition. The text key and the new key, and the burner by text
  and by value, are compared on every comparison input (and on D7's mutants) before the text forms are
  deleted (P4-1's harness, a scratch build that computes both and stops on a disagreement), and the text forms are
  deleted in the same task. (Settled by the brief's scope, keys with structure and no output changed, and D5.)

### D16. Field names from the tables [decided]

- **Decision:** each row of `core/src/fields.def` and `core/src/estimate_fields.def` gains an identifier column
  (`ingredient_props_density` for `("ingredient.props", "density")`: the owner with its dots as underscores, then
  the name; the owner's last segment alone would make `props_density` twice, since `ingredient.props` and
  `part.props` both have `density`, `unitWeight`, `refuse` and `minDoneness`), from which an enum `ozni_field_id`
  and a table of the rows are made; the accessors (`field_first`, `field_on`, `field_type_node`,
  `ozni_sema_section_field`, `ozni_sema_entry_field` and the others of §3) take an `ozni_field_id`, so a misspelt
  field does not compile, and the field's owner is checked with its name. `scripts/check-tables.py` checks that
  each identifier is made from its row's owner and name and is unique. A standing lint `G-CORE-FIELD-NAMES`
  (`scripts/rules_core.py field-names`, gate `lint`) refuses a string literal equal to a field's name as an argument
  of a field accessor or of a text comparison (`str_is`, `str_eq`, `ozni_strcmp`) in a `.c` file of the check,
  analysis, schedule or driver layer, outside `core/src/lex.c` and `core/src/parse.c`, whose literals are the
  grammar's keywords (`at_kw(p, "uses")`); a diagnostic's argument (`estimate.c:491`'s `"heating"`) and a table of
  names in a header (`resolve.h:87`'s `"kind"`) are not such arguments. (Decided by the owner, as recommended,
  2026-12-17; reason: the brief asks for the names to be made from the table, and only a type makes a wrong name an
  error before it runs; an identifier column is one more column of a table whose columns plan B1 already extends
  (`ONCE`/`EACH`); the alternative, the tables as they are with `G-CORE-FIELD-NAMES` refusing a literal that is not a
  name of the tables, changes neither the tables nor the scripts that read them (`scripts/rules_core.py
  unread-fields`, `rules_docs.py`, `tools/refgen`), but catches a wrong name at commit, not at compile, and does not
  check the owner.)
- Checked at P0-1 (2026-12-18): B1 left the rows as `OZNI_FIELD(OWNER, NAME, KIND, TYPE, SECTION, ONCE|EACH)`, 70 in
  `fields.def` and 5 in `estimate_fields.def`; the identifiers made from the owner and the name are unique over the
  75 rows, and `scripts/rules_core.py` reads both tables (§3). The decision holds.
- **Tasks it changes:** P4-2.
- Re-decided at P4-2 (2026-12-19): two enums, `ozni_field_id` (`fields.h`, the check) and `ozni_est_field_id` (`estimate.h`), both prefixed `OZNI_F_`, since a file of the check may not include the analysis's `estimate_fields.def`; the identifier is each row's seventh column; `ozni_sema_entry_field` and `ozni_sema_options_field` keep their names, which read a kitchen entry's spec and the options' fields, not a table's row.

### D17. One writer [decided]

- **Decision:** `put_json_name` (`core/src/ir_out.c:89`) and `json_name` (`core/src/record_out.c:194`), which print the
  same bytes (`null` for no name, else `ozni_buf_json`), become one function of the output layer, `ozni_out_json_name`,
  defined in `ir_out.c` and called by `record_out.c` (§4.6); the hand-written loops that turn an integer into decimal
  digits (§3 lists them: 15 at writing, 16 at the range start with `levels.c`'s `decimal`, which B2 added, beside
  `ozni_buf_putu` at `buf.c:38`) call one base
  function `ozni_u64_digits(char out[20], uint64_t v)` that `ozni_buf_putu` uses too. A standing lint `G-CORE-WRITERS`
  (`scripts/rules_core.py writers`, gate `lint`) refuses, outside `core/src/buf.c`, a loop that stores `'0' + V % 10`
  and divides `V /= 10` (an integer's digits in reverse; `sema.c:245`'s fraction digits, `'0' + (frac / sc) % 10` with
  no `/= 10` of `frac`, are another job and pass), and a second function of the output layer whose body is
  `ozni_out_json_name`'s once the local names are replaced by their order of appearance (`put_json_name` and `json_name`
  differ only in a local, `t` and `v`). The four string writers that escape differently stay (§1). (Settled by the
  brief's scope, the duplicated JSON string and integer helpers of I8-12, and D5.)

### D18. `core/src` not a public include folder [decided]

- **Decision:** `core/CMakeLists.txt:48` gives `ozen_lib` the include folder `src` as `PRIVATE`, not `PUBLIC`; the
  targets that use the core's internal headers name it themselves: the command (`cli/CMakeLists.txt`, for
  `ozni.h` and `emit.def`, `cli/src/main.c:14`, `:393`), `ozen_unit`, the OOM test, the fuzz targets and
  `stdcheck_test`. `scripts/build-configs.sh` (`:82`–`:92`) and `scripts/build-plain.sh` (`:67`) keep `-Icore/src` for
  those same parts and build the range start's commit as before. `cli/src/main.c` includes `ozni.h` and `emit.def`
  by their plain names as today, so its diff is at most its `#include` lines. A standing lint `G-CORE-INCLUDES`
  (`scripts/rules_core.py includes`, gate `lint`) refuses a `PUBLIC` include folder of `ozen_lib` other than
  `include`, and a tracked build file (a `CMakeLists.txt`, a `*.cmake`, a script of `scripts/`, `bindings/` or
  `.github/workflows/`) that passes `core/src` as an include folder, except `core/CMakeLists.txt`,
  `cli/CMakeLists.txt`, `scripts/build-configs.sh`, `scripts/build-plain.sh` and `scripts/rules_core.py`'s `nofloat`
  (`:173`, which compiles the core's files alone). The comment of `scripts/rules_core.py:146`–`:147` ("include path
  that ozen_lib makes public") is corrected in the same task. (Decided by recommendation; reason: the
  finding is that every consumer of `ozen_lib` gets the internal headers on its path; the bindings use only
  `core/include` (§3), so making the folder private changes no consumer but the ones that use it on purpose, and
  moving `ozni.h`, `emit.def` and `diag_codes.def` to a new folder would rename paths that more than 20 scripts read.)

### D19. The definition checks' two paths [decided]

- **Decision:** the definition checks that need the check's state (`core/src/sema.c:8674`–`:9269`, from `takes_same`
  to `ozni_sema_check_definitions`) move to `decl.c` (D8), and the std's path (`check.c:61`–`:63`: `ozni_defcheck`,
  `ozni_estimate_check`, `ozni_sema_std`) and the project's path (`ozni_defcheck` at the end of `ozni_project_load`,
  `resolve.c:1873`, and `ozni_sema_check_definitions` in `ozni_sema_run`, `run.c:225`) call the checks of `decl.c`
  through one function, `ozni_decl_check(sema *s, bool std)`, in one order. `ozni_defcheck` stays where it is called
  today: moving it out of `ozni_project_load` would change what `debug definitions` and `debug modules` print, since
  they load the project and do not run the check (D5). What the two checkers still judge twice (I8-7's
  `minDoneness`, I8-8's defaults at `defcheck.c:609` and `sema.c:9101`) is §4.9's list for plan E. (Settled by the
  brief's scope, the part of I8-8 that changes no output, and D5.)

### D20. The cost of the check, kept [decided]

- Measured at writing (probe `cs/scale`, §5's generator: N chains `onionK |> peel |> cut(slice, 3 mm)` simmered in
  pots of at most 40, the pots simmered together; `check`, best of 5, every run exit 0): 0.0100 s for 10 chains,
  0.0182 s for 20, 0.0346 s for 40 and 0.0685 s for 80, so the check grows about linearly with the steps of one recipe
  in that range. Past it the run leaves the path it measures: one `simmer` of more than 64 items is `MAC005`
  (`combineItems`), and 160 chains in pots of 40 exhaust the scheduler's fuel (`MAC001`, 1,000,000), each exit 1;
  `tests/golden/menus/output-contains.ozen` itself exits 1.
- **Decision:** plan A's `G-CORE-SPEED` (`scripts/rules_core.py speed`, CI `gate`) gains a third command, `check`
  of the recipe of 80 chains, generated by the goal into a scratch folder (no tracked input), with the same rule (at
  most 1.5 times the previous tag's plus 0.01 s) and its exit status 0 required. (Decided by the owner, as
  recommended, 2026-12-17; reason: the two commands it times take about 0.012 s and 0.023 s, where a regression of
  the check's cost is within the noise; a recipe of 80 chains measures the ledger's cost (L13) where it shows, on the
  path that succeeds; the alternative, the plan's `G-CS-TIME` alone timing the recipe of 80 chains at each gate and
  leaving with the plan, would keep `G-CORE-SPEED` blind to that cost after the plan.)
- Re-decided at P0-1 (2026-12-18): `G-CORE-SPEED` is as D20 found it (two commands, at most 1.5 times the previous
  `v*` tag's time plus 0.01 s, best of 5; §3), and `v0.9.0`'s build checks the recipe of 80 chains with exit 0
  (0.0689 s, `HEAD` 0.0711 s), so the decision holds; its task moves from P5-1 to a task of its own in Phase 1, P1-4.
  Reason: `G-CS-TIME` is now `G-CORE-SPEED` (D3), so without the third command the recipe of 80 chains, which
  measures the ledger's cost, would go untimed through Phases 2 to 4, where a helper that is no longer inlined across
  files would slow it (R5); the alternative, the third command at P5-1, finds such a slowdown only after every move
  and leaves the commit that made it to be searched for.
- **Tasks it changes:** P1-4.

### D21. The layer check over the parts [decided]

- **Decision:** `scripts/check-layers.py` (`G-CORE-LAYERS`) gains three rules, and `scripts/layers.txt` a line
  `part:NAME<TAB>LAYER` for each part of `struct sema`:
  - `parts`: the members of `struct sema` (read from `core/src/sema_int.h`) are `pr`, `c` and the parts listed in
    `scripts/layers.txt`, each listed once, and each part's name is a member name of no other struct of `core/src`
    (so a text match of `->NAME` or `.NAME` is the part); no `struct sema` found, or no `part:` line, is malformed;
  - `reach`: a file of layer L that names a part of a layer to the right of L (`->NAME` or `.NAME`) is a finding;
  - `write`: a file of the output or the driver layer that writes a member through a part of another layer is a
    finding: an assignment or a compound assignment, `++` or `--`, the address `&…`, a designated initializer
    `.NAME = {`, and a table call that changes it (`ozni_table_push`, `ozni_table_truncate`, or a store through
    `ozni_table_at`), through `->NAME.`, `.NAME.` or `s.NAME.`. The analysis and the schedule write the check's
    parts at writing (§3: the estimates store their times into the IR and the record, `estimate_stage.c:17`–`:31`,
    `:63`; the schedule truncates `unstated_times`, `plan.c:1208`; both save and restore the check's place,
    `quiet`, `trail`, `mod` and `file`, to report a diagnostic, `plan.c:1200`–`:1221`, `estimate_stage.c:8`–`:12`,
    `:135`–`:136`, `:155`–`:156`). P3-1 turns the saving of the place into check functions they call
    (`ozni_sema_site_enter`, `ozni_sema_site_leave`); the results they write are the boundary plan F redraws
    (I8-4), listed in §4.9, and the rule covers the analysis and the schedule when F has moved them. The rule's
    scope is a list of layers in `scripts/check-layers.py`, not a list of exceptions.
  The `ask` rule's patterns of `struct sema`'s members (`REQUESTS["fields"]` and `REQUESTS["out"]`,
  `scripts/check-layers.py:23`, `:26`) are removed in the commit that makes `outputs` opaque (D9): the compiler then
  refuses what they matched, and the rule would report them as "found nowhere" (`:247`); the patterns of the
  context (`steps_json`, `record_json`) stay. The self-tests of `scripts/test-check-layers.sh` gain a failing case
  for each rule.
  The rules have no file of exceptions, as the layer check has none (`docs/gates.md:93`). (Settled by R8.6's gate,
  the layer check widened to the parts of the struct (`check-layers.py`), and the rule
 of `docs/gates.md:92`–`:93`.)
- P3-3 (2026-12-19): The initializer of `struct sema` (`(sema){…}`, in `ozni_sema_init`) names every part, as its declaration does, and the rule does not read it.

### D22. The end [decided]

- **Decision:** the end commit records the result in §9, moves this file to a line of `plans/README.md` and removes
  the overview item; the plan's `plan:` rows have become `lint` rows (`G-CORE-FIELD-NAMES`, `G-CORE-WRITERS`,
  `G-CORE-INCLUDES`, `G-CORE-SIZE`) or left; the `G-CS-*` goals leave with the file. (Settled by the
  overview's Plans.)

---
## 3. Facts (2026-12-17, at writing, `HEAD` `7afe2769`; taken again by P0-1 at the range start, 2026-12-18)

- **At the range start** (P0-1, 2026-12-18, taken at `42d8f915`, plan C's last commit of code; the range start of §9
  has the same code): plans A, G, B1, B2 and C have ended and `v0.9.0` is the newest tag (`ozen 0.9.0`, the std
  `0.9.0`, the estimates `0.5.0`). The facts below are the range start's, taken with `scripts/build-core.sh` (the four
  configurations build) on copies of the inputs in a scratch folder. The line numbers of §3, §4.3 and D10 are the
  range start's; the others are the writing's (`7afe2769`), and each task finds a place by its name. What moved since
  the writing: B1 added `core/src/keys.c`, `keys.def` and `diag_fixed.def` and the sixth column (`ONCE`/`EACH`) of
  `fields.def`; B2 changed the allergens (`ozni_sema_allergen_kind` is gone, and `dirt_marks` keeps no text: it pushes
  one mark per allergen kind, so D15's dirt mark is a value already), added `levels.c`'s `decimal` and changed
  `check.c`; C added the entry API to `resolve.c` and `ozni.h` and made `run.c`'s `is_entry` `ozni_project_is_entry`.
  Plan A's goals that this plan uses (D1, D3): `G-CORE-SPEED`, `G-REPO-PUBLIC`, the comparison's summary line
  `compare: N contexts, M runs, D differ, K allowed, S stale, P% allowed` with its refusal of a `--changed` line of
  every context that has no rule (this plan has no `--changed` file), and a line of `scripts/red-first-exceptions.txt`
  as `SHA cannot fail first because REASON` (6 words or more), naming a commit of `HEAD`'s history, so it is written
  in a commit after the one it names; a goal of a plan gate carries the plan's prefix (`scripts/check-gates.py
  lists`).
- **Sizes** (`wc -l`): `core/src` has 32,407 lines of `.c` and `.h`; `sema.c` 9,686, `parse.c` 2,461, `resolve.c`
  2,286, `state.c` 2,085, `defcheck.c` 1,945, `sched.c` 1,415, `plan.c` 1,340, `ledger.c` 1,175, `sema_int.h` 813.
  `sema.c` defines 403 functions, 94 of them extern (the function pattern of `scripts/check-layers.py:32` over the
  text with its comments and literals blanked; probe `cs/funcs`): the writing's 384, less `ozni_sema_allergen_kind`,
  and 20 that B1, B2 and C added (§4.3 lists them). The same eight `static` names are defined in `sema.c` and in
  another file (`bind`, `compare`, `enter`, `lowest_doneness`, `report_cycle`, `reversed_in`, `type_field`, `word`),
  and `ozni_sema_enum_has` wraps the `static enum_has` (`:4244`–`:4248`). `sema.c` also holds file-scope types, data
  and macros (`list_item`, `:1674`; `sort`, `:4385`–`:4400`; the built-ins' table from `builtins.def`,
  `:5428`–`:5446`; `not_recorded_kinds`, `:8384`), which a move carries with the functions that use them.
- **`struct sema`** (`core/src/sema_int.h:210`–`:326`) has the writing's 115 members, none added or gone. The same ten
  files include `sema_int.h`: `sema.c`, `state.c`, `ledger.c` (check), `estimate_stage.c` (analysis), `plan.c`,
  `plan.h` (schedule), `ir_out.c`, `record_out.c`, `plan_out.c` (output) and `run.c` (driver); `estimate.h` declares
  functions taking `struct sema *` (`:54`–`:82`). Probe `cs/members` (`s->NAME` and `s.NAME`, by file): `ir_base` 45
  (34 in `plan.c`), `kfile` 10 (7 in `plan.c`); `est_requests` is written in `sema.c` and `state.c` (`:1402`) and read
  in `ledger.c`, `estimate_stage.c` and `plan.c`; `est_done` and `estimated_steps` are written only in
  `estimate_stage.c`, `time_done` and `unknown_time` only in `plan.c` (`:1229`, `:1277`, `:1289`), and the output
  requests (`out`, `steps`, `requires`, `ir_print`, `schedule`, `record_print`, `ir_keep`) only in `run.c`
  (`:201`–`:209`); `level` is written by the check's options (`sema.c:3261`, `:3354`, `:3377`) and read by `plan.c`
  and `plan_out.c`; `out` is read by `ir_out.c`, `plan_out.c` and `record_out.c`. Layers to the right write the
  check's members, as at writing and at no new place: `plan.c:1217`–`:1240` and `estimate_stage.c:6`–`:12`,
  `:132`–`:136`, `:155`–`:156` save and restore `quiet`, `trail`, `mod` and `file`; `estimate_stage.c:17`–`:31`, `:63`
  store times into the IR's nodes and an origin into a record slot through `ozni_table_at`; `plan.c:1227` truncates
  `unstated_times`; `run.c` sets the check's tables and counters as `s->NAME =` in `eval_entry` (`:42`–`:94`) and
  `ir_tables` (`:168`–`:184`), and as `s.NAME =` in `ozni_sema_std` and `ozni_sema_run` (`:187`–`:244`).
  `core/tests/unit/test_ir.c:31` calls `ozni_sema_run(&b->pr, OZNI_OUT_NONE, nullptr, &b->ir)`, so that signature
  stays.
- **The notes** (D10): the same 18 members. `state.c:1256`–`:1265`, `:1297`–`:1301` and `:1326`–`:1328` set
  `attend` and the `until_*` members; `sema.c:1498`, `:1550`–`:1554`, `:3780`, `:3801`–`:3856`, `:4356`–`:4382` and
  `:4933`–`:5020` read them, and `:5013`–`:5020` reset them; `vessel_*` are set at `:6330`–`:6346` and read at
  `:4973`–`:4976`; `alt_*` at `:8206`–`:8209` and `:7627`–`:7630`; `volume_bound`, `volume_missing` and
  `req_missing` at `:3418`–`:3475`, `:3922`–`:3923` and `:5522`–`:5525`. `hold_seq` is incremented at `:5011` and
  kept across calls. `eval_make` calls `ozni_sema_eval_block` at `:7836`.
- **Long functions** (the same pattern; lines of the body): `schedule_steps` `plan.c:626`–`:1214` (589),
  `call_action` `sema.c:4566`–`:5028` (463), `ozni_sema_schedule_json` `plan_out.c:34`–`:333` (300), `eval_make`
  `sema.c:7625`–`:7913` (289), `run` `sched.c:419`–`:689` (271), `ozni_sema_ir_json` `ir_out.c:98`–`:361` (264),
  `decl` `parse.c:1950`–`:2160` (211), `cleanup` `sched.c:707`–`:912` (206): the writing's eight, six of them over
  250.
- **`run.c`** (`eval_entry`, `:38`–`:166`): resets 20 members of the check's state (`:42`–`:94`), writes the heading
  `recipe NAME` (`:58`–`:63`), checks the parameters, the diners and the blocks (`:95`–`:105`), the recipe's output
  and the record checks (`:106`–`:116`), wraps the plate (`:117`–`:119`), settles the estimates (`:120`), prints the
  requirements, the IR and the record (`:121`–`:135`), makes and writes the schedule (`:136`–`:145`), then checks
  again: the entry's wrap (`:147`), the plating (`:150`) and the assumptions (`:153`), settles the estimates a second
  time (`:155`), finishes the entry (`:156`) and prints the narration (`:157`–`:163`). The definition checks run at
  `:194` (std) and `:225` (project).
- **Diagnostics' order**: `ozni_render_check` sorts the diagnostics with a stable merge by file, start, code and
  arguments (`core/src/render.c:69`–`:104`, `:131`), so moving a call reorders only diagnostics equal in those four.
- **Text identities** (I8-10): `cut_key` (`plan.c:343`–`:376`) copies the label and the node's text without `%N` and
  without its output into `char buf[512]` and gives no key (`0`) unless it is shorter than 512 bytes
  (`len < sizeof buf`, `:355`–`:376`); `plan.c:766` compares the heat source's mode with
  `memcmp(mode.p, "stovetop>", 9)`, and `stovetop` is no language item (`core/src/lang_items.def`); `food_key`
  (`sema.c:3656`–`:3668`) interns `TYPE/STATE` in `char buf[256]` and falls back to the type when
  `type.len + state.len + 1 > 256`, so a long state name does it too. `dirt_marks` (`:3682`–`:3702`) no longer writes
  a name: B2 made it push one mark per allergen kind of the food (`base.allergy`), so no dirt mark is text and P4-1's
  dirt mark (D15) has nothing to do. The lexer has no limit on a name's length (`core/src/limits.def`).
- **Field names** (I8-11): `core/src/fields.def` has 70 rows and `estimate_fields.def` 5, each
  `OZNI_FIELD(OWNER, NAME, KIND, TYPE, SECTION, ONCE|EACH)` (B1's sixth column); the identifier of D16 (the owner with
  its dots as underscores, then the name) is unique over the 75 rows. `scripts/rules_core.py` reads both tables
  (`:577`, `:664`). At writing, 73 calls of the accessors (`field_first`, `field_on`, `field_type_node`,
  `ozni_sema_entry_field`, `ozni_sema_section_field`, `child_named`, `ref_child`, `field_qty` and the others) passed
  a field's name as a literal (probe `cs/fieldlits`), and 180 literals of 13 `.c` files equalled a field's name (and
  `resolve.h:87`'s `"kind"` in a table of names), of which `lex.c` held 7 and `parse.c` 23 (the grammar's keywords,
  `at_kw(p, "uses")`), `estimate.c` 6 (one a diagnostic's argument, `:491`'s `"heating"`), and the output files
  `defs.c` 7 and `record_out.c` 4 (JSON keys); P4-2 counts them again (§3.1). Many field names are common words
  (`at`, `kind`, `size`, `steps`, `record`, `uses`, `serve`). `G-CORE-UNREAD-FIELDS` counts a field as read when
  `"NAME"` appears in the core's code.
- **Writers** (I8-12): `put_json_name` (`ir_out.c:89`–`:96`) and `json_name` (`record_out.c:194`–`:201`) have the
  same body but the name of a local (`t`, `v`). `ozni_buf_json` (`buf.c:63`) escapes `"` and `\` and writes other
  control characters as `\u00XX`; `ozni_buf_quoted` (`buf.c:48`) escapes `"`, `\` and a line break; `jstr`
  (`defs.c:16`) writes `\n` and `\t` as two-character escapes; `put_json_str` (`plan_out.c:28`) escapes nothing. 16
  loops turn an integer into decimal digits by hand (`levels.c:381`, which B2 added, `limits.c:21`, `resolve.c:134`,
  `:141`, `:1063`, `:1312`, `plan.c:53`, `:486`, `parse.c:68`, `:199`, `sema.c:86`, `:1227`, `:6657`, `:6676`,
  `:6682`, `:8181`) beside `ozni_buf_putu` (`buf.c:34`–`:46`); `sema.c:246`–`:247` writes a fraction's digits
  (`'0' + (frac / sc) % 10`), another job. `levels.c` and `limits.c` both name their loop `static decimal`.
- **Include folders** (L12): `core/CMakeLists.txt:48` is `target_include_directories(ozen_lib PUBLIC src)` (the
  shared library `ozen_shared`, `:53`–`:55`, has `PRIVATE src`); `cli/src/main.c:14` includes `ozni.h` and `:497`
  `emit.def`, which reach it through that; `ozni.h` includes `diag_codes.def` and `emit.def` (`:59`, `:90`). The unit
  tests include `sema.h`, `ctx.h`, `ast.h`, `arena.h`, `text.h`, `ozni.h`, `resolve.h`, `num.h` and `stdembed.h` of
  `core/src`, and their own `check.h`; `ozen_oom_test`, `ozen_stdcheck_test` and the fuzz targets (built only with
  `OZN_FUZZ`, in CI's `fuzz` job) link `ozen_lib` (`core/CMakeLists.txt:88`–`:120`). `scripts/build-configs.sh:82`–`:92`
  and `scripts/build-plain.sh:73` pass `-Icore/src` to every part, and `scripts/rules_core.py:192` (`G-CORE-NOFLOAT`)
  to the core's files it compiles; the comment "include path that ozen_lib makes public" is
  `scripts/rules_core.py:156`–`:157`. No other tracked build file passes `core/src` as an include folder;
  `.github/workflows/ci.yml:529`, `:664` name `core/src` as a folder of sources that `scripts/check-c23-subset.sh`
  scans as text. The bindings include only `core/include` (`bindings/android/jvm-test.sh:15`, `cli/CMakeLists.txt:18`'s
  `ozen_bridge`).
- **The tools that name `sema.c`**: `scripts/rules_core.py` `state` (`:321`–`:340`: its three rules, the functions'
  file, no value argument named by a literal and no call of a matcher's part, read only `state.c` and `sema.c`) and
  `ledger` (`:342`–`:363`: the functions' file, `density` beside `LANG(Volume)` and the hazard rule, read only
  `ledger.c` and `sema.c`); `scripts/state-functions.txt:2`–`:4` and `scripts/ledger-functions.txt:2`–`:4`;
  `scripts/check-tables.py:135`–`:143` (reads `conditions[]` from `sema.c`, `:3259`);
  `scripts/unknown-exceptions.txt:4`–`:8` (five lines keyed by `core/src/sema.c` and the line's text,
  `scripts/check-unknowns.py`'s key `(path, text)`; after §4.3's split the text `*out = (ozni_qty){0};` is in
  `units.c` (`:448`) and `food.c` (`:1063`, `:1071`, `:2288`), `s->servings = (ozni_qty){0};` in `serve.c` (`:7251`)
  and `dish.c` (`:7819`), `o->amount.known = false;` and `outs[k]->amount.known = false;` in `require.c` (`:4059`,
  `:4080`) and `out->amount.known = false;` in `dish.c` (`:7950`), and Phase 3 rewrites the texts as
  `s->eval.servings`); `scripts/layers.txt:51`; `docs/gates.md:128`–`:138` (which says "and not in `sema.c`" and
  "either file"); `core/README.md:22`. `scripts/lang-items-allow.txt` names no `sema.c`. The self-tests of
  `scripts/test-rules-core.sh`, `test-check-tables.sh`, `test-check-unknowns.sh`, `test-check-lang-items.sh` and
  `test-check-estimates-separate.sh` write a file named `sema.c` in a scratch repository.
- **Symbols**: `core/tests/check-symbols.sh` (ctest `symbols_prefixed`, run by `G-CORE-UNIT`) refuses an exported
  symbol of `libozen.a` without the prefix `ozni_` or `recipe_`.
- **Extern functions called only in their own file** (`G-CS-EXTERN`): 12 (`estimate.c` 2, `ledger.c` 2, `lex.c` 1,
  `rational.c` 1, `sema.c` 6: `ozni_sema_limit_diag_at`, `ozni_sema_block_value`, `ozni_sema_length`, whose caller in
  `estimate_check.c` is gone since the writing, `ozni_sema_label`, `ozni_sema_check_result` and
  `ozni_sema_dish_food`); `ozni_lang_str` is called only through a macro, and `ozni_sema_intern` and
  `ozni_sema_dim_index` are called by `static inline` functions of `sema_int.h` (`named`, `dim_named`).
  `ozni_sema_limit_diag_at` is used by every file of §4.3 after the split.
- **Found by P1-2.** `G-CS-EXTERN`'s pattern of a header's prototype (`P`) also blanked the statements of a
  multi-line `static inline` function (`sema_int.h`'s `options_value`), so `ozni_sema_block_value`, which
  `options_value` calls for `plan.c` and every file of the check, was listed as used in its own file only; the
  pattern skips an indented line and a line with `=` (re-decided at P1-2, 2026-12-19), and the list at the range start
  is 11, not 12. P1-2 made nine functions `static` (`ozni_estimates_code`, `ozni_estimate_leaf_time`,
  `ozni_sema_dish_liquid`, `ozni_sema_dish_serve`, `ozni_is_reserved`, `ozni_rat_from_i128`, `ozni_sema_label`,
  `ozni_sema_check_result`, `ozni_sema_dish_food`, their names kept so that `G-CS-MOVE` sees the same functions),
  removed `ozni_sema_length` and collapsed the wrapper: `ozni_sema_enum_has` is now the extern body itself, so D8's
  case of a taken name does not arise. After it, `extern: 317 functions, 1 only in their own file`
  (`ozni_sema_limit_diag_at`, shared by §4.3). `ozni_ir_input.divisor` (`sema.h`) is written and never read (S10's
  unused member, outside P1-2's files: Phase 2 or 3 removes it); `ozni_ir_variant.reserved[2]` is padding that
  `test_ir.c`'s `static_assert` fixes. `ozni_estimate_check_sizes` (`estimate_check.c`) checks no size since
  `d6747273`; its name is left to plan F (outside §4.3).
- **Found by P1-3 and P1-4.** `scripts/build-configs.sh` and `scripts/build-plain.sh` already passed `-Icore/src`
  to each part (the core, the command, the unit, oom and stdcheck tests), as D18 wants, and did not change; P1-3 changed
  `docs/gates.md` beside §7's list. `G-CORE-INCLUDES` (`scripts/rules_core.py includes`, gate `lint`) reads the tracked
  `*CMakeLists.txt`, `*.cmake`, `scripts/`, `bindings/` and `.github/workflows/`, counts `-I`, `-iquote`, `-isystem`
  and `-idirafter` before a word ending in `core/src` and CMake's include calls that resolve to it, and allows
  `nofloat`'s own lines; `ci.yml`'s `check-c23-subset.sh ... core/src` has no `-I` and is not counted
  (`includes: 216 items, 0 failed`). The fuzz targets configure and build with `OZN_FUZZ=ON`. `G-CORE-SPEED`'s third
  command writes `chains-80.ozen` in a scratch folder: `track` is called 164 times on it with a table of at most 162
  rows, so a break that scans the table twice for each value (about 1.4M steps) stays within 1.5 times plus 0.01 s;
  a scan for each pair of values fails it (`HEAD 0.519 s, v0.9.0 0.102 s`) while the other two commands pass, so
  S8's break is the pair scan. Times at P1-4: `build` 0.034 s (v0.9.0 0.031 s), `output-contains` 0.015 s (0.014 s),
  the 80 chains 0.075 s (0.076 s).
- **Found by P2-1 and P2-2.** Read over every `.c` file of the check (`scripts/layers.txt`), the state rule's
  literal rule finds one literal the parent never read: `ledger.c`'s `ozni_sema_food_prop(s, f, "size", &whole)`
  (`ozni_sema_check_whole_size`), where `"size"` is the field `ingredient.props.size` of `fields.def`, not the value
  argument `size` of `cut`; the rule passes the name a food's property is read by (the argument of
  `ozni_sema_food_prop`), which D16 turns into an identifier at P4-2. "Defined in state.c and in no other file of
  core/src" (S20) does not hold at the range start: `keys.c` (`same_place`) and `plan.c` (`same_place`, `same_args`)
  define statics named as functions of the states that are other functions, so the rules of P2-1 count a definition
  in another file of the check that includes `sema_int.h` (the files of `struct sema`); the same holds for the
  ledger (S21). `scripts/check-tables.py` reads `conditions[]` from the one `.c` file of `core/src` that defines it
  (`config.c` after P2-2) and reports none or two. P2-2's moves were made by a script (a scratch tool, not in the
  repository) from the base's `sema.c` with the function-to-file table of §4.3 taken from the range start's lines:
  14 move commits, one per file of §4.3 (`ledger.c` included), each `G-CS-MOVE` `0 changed, 0 lost, 0 added, 0
  declarations differ`, and over P2-2's range `move: 1392 functions, 124 renamed, 0 changed, 0 lost, 0 added, 0
  declarations differ`. 124 statics that another file calls took the prefix `ozni_sema_` (no `Renamed:` line was
  needed: none of the eight names of the range start that two files define lands in the file of its homonym —
  `bind` in `ledger.c` (`resolve.c`), `compare` in `eval.c` (`parse.c`), `enter` in `sema.c` (`keys.c`, `parse.c`),
  `lowest_doneness` in `require.c` (`defcheck.c`), `report_cycle` and `word` in `units.c` (`resolve.c`; `defcheck.c`,
  `estimate_check.c`, `keys.c`), `reversed_in` in `decl.c` (`estimate_check.c`), `type_field` in `food.c`
  (`parse.c`) — and `bind`, `enter`, `type_field` and `word` became `ozni_sema_*`, which no file defined). A rename
  touches only calls: three locals share a renamed name (`counted` in `dish.c`, `word` in `eval.c`, `value_name` in
  `ir_record.c`) and keep it, no static is used as a function pointer, and a name inside a `LANG` macro is not
  renamed. Five types that two files use moved to `sema_int.h` (`list_item`, `sort_kind`, `sort`, `saved_entry`,
  `dish_read`), and `sema_int.h` includes `safety.h` for the two prototypes of `eval.c` that name `ozni_safety_cause`
  (`ozni_sema_decl_cause`, `ozni_sema_report_unknown`, which `dish.c` calls); the rest of the file-scope types and data stay with their one file (`builtin` in `eval.c`,
  `options_fields` in `config.c`, `not_recorded_kinds`, `ozni_sema_part_names` and `ozni_sema_supplied_kinds` in
  `record.c`, `takes_kind` and `takes_type` in `decl.c`, `reached_ref` in `entry.c`). `sema_int.h`'s function
  declarations are grouped by file, one comment line each (`/* units.c */`), in the order of §4.3 and then
  `state.c`, `ir_out.c` and `record_out.c`. Each new file includes only what it compiles without (gcc and clang):
  `sema_int.h`, and `keys.h` for nine of them; `sema.c` keeps `sema_int.h` alone. The seven section comments of
  `sema.c` (`/* Units */` and the like) were dropped; the statements a rename lengthened were formatted again in
  the style of `core/src` (clang-format, LLVM at 120 columns) wherever that kept every word. The sizes after P2-2:
  `sema.c` 115 lines, `units.c` 832, `food.c` 1,079, `ir_record.c` 609, `ledger.c` 1,317, `allergen.c` 148,
  `config.c` 739, `require.c` 528, `call.c` 814, `eval.c` 1,409, `serve.c` 853, `dish.c` 1,026, `record.c` 605,
  `decl.c` 612, `entry.c` 154, `sema_int.h` 1,035; the function counts are §4.3's, less `ozni_sema_length`
  (`eval.c`, removed at P1-2) and the wrapper `ozni_sema_enum_has` collapsed at P1-2 (`call.c`): 401.
  `G-CS-EXTERN` after P2-2: `extern: 441 functions, 1 only in their own file`: `ozni_sema_limit_diag_at`, which
  §3 expected every file to share, is called only by `sema.c`'s `limit_diag` (the other files call `limit_diag`'s
  callers `ozni_sema_tick` and `ozni_sema_enter`), so P5-3 can make it `static`. `G-CORE-SPEED` after P2-2: `build`
  0.032 s (v0.9.0 0.030 s), `output-contains` 0.014 s (0.013 s), the 80 chains 0.075 s (0.075 s): the helpers now
  called across files cost nothing measurable (R5).
- **Found by P2-3.** §4.3's table put three helpers in `decl.c` that other files call (`ozni_sema_diag_inside`,
  called by `call.c` and `units.c`; `ozni_sema_check_form`, by `config.c` and `dish.c`;
  `ozni_sema_quantity_param`, by `call.c` and `ir_record.c`), and a fourth, `ozni_sema_load_rules`, that `run.c`
  called apart, so S47's one extern function of `decl.c` needed them moved or folded in. The three helpers moved
  unchanged in one commit (`G-CS-MOVE` against its parent: `move: 1392 functions, 0 renamed, 0 changed, 0 lost, 0
  added, 0 declarations differ`): `ozni_sema_diag_inside` to `sema.c` (after `ozni_sema_diag_once_at`),
  `ozni_sema_check_form` to `config.c` (after `ozni_sema_report_check`), `ozni_sema_quantity_param` to `food.c`
  (after `ozni_sema_base_type`, which it reads), with their prototypes in their files' groups of `sema_int.h`.
  `ozni_sema_load_rules` became the `static` `load_rules`, called at the end of `ozni_decl_check` for a project
  (`std` false), and `ozni_sema_check_definitions` became `ozni_decl_check`; the commit names both in `Renamed:`
  lines. The case `decider-decl-third` copies the line of `ozni_decl_check` from `scripts/deciders.txt` into the
  fixture, so it fails until the line is written (`FAIL decider-decl-third: status 0`) and passes with it, beside
  `decider-decl-ok` (two callers pass). After P2-3: `G-CORE-LAYERS` `layers: 93 files, 4552 edges, 0 findings, 0
  malformed`; `G-CS-SHAPE` `shape: 0 0 6 18 1 7 0 0 14 0`; `G-CS-EXTERN` `extern: 440 functions, 1 only in their
  own file` (still `ozni_sema_limit_diag_at`, P5-3's); `G-CS-SURFACE` `surface: 0 0 0 0 0`. The sizes: `sema.c`
  125 lines, `config.c` 755, `food.c` 1,090, `decl.c` 578, `sema_int.h` 1,034, `run.c` 269.
- **Found by P3-1.** The members' writers by file at the end of Phase 2 (`240e6c8c`) were taken from the compiler's
  own parse: libclang's member references of `struct sema` over every `.c` file that includes `sema_int.h`,
  `estimate.h` or `plan.h` (2,147 accesses; the textual count of `s->NAME` and `s.NAME` matches it in every file,
  since every pointer to a `sema` is named `s`), a write being an assignment, `++`, `--`, `&`, or a table or buffer
  call (`ozni_table_push`, `ozni_table_truncate`, `ozni_table_at`, `ozni_buf_*`) on the member. The output layer
  wrote none; the analysis (`estimate_stage.c`) wrote `est_done` and `estimated_steps`, the results of the requests
  (`est_requests` through `ozni_table_at`), the times of the IR's nodes and variants, `time_slots`, the origin of a
  record slot, and `mod`, `file`, `quiet` and `trail`; the schedule (`plan.c`) wrote `time_done` and `unknown_time`,
  truncated `unstated_times`, and wrote `quiet` and `trail`; the driver (`run.c`) wrote 46 members of the check (the
  tables of a run, the resets of an entry and the narration) and all of the output requests. An output function read only `out` of
  the driver's requests (`ir_out.c` 2, `plan_out.c` 1, `record_out.c` 1); `steps`, `requires`, `ir_print`,
  `schedule`, `record_print` and `ir_keep` were read only in `run.c`. `failed` had no access at all and was removed
  (114 members). The parts were made one commit each, every access rewritten as `s->PART.NAME` or `s->PART->NAME` by
  a scratch tool from libclang's references and the lines it lengthened formatted again (clang-format, LLVM at 120
  columns). `ozni_sema_init`, `ozni_sema_begin_entry` and `ozni_sema_end_entry` are in `entry.c`, and
  `ozni_sema_site_enter` and `ozni_sema_site_leave`, with the type `sema_site` (`mod`, `file`, `trail`, `quiet`), in
  `sema.c`. The tables of the plates (`plate_infos`, `use_limits`, `assemble_infos`, `plate_units`, `wave_infos`,
  `vessel_used`), which `ozni_sema_run` made after the definition checks and `ozni_safety_marks`, are made when the
  first entry begins, not by `ozni_sema_init`: the definition checks evaluate value arguments
  (`ozni_decl_check` → `ozni_sema_check_value_args` → … → `ozni_sema_eval`, which reaches `ozni_sema_eval_serve` and
  `use_within`), so they must still find those tables absent. The heading `recipe NAME` is written after
  `ozni_sema_begin_entry` instead of between its allocations (D13 moves it further at P3-4). `ozni_sema_std` and
  `ozni_sema_run` drop the narration left at their end through `ozni_sema_end_entry`. After P3-1, at its last commit: `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale,
  0.0% allowed`; `G-CS-SHAPE` `shape: 0 0 6 18 0 7 0 0 0 0`; `G-CS-EXTERN` `extern:
  445 functions, 1 only in their own file` (still `ozni_sema_limit_diag_at`, P5-3's); `G-CS-SURFACE` `surface: 0 0 0
  0 0`; `G-CORE-LAYERS` `layers: 93 files, 4562 edges, 0 findings, 0 malformed`; `G-CORE-UNKNOWNS` `unknowns: 14
  sites, 13 excused, 0 unexcused, 0 stale`; `G-CS-ORDER` `order: 30 calls, 20 late` (P3-4's). The sizes: `run.c` 196
  lines, `entry.c` 269, `sema.c` 136, `sema_int.h` 1,076.
- **Found by P3-2.** The notes' readers were reached as follows at the end of P3-1 (a libclang call graph over
  `core/src`). The `until:` notes are set by `ozni_sema_apply_until` and read inside one call of
  `ozni_sema_call_action` (by `time_unstated`, `ozni_sema_ir_record_call`, `ozni_sema_ir_put_uses`, `time_slot`
  and `ozni_sema_rslot_call`); the other callers of the IR writers (`ozni_sema_butcher`, `ozni_sema_eval_assemble`,
  `ir_plate`) read the members at zero. The vessel notes are set by each `let` of `ozni_sema_eval_block` and read by
  `ozni_sema_call_action` of the statement's expression, but every evaluator between them (`ozni_sema_eval` and the
  20 functions it reaches that reach a block or an action: the binary, builtin, range, survey, `if`, `repeat`,
  ingredients and serve statements, `make`, `choose`, `assemble`, `buy`, the composite steps) can run a nested
  `let`, which overwrites the members and clears `vessel_node` and `vessel_note` at its end; so the hint is shared,
  passed through all of them, and owned by the outermost block (`ozni_sema_eval_block`, kept with its signature for
  `run.c`; the nested form is `ozni_sema_eval_nested`). A definition's expression (`ozni_sema_eval_in`) starts a
  hint of its own. The alternative notes reach only the `make` that is the option itself (`ozni_sema_eval_option`);
  `alt_diners` was never reset, and is read only when `alt_assigned` holds. The requirement notes are set by
  `ozni_sema_req_met` around `ozni_sema_eval_in` and read by the `volume` builtin anywhere in that evaluation, so
  `need_note` rides the same evaluators as the hint; `ozni_sema_note_requirements` makes it, and the schedule's call
  of `ozni_sema_req_met` (`plan.c`) passes one of its own. The probe `cs/vessel-nested.ozen` (`let soup =
  simmer([make stockBase, water], 5 min) @sameVessel`) gives no `annotationTarget` at the range start: the nested
  `let` of `stockBase` clears the note, and the argument form keeps that. P3-2's harness: 0 aborts over the
  comparison's inputs (2922 contexts, 87271 runs) and D7's mutants (6148 mutants, 21183 contexts, 286454 runs);
  without the clearing at the end of a `let` it aborts 75 times (74 runs of `tests/golden/defs/annotation-targets.ozen`
  differ, and the probe aborts). After P3-2: `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0
  stale, 0.0% allowed`; `G-CS-SHAPE` `shape: 0 0 6 0 0 7 0 0 0 0`; `G-CS-EXTERN` `extern: 447 functions, 1 only in
  their own file` (the two new extern functions `ozni_sema_eval_option` and `ozni_sema_eval_nested`; still
  `ozni_sema_limit_diag_at`, P5-3's).
- **Found by P3-3.** `ozni_sema_init` (`entry.c`, check) stores the three pointers the driver gives it in the
  initializer of `struct sema` (`.settled = settled, .sched = sched, .outputs = outputs`), which names parts of the
  analysis, the schedule and the driver; the rule `reach` does not read the initializer `(sema){…}`, which names
  every part as the declaration does. Moving the storing into `run.c` would let the rule read it too (left to P3-4
  or later, since it changes `run.c`). The rule `write` reads a write through a part (`->PART.m`, `->PART->m`,
  `.PART.m`) and the designated initializer `.PART = {`; storing a part's own pointer is not a write through it.
  `ozni_table_at` on a part counts whether the result is stored to or not: no file of the output or the driver
  calls it on a part of another layer. At P3-3's commit `G-CORE-LAYERS` gives `layers: 93 files, 4562 edges, 0
  findings, 0 malformed`, and no part's name is a member of another struct of `core/src`. The cases at the
  parent's `check-layers.py`: 37 of 62 fail (it reads a `part:` line as a file, so every fixture is malformed and
  the cases that want malformed lines pass there; the cases `parts-twice`, `parts-no-struct`, `parts-none-listed`
  and `parts-layer-unknown` therefore want exactly one malformed line).
- **Found by P3-5.** The six functions over 250 lines at P3-4's end (`G-CS-SHAPE` `c` 6) were cut one commit each,
  every stage a `static` function of the same file and every commit at `G-CS-SAME` `compare: 2922 contexts, 87271
  runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; no cut was undone. The statements moved unchanged but for the
  outputs a stage returns or writes through a pointer, and each stage keeps the order of the arena's allocations and
  of the diagnostics. `ozni_sema_call_action` (`call.c`, 460 lines, now 88) reads as `collect_params`, `bind_args`,
  `fill_defaults`, `refuse_unfit`, `check_dry_dims`, `combine_lists`, `check_food_args`, `check_quantities`,
  `call_steps`, `consume_inputs`, `output_type`, `typed_output`, `apply_until_arg`, `apply_written_times`,
  `held_before`, `note_unstated` and `mark_held` (a stage first named `time_heating` failed
  `G-CORE-ESTIMATES-SEPARATE`, whose word `heating` the check's files may not name). `ozni_sema_eval_make` (`dish.c`,
  287, now 53): `refuse_uncallable`, `recipe_params`, `bind_make_args`, `serve_everyone`, `eval_recipe_body`,
  `made_portions` and `made_food`. `ozni_sema_ir_json` (`ir_out.c`, 264, now 15): `put_json_nodes` (one node
  through `put_json_inputs`, `put_json_marks`, `put_json_variants`, `meta_of`, `put_json_meta`, `put_json_group` and
  `put_json_notes`), `put_json_waves`, `put_json_choices` and `put_json_ingredients`. `ozni_sema_schedule_json`
  (`plan_out.c`, 299, now 27): `put_json_rules`, `put_json_waves`, `put_json_dishes`, `put_json_resources`,
  `put_json_task` (with `put_json_task_uses`), `put_json_extra`, `put_json_holds` and `put_json_limits`. `run`
  (`sched.c`, 271, now 56): `alloc_state`, `rank_tasks`, `reset_state`, and in each round `collect_ready`,
  `order_ready`, `place_task` for each ready task and `next_time`. `schedule_steps` (`plan.c`, 593, now 84): the
  tables and arrays the plan is built in travel together as one `static` struct of `plan.c`, `plan_build`, which the
  building stages take (`alloc_build`, `add_kitchen_units`, `count_cooks`, `cleanup_kind_of`, `make_tasks` with
  `add_alts`, `add_req_groups`, `add_marks`, `add_deps` and `merge_cut`, `link_continuations`, `make_dirts`,
  `copy_tables`); the stages after the plan is made take the schedule too (`name_waves`, `mark_warm_holds`,
  `plan_best`, `report_use_limits`, `collect_holds`, `report_hold_capacity`, `report_critical_path`). The longest
  stage is `bind_make_args` (112 lines); the longest bodies of `core/src` are now `decl` (`parse.c`, 211) and
  `cleanup` (`sched.c`, 206), which D11 leaves. S36's break as §5.3 writes it does not fail: `bind_args` and
  `fill_defaults` joined into one body give 112 lines, under 250 (`shape: 0 0 0 0 0 7 0 0 0 0`); the parent's
  `call.c` put back in the working tree gives `shape: 0 0 1 0 0 7 0 0 0 0`, and `HEAD`'s again `0`, so S36's row
  needs the break "put back the parent's `ozni_sema_call_action`" (or join its stages until the body passes 250).
  After P3-5: `G-CS-SHAPE` `shape: 0 0 0 0 0 7 0 0 0 0`; `G-CS-EXTERN` `extern: 447 functions, 1 only in their own
  file` (still `ozni_sema_limit_diag_at`, P5-3's); `G-CS-SURFACE` `surface: 0 0 0 0 0`; `G-CORE-LAYERS` `layers: 93
  files, 4562 edges, 0 findings, 0 malformed`; `G-CS-TIME` `speed: 3 items, 0 failed`. The sizes: `call.c` 927 lines,
  `dish.c` 1,080, `ir_out.c` 465, `plan_out.c` 671, `sched.c` 1,461, `plan.c` 1,490.
- **Found by P3-4.** The checks that followed the schedule in `eval_entry` (`ozni_sema_wrap_entry`,
  `ozni_sema_no_plating`, `ozni_sema_level_assumptions`, `ozni_sema_finish_entry`) narrate and report diagnostics
  only. They make no estimate request, add no unstated time, tick no step and do not set `limit_hit`, and the second
  `settle_estimates` found nothing to settle. A harness build of P3-4's parent (`9f97a77c`) checked this with `abort()`
  in two places. The first was where any of the steps used, the count of requests, the count of unstated times or
  `limit_hit` changed between the first of those checks and the end of `ozni_sema_finish_entry`. The second was where
  a request or an unstated time was still waiting at the second `settle_estimates`. Run through the comparison over
  `tests/golden`, `samples` and `renderers/test/inputs`, it gave 0 aborts (`compare: 2922 contexts, 87271 runs, 0
  differ, …`). A control with the first mark taken before the schedule aborts on `tests/golden/limits/steps-exact`
  (exit 134). The schedule reads the diagnostics only from the count it starts at (`ozni_sema_schedule_entry`'s and
  `schedule_unknown`'s `from`), so a check's diagnostic moved before it is neither cut nor lowered, just as it was not
  after it. The heading `recipe NAME` is written just before the requirements. The outputs and the schedule share one
  test of the entry, the local `shown`. After P3-4: `G-CS-ORDER` `order: 29 calls, 1 late` (`ozni_limit_steps`,
  §4.9); `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `run.c` 194
  lines.
- **Found by P3-4's breaks (§5.3, S1 order).** A diagnostic reported between the two runs of `schedule_unknown`
  (`ozni_sema_diag(s, OZNI_D_ASM_unlimitedEquipment, …)` after the first truncation) makes `G-CS-SAME` fail: 2,906
  `differ:` lines, the first `tests/golden/actiondef/joins-timed.ozen | check.estimates-off`. Two diagnostics at one
  position and code reported in the other order do not, when their arguments differ. Reversing the loop of
  `ozni_sema_check_soil`, which reaches `tests/golden/safety/soil-served.ozen` (two `SAF007 soilServed` at each of
  four positions), gives `0 differ`, because the render sorts by the arguments too (§3, "Diagnostics'
  order") and no output shows the order of creation. So the break of S1's order row needs two diagnostics that are
  equal in file, start, code and arguments (they differ in the end or the trail), or the row says that the
  comparison shows the order only through the sort's key.
- **Found by P4-1.** The text key of a cut held more than the label and the arguments: each input's divisor (the
  `/half` after a reference; the `.N` of a part was dropped with the `%N`), each input's type with its state as
  `ozni_sema_put_food_type` prints it, the `until=` text, the requirements, the time where no time slot was left
  (the estimates later write the times of a slot's node, which the text never held) and `; unattended`. The IR held
  the inputs' types only inside the node's text, so `ozni_sema_ir_put_ref` now interns each input's type into a table
  beside the IR's inputs (`irb.input_types`, one row per row of `graph.inputs`), and the identity (`cut_id`,
  `same_cut` in `plan.c`) compares the label, the inputs' divisors and types, `ir_meta`'s arguments and unstated
  arguments (`ir_args`), the until mark's axis and value, the requirements' texts, the time when there is no slot,
  and `unattended`. The 512-byte condition is the range start's: `text_key_len` counts the bytes the text key held
  (the label and the node's text without its `%N` references and its output) and gives no identity at 512 or more.
  `stovetop` is a mode of the trait `HeatSource` (`modes: stovetop, oven, microwave, toaster`), not a value of an
  axis or an enum, so `scripts/check-lang-items.py` now reads a trait's `modes:` as its values (cases first:
  `a mode of a trait`, `a literal that names a mode of a trait`, `a value row that is no mode of the trait`), and the
  row is `OZNI_LANG(stovetop, value, HeatSource, …)` (a `value` row is not a reserved name, which a `builtin` row
  would be); `lang-items: 95 rows`. The burner is a `HeatSource` requirement whose type arguments are one
  alternative of one bare argument `stovetop`; `ozni_sema_after_head` lost its only caller and was removed. The
  wash food is `wash_food` (the type and the lowest doneness, `NONE` for the type alone), carried to the scheduler as
  `ozni_sched_food` (`schedule.h`) and printed by `plan_out.c`'s `put_json_food` as `TYPE/STATE`, `TYPE/-` or `TYPE`.
  The keys' harness (a scratch build with `cut_key`, the text burner and `food_key` computed beside the new forms,
  aborting where two cuts compared equal one way and not the other, a node got a key one way only, the burners
  differed, or the printed pair differed from the text key): 0 aborts over the comparison's inputs (2922 contexts,
  87271 runs) and D7's mutants (mutants: 540 cases, 6148 mutants; 21183 contexts, 286454 runs). A control with the
  arguments left out of the identity aborts in 367 runs of `tests/golden` and `samples`. After P4-1: `G-CS-SAME`
  `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CS-SHAPE` `shape: 0 0 0 0 0
  0 0 0 0 0`; `G-CS-EXTERN` `extern: 446 functions, 1 only in their own file` (still `ozni_sema_limit_diag_at`,
  P5-3's); `G-CS-SURFACE` `surface: 0 0 0 0 0`.
- **Found by P4-3.** The 16 loops of §3's "Writers" were where §3 lists them, under the names of P2-2's files
  (`dish.c`'s even choice, `ir_record.c`'s `ozni_sema_step_ref`, `levels.c`'s and `limits.c`'s `static decimal`,
  `parse.c`'s node and nesting limits, `plan.c`'s `unit_label` and `put_count`, `resolve.c`'s input size (two
  loops), fuel and depth limits, `sema.c`'s `ozni_sema_limit_diag_at` and `serve.c`'s three counts of vessels, whose
  division is in the head of a `for`). Each calls `ozni_u64_digits(char out[20], uint64_t v)` (`buf.c`, returning
  the count as `uint32_t`), which `ozni_buf_putu` uses too; `decimal` (twice) and `put_count` are gone, every buffer
  holds 20 characters (gcc's array-parameter check wants the 20 the prototype names), a count the range start cast to
  `uint32_t` keeps its cast, and `limits.c` and `parse.c` include `buf.h`, which no header of theirs reached. The
  fraction digits are in `units.c` (`:122`, `'0' + (frac / sc) % 10`), not `sema.c`. `put_json_name` (`ir_out.c`)
  became the extern `ozni_out_json_name`, declared in `sema_int.h`'s group of `ir_out.c`, and `record_out.c`'s
  `json_name` and its six calls went to it. `G-CORE-WRITERS` (`scripts/rules_core.py writers`, gate `lint`) finds
  `ozni_out_json_name` among the `.c` files of the output layer of `scripts/layers.txt` and compares every other
  function of that layer with it as tokens, the names of the parameters and of the locals replaced by their order of
  appearance and the string literals kept (so a writer of `""` for no name is not a copy); and it reads every tracked
  `.c` and `.h` file of `core/src` but `buf.c` for a function that stores `'0' + V % 10` and divides `V /= 10`. At
  P4-3's parent it reports the 16 loops (`16 of 71`) and no `ozni_out_json_name`; after P4-3 `writers: 163 items, 0
  failed` (1 definition, 91 other functions of the output layer, 71 files) in about 0.15 s. After P4-3:
  `G-CS-SAME` ``compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed``; `G-CS-SHAPE` `shape: 0 0 0 0 0 0 0 0 0 0`; `G-CS-EXTERN` `extern: 450 functions, 1 only
  in their own file` (the two new extern functions; still `ozni_sema_limit_diag_at`, P5-3's); `G-CS-SURFACE`
  `surface: 0 0 0 0 0`.
- **Found by P5-1.** `G-CORE-SIZE` (`scripts/rules_core.py size`, gate `lint`) reads the tracked `.c` files of
  `core/src` and `cli/src` (50 at P5-1), counts each file's lines as `wc -l` does but with a last line that has no
  newline counted too, and fails on a file over 2,500 lines, with no list of exceptions; before its summary it prints
  `info  the longest file: core/src/parse.c, 2442 lines` and `info  the longest function: decl of core/src/parse.c,
  211 lines` (58 lines of room in `parse.c`, which had 2,461 at the range start). A function's span is the one of
  `c_functions` (`writers`) over the file with its comments, strings and character literals blanked: with
  `code_of`'s default, which keeps character literals for `writers`' digit pattern, `cli/src/sarif.c`'s `'{'` (`:97`)
  opened a block, and `parse` there read as 284 lines instead of 74 and was named the longest function. `writers`
  reads only `core/src`, whose one pair of brace literals (`bundle.c:712`, `:715`) is balanced, so its spans are right
  today; a lone `'{'` in a file of `core/src` would stretch them. The row's detail pattern adds `^info ` to
  `^FAIL |^      \| `, so a failure shows the two longest beside the file over the cap. The lint takes about
  0.24 s (best of 3, under a load average near 27). `scripts/test-rules-core.sh` gained `size-ok` (a file of 2,500
  lines and the two `info` lines), `size-brace-literal-ok`, `size-over` (2,501 lines), `size-over-no-newline`,
  `size-over-cli`, `size-other-files-ok` (a header and a `.c` file of `tests/` of 3,000 lines) and
  `size-empty-input`; at P5-1's parent the 12 checks of these cases fail (`rules_core.py` has no `size`) and the
  other 234 pass (246 cases, 12 failed). S48's break, the lines counted from line 2, fails `size-ok`'s file line,
  `size-over`, `size-over-no-newline` and `size-over-cli`'s shown line (12 cases, 5 failed); put back, they pass.
  After P5-1: `G-CORE-SIZE` `size: 50 items, 0 failed`; `G-CORE-SPEED` `speed: 3 items, 0 failed`;
  `G-CS-LINT-TIME` `lint-time: ok` (`scripts/goals.sh --lint` `lint: 55 goals, 10067 ms` on one run at a load average near 11; at a load near 27, while another gate ran, 20.8 s, so the 10 s budget is not met under load); `G-CORE-SIZE` alone 0.12 s at the lower load.
  §5.2 and §7 at P5-1: - §5.2's row of P5-1: "`scripts/test-rules-core.sh`: `size-ok`, `size-brace-literal-ok`,
  `size-over`, `size-over-no-newline`, `size-over-cli`, `size-other-files-ok`, `size-empty-input` (D12)". - §7's
  files of P5-1 are as listed.
- **Found by P4-4.** P3-1 had already made the narration the check's part `narration` (an `ozni_buf`,
  `part:narration	check`): the check's writers (`ir_record.c`, `eval.c`, `serve.c`, `dish.c`) append to it under
  `ozni_sema_narrating`, `ozni_sema_begin_entry` and `ozni_sema_end_entry` (`entry.c`) make, discard and reset it,
  and `run.c` alone reads it, at the end of `eval_entry`, into the driver's buffer when `steps` is asked. So P4-4
  changed no code: the rule `write` already counts the address of a part (`&s->narration`) and an assignment through
  it (`s->narration.len = 0`) as writes, and the rule `reach` lets the output and the driver name a part of the check.
  `scripts/test-check-layers.sh` gained the cases of a part held by value, which no case had: `write-narration` and
  `write-narration-driver` fail, `narration-check-ok` and `narration-print-driver-ok` pass (66 cases); they pass at
  the parent as well, as characterization cases of S46. The rules do not refuse an output file that reads
  `s->narration` and prints it into its own buffer: "only `run.c` prints it" holds by the code (`git grep -n
  narration -- core/src` names `run.c` alone outside the check), not by a rule; a rule for it would name one part and
  one file, the form of an exception that the layer check does not take (`docs/gates.md`). §4.4's table, the 12
  parts and `scripts/layers.txt`'s `part:` lines are unchanged. After P4-4: `G-CORE-LAYERS` ``layers: 94 files, 4616 edges, 0 findings, 0 malformed``;
  `G-CS-SAME` ``compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed``; `G-CS-TIME` ``build` 0.029 s (v0.9.0 0.027 s), `output-contains` 0.013 s (0.013 s), the 80 chains 0.070 s (0.069 s)`.
  §5.2 and §7 at P4-3 and P4-4: - P4-3: "`scripts/test-rules-core.sh`: `writers-ok`, `writers-json-name-copy` (the range start's `json_name`),   `writers-json-name-missing`, `writers-digits`, `writers-digits-for`, `writers-buf-ok`, `writers-fraction-ok`,   `writers-two-functions-ok`, `writers-empty-input`". - P4-4: "`G-CORE-LAYERS` with `narration` a part (D14); `scripts/test-check-layers.sh`: `write-narration`,   `write-narration-driver`, `narration-check-ok`, `narration-print-driver-ok`". - P4-3 gains `docs/gates.md` (the goal) and `core/src/sema_int.h` (the prototype of `ozni_out_json_name`). - P4-4: `scripts/test-check-layers.sh` only; no file of `core/src` changed.
- **Found by P4-2** (the confirmation of §3.1, at `a667e2b1`): 191 string literals of 24 `.c` files of `core/src`
  equalled a field's name (`defcheck.c` 30, `parse.c` 23, `ledger.c` 19, `state.c` 18, `resolve.c` 13, `food.c` 11,
  `estimate_check.c` 9, `keys.c` 9, `defs.c` 7, `lex.c` 7, `plan.c` 7, `estimate.c` 6, and 12 files with 1 to 5); as
  arguments, of `child_named` 15, `field_on` 14, `field_first` 14, `str_is` 13, `str_eq` 10, `field_names` 5,
  `ozni_sema_child_section` 5, `ozni_sema_section_field` 6, `kind_prop` 4, `ref_child` 3, `ozni_strcmp` 3,
  `written_doneness` 2, `dish_field` 2, `ozni_sema_food_prop` 2, and one each of `field_string`, `un_field`,
  `same_members`, `ozni_sema_part_prop` and `ozni_sema_entry_field`; the rest are `parse.c`'s `at_kw` and `word`, the
  checkers' own `is` and `key`, and initializers. The readers of the tables were `defcheck.c`, `estimate_check.c`
  and `keys.c` (the C macros), `scripts/rules_core.py` (`duplicates`, B1's lint, and `unread-fields`) and
  `scripts/check-tables.py` (which did not read them before); `scripts/check-lang-items.py` reads a `.def`'s
  literals, which the identifier column does not add to; `scripts/rules_docs.py` and `tools/refgen` read neither
  table. The identifiers are a seventh column (`OZNI_FIELD(OWNER, NAME, SORT, TYPE, INSIDE, REPEAT, ID)`), so the
  readers that match the first columns kept working. A file of the check may not include `estimate_fields.def`
  (analysis), so the identifiers are two enums with the one prefix `OZNI_F_`: `ozni_field_id` (`fields.h`, a new
  header of the check) and `ozni_est_field_id` (`estimate.h`), with `ozni_field_name` (`defcheck.c`'s table) and
  `ozni_est_field_name` (`estimate_check.c`'s), and `FIELD(ID)` and `EST_FIELD(ID)` for a function that takes any
  name. `ozni_sema_entry_field` and `ozni_sema_options_field` read the fields of a kitchen entry's spec and of
  `Options`, which the tables do not hold (`plan.c`'s `"washTime"` of an entry is not `kind.props.washTime`), so they
  keep their names and are not accessors of `G-CORE-FIELD-NAMES`. Two comparisons used a field's word for another
  thing: `resolve.c`'s bundle fields `std` and `estimates`, the library's packages, now read from one table with the
  reserved names (`library_packages`), and `record.c`'s `@source` arguments `kind` and `location`, given
  `FIELD(source_kind)` and `FIELD(source_location)`. An accessor reads a field by its name, so a property read on an
  ingredient or its part (`ozni_sema_food_prop`) takes the ingredient's row and finds the part's row of the same name;
  `G-CORE-UNREAD-FIELDS` counts a row read when its name is a literal or the identifier of a row of that name is
  named (`OZNI_F_ID`, `FIELD(ID)`, `EST_FIELD(ID)`), and the ledger rule's `density` pattern matches an identifier.
  After P4-2: `G-CORE-FIELD-NAMES` `field-names: 88 items, 0 failed` (58 names, 30 files); `G-CORE-TABLES` `tables:
  12 tables, 199 rows, 0 differences`; `G-CORE-UNREAD-FIELDS` `unread-fields: 156 items, 0 failed`; `G-CS-EXTERN`
  `extern: 448 functions, 1 only in their own file`; `G-CORE-LAYERS` `layers: 94 files, 4589 edges, 0 findings, 0
  malformed`.
  The confirmation of §3.1 for P4-1 is the harness; the task also changed `scripts/check-lang-items.py` and
  `scripts/test-check-lang-items.sh` (§7's files for P4-1 gain them, and `core/src/ir_record.c`, `core/src/entry.c`,
  `core/src/sema_int.h`, `core/src/sema.c`, `core/src/schedule.h`, `core/src/sched.c`, `core/src/plan_out.c`).
  §7's files for P4-2 gain `core/src/fields.h`, `core/src/estimate.h`, `core/src/estimate_check.c`, `core/src/keys.c`,
  `core/src/defcheck.c`, `core/src/resolve.c`, `core/src/bundle.c`, `scripts/layers.txt` and `docs/gates.md`.
- **Red-first**: `scripts/check-red-first.sh` (`G-REPO-RED-FIRST`) reads the expected files a commit adds
  (`:17`–`:35`: goldens' `.out`, samples' `expect.yaml`, the renderer's tests, `tests/cli/*.sh`, `tests/props/*.py`
  and new lines of `tests/cli/flag-cases.tsv`), not the cases added to a `scripts/test-*.sh`; a line of
  `scripts/red-first-exceptions.txt` excuses a commit (`:63`–`:104`) and is stale once the commit is an ancestor of a
  newer `v*` tag.
- **The layer check**: `layers: 80 files, 3913 edges, 0 findings, 0 malformed` in 0.35 s; its rules are the
  writing's (`dir`, `diag`, `est`, `own`, `at`, `ask` and `calls`; `scripts/deciders.txt`, one line). `scripts/goals.sh
  --lint` runs 51 goals in 6.8 s (Q12's budget is 10 s).
- **Timings** (best of 5, `scripts/build-plain.sh`'s build of `HEAD`): `check tests/golden/menus/output-contains.ozen`
  0.0122 s (exit 1: the golden expects errors); `build` in `samples/T1` 0.0290 s; `check` of §5's generator with 10,
  20, 40 and 80 chains 0.0135 s, 0.0186 s, 0.0350 s and 0.0711 s (exit 0), and with 160 chains 0.1381 s (exit 1,
  `MAC001`); `v0.9.0`'s build takes 0.0689 s on the 80 chains (exit 0), which `G-CORE-SPEED` compares with (D20).
  `G-CORE-SPEED` (`scripts/rules_core.py speed`, CI `gate`) times `build` of `samples/T1` and `check` of
  `output-contains` on the previous `v*` tag's build and `HEAD`'s, best of 5, and wants at most 1.5 times the tag's
  plus 0.01 s and the same exit statuses (`speed: 2 items, 0 failed`).
- **Order-dependent steps** beside the diagnostics' sort: `schedule_unknown` cuts the table after `from` and runs
  again (`plan.c:1273`–`:1320`), a fix is attached to the last diagnostic (`state.c:1006`–`:1010`), the ledger decides
  by a table's count before and after (`ledger.c:290`, `:324`, `:395`–`:398`, `:608`), and `limit_hit` stops what
  follows (`limits.c:42`–`:51`); the out-of-memory output is the `MAC004` line alone in every mode, since `check.c`
  discards the partial output when an allocation fails (`:118`).
- **Other gates the split meets**: the pre-commit hook refuses more than 30 commits not pushed
  (`.githooks/pre-commit:10`); `G-CORE-OOM` fails each allocation of every golden in turn and wants 0 failures, not
  a number of points; `tests/golden/diag/out-of-memory.ozen` fails the third allocation (`--fail-alloc-at 3`).
- **The comparison**: `scripts/compare-outputs.py` runs about 40 paths per context (`:25`–`:86`); against itself at
  the range start it runs 2,916 contexts and 87,107 runs (`compare: 2916 contexts, 87107 runs, 0 differ, 0 allowed, 0
  stale, 0.0% allowed`). An input missing from `--base-inputs` is run by both builds on `HEAD`'s copy (`:569`–`:570`,
  `:590`–`:599`).
- **The safety sweep** (D7): `scripts/safety-sweep.py --ozen BUILD [--kinds K,...] [-j N]` (`G-CORE-SAFETY-SWEEP`,
  CI `checks`) makes its mutants in a temporary folder that it deletes, one mutant at a time, and has no option to
  write them; its functions `cases`, `copy_case`, `Std`, `Sweep.measure` and the table `KINDS` give the cases and
  the mutants. At the range start it makes 6,132 mutants of the 539 cases that show a safety judgement
  (`safety_sweep: 539 cases, 6132 mutants, 0 silent, 0 excused, 2615 closed`, 11 s); `G-CS-MUTANTS`' block (§5)
  writes the same 6,132 and compares them in 21,151 contexts and 285,782 runs, 4 min 46 s on 16 threads.
- **The plan's goals at the range start** (§5's blocks on `42d8f915`, the comparisons against themselves):
  `G-CS-SHAPE` `shape: 1 1 6 18 1 7 9 0 14 5`; `G-CS-EXTERN` `extern: 327 functions, 12 only in their own file`;
  `G-CS-ORDER` `order: 33 calls, 22 late` (one call more than at writing, `ozni_project_is_entry`, which comes before
  the heading): the heading `recipe NAME` is written first (`run.c:58`–`:63`), which makes the 14 calls after it late
  (13 checks and the first `settle_estimates`), and the other 8 are `ozni_sema_schedule_entry`, `ozni_limit_steps`,
  `ozni_sema_wrap_entry`, `ozni_sema_has_serve`, `ozni_sema_no_plating`, `ozni_sema_level_assumptions`, the second
  `settle_estimates` and `ozni_sema_finish_entry`; `G-CS-MOVE` from `HEAD` to `HEAD` and from `HEAD~3` `move: 1394
  functions, 0 renamed, 0 changed, 0 lost, 0 added, 0 declarations differ` (from `74134b93~1` to `74134b93`, a commit
  of plan C: `3 changed, 1 lost, 1 added`); `G-CS-SAME` the comparison line above; `G-CS-MUTANTS` `compare: 21151
  contexts, 285782 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CS-TIME` (`G-CORE-SPEED`) `goal
  G-CORE-SPEED: pass`; `G-CS-SURFACE` `surface: 0 0 0 0 0`; `G-CS-PUBLIC` (`G-REPO-PUBLIC`) over `HEAD~5..HEAD`
  `goal G-REPO-PUBLIC: pass` (over an empty range it fails, "examined nothing", so it runs from P0-2 on);
  `G-CS-LINT-TIME` `lint-time: ok`.

### 3.1 To confirm at the start of a phase

- P0-1: that plan C has ended and the range start is `HEAD~1` of the commit that starts this plan; the map of §3
  retaken at the range start (sizes, the functions of `sema.c` by §4.3's rows with B1's, B2's and C's changes, the
  members of `struct sema` and their writers by file, the long functions, the tools that name `sema.c`), with §3,
  §4.3, §4.4 and D10 corrected where they moved; which of plan A's goals exist (`G-CORE-SPEED`, `G-REPO-PUBLIC`, the
  comparison's refusal of wide lines, the form of `scripts/red-first-exceptions.txt`), so that `G-CS-TIME`,
  `G-CS-PUBLIC` and D1 use them (D3); for D7, the interface of B2's sweep tool and whether it can write its mutants
  to a folder; that D7, D9, D12, D14, D16 and D20, decided on 2026-12-17, still fit the facts at the range start
  (D12's 2,500 lines against the longest file, D20's `G-CORE-SPEED` as plan A left it, D16's tables as B1 left them).
- P1-1: that inputs reach a cut whose text key is 511 and 512 bytes long and a wash mark whose `TYPE/STATE` is 256
  and 257 bytes long; a limit no input can reach gets no pin, and P1-1 writes in §4.6 that the condition is kept
  unreached.
- P2-2: the final table of functions to files (§4.3), and the names of static functions shared by two files at the
  range start (a rename must keep each name unique, or `G-CS-MOVE` counts a change).
- P3-1: each member's writers by file at the end of Phase 2, which fixes its part (§4.4); whether an output function
  reads a member of the driver's requests other than `out`.
- P3-4: which calls of `eval_entry` move without a difference (§4.9 lists the rest).
- P4-1: that the structured keys and the text keys agree on every input of the comparison (the harness).
- P4-2: the accessors and the literals of §3's count at the start of the task, and the readers of the field tables
  (`scripts/rules_core.py`, `rules_docs.py`, `tools/refgen`, `scripts/check-lang-items.py`, plan B1's lint) that an
  identifier column (D16) touches.

---

## 4. Behaviour

Nothing a user sees changes; §4 states the structure the plan reaches and the rules that hold it.

### 4.1 The pins (D3, D6, D7)

- **S1** Every output (standard output, standard error, exit status and the files written) of every path of
  `scripts/compare-outputs.py` on `tests/golden`, `samples` and `renderers/test/inputs` is the same at `HEAD` as at
  the range start, with no line allowed to differ (`G-CS-SAME`: `0 differ, 0 allowed, 0 stale`).
- **S2** S1 holds at the push of every phase gate, not only at the end.
- **S3** No file of `tests/`, `core/tests/`, `bindings/`, `renderers/`, `stdlib/`, `estimates/`, `phrases/`,
  `reference/`, `schemas/`, `spec/` or `tools/`, and not `VERSION`, is changed, renamed or deleted; the files added
  under `tests/golden` are the pins of S6.
- **S4** Of `core/`, only files of `core/src`, `core/CMakeLists.txt` and `core/README.md` change; the signatures of
  the `ozni_` functions the unit, OOM and fuzz tests call stay (`core/tests/unit/test_ir.c:31`'s `ozni_sema_run`
  among them), which the unchanged tests' build holds.
- **S5** Of `cli/`, only `cli/CMakeLists.txt` and the `#include` lines of `cli/src/main.c` change.
- **S6** Two pins are added before Phase 4 and pass at their parent, each on both sides of its limit:
  `sched/cut-key-long` (two identical cuts whose text key is 511 bytes, merged into one task, and two whose key is 512
  bytes, kept as two, as at the range start) and `wash/food-key-long` (wash marks of foods whose `TYPE/STATE` is 256
  bytes, keyed by type and state, and 257 bytes, keyed by the type alone, as at the range start); their expected
  outputs are the range start's, read against §4.6 before they are committed.
- **S7** (D7) The comparison of S1 holds on the mutants of plan B2's sweep (`G-CS-MUTANTS`).
- **S8** `build` in `samples/T1`, `check tests/golden/menus/output-contains.ozen` and, from P1-4, `check` of a
  generated recipe of 80 chains in two pots each take at most 1.5 times the previous `v*` tag's time plus 0.01 s,
  best of 5, with the same exit statuses, and the generated recipe exits 0 on both builds (`G-CS-TIME`, which is
  plan A's `G-CORE-SPEED`, D3, D20; L13).
- **S9** No commit message of the range, and no tracked file, names a path under a home folder or the review's
  folder (`G-CS-PUBLIC`, which is plan A's `G-REPO-PUBLIC` over the range, D3).
- **S53** S1 holds with both builds made by clang (`CC=clang`, `G-CS-SAME`) at the gates of Phases 3 and 5, and the
  goldens pass in the four configurations of `G-CORE-BUILD` (gcc and clang, release and sanitizers), so a read of a
  note left unset shows on a second compiler.

### 4.2 Subtraction and the include folders (D18)

- **S10** At the end, every extern function of `core/src/*.c` is used by a file other than its own (a `.c` file of
  `core/src`, `cli/src`, `core/tests` or `bindings`, or a header's macro or `static inline` function), or is a
  function of the public header `core/include/ozen.h` (`G-CS-EXTERN`); P1-2 makes `static` the functions that stay
  in one file after §4.3's split and leaves the others, which §4.3 shares (`ozni_sema_limit_diag_at`).
- **S11** `ozen_lib` has no `PUBLIC` include folder but `core/include` (`G-CORE-INCLUDES`).
- **S12** The command, `ozen_unit`, `ozen_oom_test`, `ozen_stdcheck_test` and the fuzz targets name `core/src` as a
  `PRIVATE` include folder of their own, and no tracked build file (a CMake file, or a script of `scripts/`,
  `bindings/` or `.github/workflows/`) passes it as an include folder but `core/CMakeLists.txt`,
  `cli/CMakeLists.txt`, `scripts/build-configs.sh`, `scripts/build-plain.sh` and `scripts/rules_core.py`'s `nofloat`
  (`G-CORE-INCLUDES`).
- **S13** `scripts/build-plain.sh` builds the range start and `HEAD` (`G-CS-SAME` runs both), and
  `scripts/build-configs.sh` builds the four configurations (`G-CORE-BUILD`).
- **S14** `G-CORE-INCLUDES` fails on `PUBLIC src`, on a third build file passing `core/src` as an include folder,
  and on a `core/CMakeLists.txt` with no `ozen_lib`, and passes on `nofloat`'s `-Icore/src` (its self-tests
  `includes-public`, `includes-third`, `includes-no-lib`, `includes-lint-ok`).

### 4.3 The files (D8)

| File | Holds | Functions (by their names at the range start; P2-2 gave 124 of them the prefix `ozni_sema_`) | Functions | Lines after P2-2 |
| --- | --- | --- | --- | --- |
| `sema.c` | the helpers every file of the check uses: interning, reporting a diagnostic and a limit, a request to the estimates, entering a node, the narration's predicate | `ozni_sema_after_head`, `ozni_sema_intern`, `ozni_sema_diag`, `ozni_sema_possible_since`, `diag_once_at`, `ozni_sema_est_request`, `narrating`, `ozni_sema_limit_diag_at`, `limit_diag`, `tick`, `enter`, `ozni_sema_diag_inside` | 12 | 125 (P2-3) |
| `units.c` | dimensions and units: the unit table, rational literals, quantities and their dimensions, the check of a written value against its type | `rat_parse`, `ival_parse`, `ozni_sema_ival_mul`, `ozni_sema_dim_index`, `ozni_sema_put_rat`, `ozni_sema_put_dims`, `ozni_sema_dimensionless`, `ozni_sema_put_qty`, `put_rat_arg`, `ozni_sema_put_qty_arg`, `dim_name_text`, `unit_for`, `unit_lookup`, `unit_path`, `ozni_sema_unknown`, `qty_of`, `stack_unit`, `report_cycle`, `unit_resolve`, `ozni_sema_build_units`, `typed_qty`, `range_bound`, `dim_type`, `ozni_sema_check_dim`, `check_qty`, `word`, `written_sort`, `sort_mismatch`, `not_quantity`, `optional_type`, `std_decl`, `allergen_kind_type`, `diner_type`, `fixed_since`, `fixed_at`, `check_value`, `qty_site` | 37 | 832 |
| `food.c` | foods and kinds: types, traits, parts, `contains`, food parameters and their sums and joins, whether a kind has a type | `ozni_sema_find_def`, `mod_at_node`, `mod_of_file`, `callee_name`, `ozni_sema_find_from`, `defined_anywhere`, `ozni_sema_section_field`, `food_new`, `ozni_sema_food_copy`, `ozni_sema_put_food_type`, `ozni_sema_put_value`, `allergen_text`, `put_food_line`, `ozni_sema_child_section`, `is_part_node`, `part_lookup`, `collect_parts`, `ozni_sema_part_is`, `ozni_sema_prop_at`, `part_prop`, `contains_prop`, `decl_prop`, `cand_prop`, `ozni_sema_food_prop`, `inherit_traits`, `add_contains_traits`, `gather`, `ozni_sema_amount_sum`, `combine`, `join_inputs`, `food_ref`, `ozni_sema_food_param`, `food_inside`, `ozni_sema_food_list_param`, `ozni_sema_food_optional_param`, `ozni_sema_output_param`, `ozni_sema_decl_has_trait`, `food_new_in`, `push_cand`, `set_cands`, `food_alias`, `food_typed`, `type_field`, `ozni_sema_value_qty`, `base_type`, `ozni_sema_kind_has`, `ozni_sema_quantity_param` | 47 | 1090 (P2-3) |
| `ir_record.c` | the IR of a step: nodes, slots, step references, the steps' records | `step_ref`, `record_step`, `ir_add`, `ir_text`, `ozni_sema_cont_of`, `name_after`, `meta_push`, `ir_source`, `ir_put_ref`, `heat_level`, `heat_of`, `takes_in`, `takes_time`, `ozni_sema_put_time`, `time_slot`, `ir_put_uses`, `ir_simple`, `ir_record_call`, `small_tool`, `assume_small`, `ozni_sema_rslot_add`, `ir_number`, `param_has_default`, `none_default`, `arg_origin`, `rslot_call` | 26 | 609 |
| `ledger.c` | (existing) gains the tracking of values: binding, use, consumption, the items that end | `lookup_local`, `bind`, `first_name`, `amount_left`, `insufficient`, `list_new`, `list_push`, `use_food`, `consume`, `report_ended_items`, `track`, `add_once`, `add_derived` | 13 | 1317 (1,175 before) |
| `allergen.c` | the allergens of foods and declarations | `allergen_written`, `decl_allergens`, `add_allergen_kind`, `add_decl_allergens`, `add_allergen`, `food_allergens`, `ozni_sema_food_allergen`, `ozni_sema_allergen_req`, `collect_allergens`, `plate_allergens` | 10 | 148 |
| `config.c` | kitchens and options: their entries, calibration, the schedule's level | `spec_search`, `spec_for`, `entry_states`, `ozni_sema_entry_field`, `ozni_sema_options_field`, `entry_kind`, `check_entry`, `entry_section`, `ozni_sema_check_kitchens`, `add_entry`, `entry_loaded`, `load_kitchen`, `config_decl`, `ozni_sema_block_value`, `diner_record`, `ozni_sema_diner_next`, `diners_all_records`, `ozni_sema_diners_list`, `diag_options`, `check_operand`, `refers_kitchen`, `unjudged`, `check_verdict`, `reported_check`, `report_check`, `run_checks`, `find_config`, `level_item`, `listed_twice`, `options_levels`, `options_estimates`, `level_field`, `check_levels`, `check_options`, `pickable`, `check_picks`, `other_field`, `options_diners_unknown`, `ozni_sema_setup_configs`, `ozni_sema_check_form` | 40 | 755 (P2-3) |
| `require.c` | an action's requirements: tools, vessels, volumes, the wash marks | `ozni_sema_eval_in`, `ozni_sema_req_met`, `variant_met`, `action_extends`, `push_req`, `push_uses`, `ozni_sema_variant_list`, `duration_params`, `food_raw`, `lowest_doneness`, `food_key`, `push_mark`, `std_allergen_dirt`, `dirt_marks`, `dirt_found`, `leaves_marks`, `wash_record`, `note_requirements`, `output_part`, `butcher` | 20 | 528 |
| `call.c` | calling an action: `call_action`, its arguments, its time and `until:` | `call_composite`, `std_enum`, `std_heat`, `uncovered_lid`, `heat_argument`, `uneven_addition`, `ozni_sema_enum_has`, `holding_kind`, `in_recipe_body`, `time_unstated`, `type_sort`, `sort_word`, `kind_word`, `value_name`, `definition_name`, `equipment`, `found_word`, `mention`, `refuse`, `sort_error`, `foods_fit`, `sort_fits`, `one_fits`, `call_action` | 24 | 814 |
| `eval.c` | evaluating expressions and blocks | `compare`, `divide_food`, `holds_food`, `food_arithmetic`, `eval_binary`, `sub_ref`, `make_tuple`, `amount_in`, `eval_split`, `counted`, `eval`, `ozni_sema_quantity`, `ozni_sema_reversed`, `ozni_sema_dims`, `ozni_sema_find`, `kitchen_read`, `eval_member`, `builtin_named`, `eval_builtin`, `eval_range`, `survey_evaluates`, `survey_node`, `survey`, `eval_inner`, `amount_dims`, `serving_count`, `take_cause`, `broken_walk`, `decl_cause`, `report_unknown`, `food_unknown`, `eval_ingredients`, `ozni_sema_label`, `tick_annotations`, `eval_scoped`, `kitchen_gap`, `leave_unevaluated`, `kitchen_skips`, `reported_in`, `reads_servings`, `servings_missed`, `closed`, `undecided`, `eval_if`, `count_of`, `eval_repeat`, `group_of`, `use_within`, `count_statement`, `statement_count`, `value_fits`, `count_error`, `failed`, `ozni_sema_eval_block` | 54 | 1409 |
| `serve.c` | serving: plates, waves, vessels, the servings | `put_serve_header`, `plate_annotations`, `ozni_sema_annotation_timing`, `ozni_sema_timing_of`, `plate_people`, `vessel_names`, `allocate_vessels`, `ir_main_wave`, `ir_wave`, `ir_plate`, `held_allergens`, `dish_vessel`, `plate_share`, `eval_serve`, `is_material`, `put_vessels`, `ozni_sema_has_serve`, `ozni_sema_wrap_plate`, `ozni_sema_no_plating`, `ozni_sema_wrap_entry`, `own_range`, `servings_type`, `literal_value`, `default_fits`, `count_qty`, `people_differ`, `people_error`, `ozni_sema_check_diners`, `ozni_sema_eval_param`, `prefixed`, `save_entry`, `restore_entry` | 32 | 853 |
| `dish.c` | dishes: `make`, `choose`, the alternatives | `made_from`, `ozni_sema_diag_once`, `ozni_sema_check_result`, `result_kind_fits`, `ozni_sema_dish_food`, `dish_operand`, `mass_key`, `weighed_key`, `dish_amount`, `dish_checks`, `dish_food_unknown`, `check_one_result`, `ozni_sema_check_recipe_output`, `ozni_sema_stands_alone`, `made_list`, `eval_make`, `eval_assemble`, `eval_buy`, `picks_type`, `ozni_sema_person_allergic`, `alternative_name`, `diner_pick`, `pick_error`, `eval_choose`, `ozni_sema_kind_is` | 25 | 1026 |
| `record.c` | the record checks (`--record`): source marks, positions, coverage | `ozni_sema_level_assumptions`, `ozni_sema_record_on`, `ozni_sema_servings_missing`, `ozni_sema_servings_origin`, `ozni_sema_not_recorded_kind`, `part_index`, `whole_text`, `line_range`, `ozni_sema_default_source`, `ozni_sema_declared_lines`, `ozni_sema_positions_of`, `supplied_fits`, `written_amount`, `supplied_kind`, `ozni_sema_supplied_reason`, `supplied_problem`, `ozni_sema_supplied_mark`, `mark_problem`, `makes_step`, `shares_position`, `name_diag`, `supplied_as`, `first_step_label`, `missing_positions`, `unknown_positions`, `ozni_sema_cover_lines`, `ozni_sema_line_refs`, `ozni_sema_not_recorded_at`, `ozni_sema_coverage_of`, `ozni_sema_check_coverage`, `ozni_sema_check_positions`, `ozni_sema_check_supplied_marks`, `ozni_sema_check_source_marks` | 33 | 605 |
| `decl.c` | the definition checks that need the check's state, behind `ozni_decl_check` (D19) | `takes_same`, `takes_type_of`, `check_takes`, `check_duration`, `check_durations`, `check_part_names`, `ozni_sema_load_rules`, `check_codes`, `unstated_arg_ok`, `unstated_ok`, `check_unstated`, `check_mark_targets`, `check_defaults`, `serve_listed`, `check_serve`, `check_serving`, `reversed_written`, `data_of_others`, `reversed_in`, `reversed_ranges`, `ozni_sema_check_definitions` | 21 | 578 (P2-3) |
| `entry.c` | which entries run, and the diagnostics reported once | `ozni_sema_entry_listed`, `entry_makes`, `ozni_sema_entry_reached`, `trail_order`, `said_order`, `sort_said`, `ozni_sema_report_once` | 7 | 154 |

The functions are the range start's 403 less `ozni_sema_length` and the collapsed wrapper (P1-2): 401, each placed
by the line of its head at the range start in the ranges of the writing's table; no function crossed a row.
File-scope types and data go with the one file that uses them, or to `sema_int.h` when two files use them (§3,
"Found by P2-1 and P2-2").

- **S15** Every function of the range start's `sema.c` is, at the end of P2-2, in exactly one file of the table,
  with the same declaration and body once the renames of D8 are applied, and every file-scope type, datum and macro
  of `core/src` is the same (`G-CS-MOVE` over P2-2's range: `0 changed, 0 lost, 0 added, 0 declarations differ`).
- **S16** Every move commit of P2-2 passes `G-CS-MOVE` against its parent, and passes the pre-commit lint.
- **S17** A function renamed by a move gains the prefix `ozni_sema_` and nothing else changes in its name; no macro
  or wrapper keeps the old name (`G-CS-MOVE` counts a wrapper as added, `G-CS-SHAPE` a macro of an old name).
- **S18** Each file of the table has its line `PATH<TAB>check` in `scripts/layers.txt` in the commit that adds it
  (`G-CORE-LAYERS`).
- **S19** After P2-2, `sema.c` has at most 800 lines, and no `.c` file of `core/src` or `cli/src` has more than 2,500
  (`G-CS-SHAPE`).
- **S20** `G-CORE-STATE` wants each function of `scripts/state-functions.txt` defined in `state.c` and in no other
  file of the check that includes `sema_int.h` (`keys.c` and `plan.c` define other functions of the same names),
  and its two other rules (no value argument named by a literal, but the name given to `ozni_sema_food_prop`; no
  call of a matcher's part but by the matcher) read every `.c` file of the check layer in `scripts/layers.txt`,
  which must list `state.c`; a state function defined in `units.c`, a value argument's literal in `call.c` and a
  call of a part in `eval.c` each fail it (self-tests `state-elsewhere`, `state-literal-other-file`,
  `state-matcher-part-other-file`, and `state-homonym-ok`, `state-literal-other-layer-ok`,
  `state-literal-food-prop-ok`, `state-not-of-check`).
- **S21** the same for `G-CORE-LEDGER` (self-tests `ledger-elsewhere`, `ledger-density-other-file`,
  `ledger-hazard-other-file`, and `ledger-density-other-layer-ok`, `ledger-not-of-check`).
- **S22** `scripts/check-tables.py` reads `conditions[]` from the one file of `core/src` that defines it and fails
  when none or two do (self-tests `conditions-other-file`, `conditions-two-files`).
- **S23** Each line of `scripts/unknown-exceptions.txt` that named `sema.c` becomes one line for each file that holds
  its text after the split (`*out = (ozni_qty){0};` in `units.c` and `food.c`, `s->servings = (ozni_qty){0};` in
  `serve.c` and `dish.c`, §3), and again when Phase 3 rewrites the text through a part (`s->eval.servings`) or moves
  it into `ozni_sema_begin_entry`; each line still excuses something (`G-CORE-UNKNOWNS`, plan A's check of dead
  lines).
- **S24** `core/README.md`'s table of layers names the files of §4.3, and neither `docs/gates.md` nor the comments
  of `scripts/state-functions.txt` and `scripts/ledger-functions.txt` name `sema.c` or say "either file"
  (`G-CS-SHAPE` `g`).

### 4.4 The parts of `struct sema` (D9, D10)

| Part (member) | Type | Layer | Defined in | Members |
| --- | --- | --- | --- | --- |
| `eval` | `sema_eval` | check | `sema_int.h` | `mod`, `file`, `scope`, `quiet`, `make_depth`, `broken`, `dry`, `trail`, `cframe`, `depth`, `in_decl`, `step_no`, `last`, `last_node`, `untracked`, `values`, `portions`, `reqs`, `variant_acts`, `hold_seq`, `kitchen_missed`, `servings`, `servings_bad`, `is_entry`, `entry_run`, `entry_is_recipe`, `entry_file`, `entry_node` (28; `failed`, which nothing read or wrote, is removed) |
| `unitset` | `sema_units` | check | `sema_int.h` | `dims`, `base_unit`, `units`, `unit_stack`, `unit_depth`, `deprecated_unit` |
| `config` | `sema_config` | check | `sema_int.h` | `kfile`, `knode`, `kentries`, `ofile`, `offile`, `onode`, `oflags`, `otfile`, `otnode`, `options_servings_bad`, `level` |
| `irb` | `sema_ir` | check | `sema_int.h` | `graph` (the member `ir`), `ir_base`, `ir_count`, `ir_meta`, `ir_args`, `ir_groups`, `choices`, `choice_opts`, `choice_no`, `decl_ings`, `group_key`, `wave_no`, `wave_names`, `ir_call_file`, `ir_call_node`, `allergens`, `until_marks`, `cont_marks`, `time_slots`, `input_types` (P4-1) |
| `recs` | `sema_record` | check | `sema_int.h` | `rslots`, `stmt_file`, `stmt_node`, `stmt_counts` |
| `asks` | `sema_requests` | check | `sema_int.h` | `est_requests`, `unstated_times`, `flow_request` |
| `plates` | `sema_plates` | check | `sema_int.h` | `plate_infos`, `plate_units`, `assemble_infos`, `wave_infos`, `vessel_used`, `use_limits`, `picks`, `small_seen` |
| `washing` | `sema_washing` | check | `sema_int.h` | `wrules`, `wmarks`, `wnodes` |
| `narration` | `ozni_buf` | check | `buf.h` | `narration` (D14) |
| `settled` | `struct sema_estimates *` | analysis | `estimate.h` | `est_done`, `estimated_steps` |
| `sched` | `struct sema_sched *` | schedule | `plan.h` | `time_done`, `unknown_time` |
| `outputs` | `struct sema_outputs *` | driver | `run.c` | `out`, `steps`, `requires`, `ir_print`, `schedule`, `record_print`, `ir_keep` |
| — (notes, D10) | `until_note`, `vessel_hint`, `alt_note`, `need_note` | check | `sema_int.h` | `attend`, `until_unknown`, `until_pending`, `until_request`, `until_axis`, `until_value`, `until_text`, `until_food`, `time_unstated`; `vessel_file`, `vessel_node`, `vessel_note`, `vessel_ok`; `alt_assigned`, `alt_diners`; `volume_bound`, `volume_missing`, `req_missing` |

P3-1 set each member's part by its writers at the end of Phase 2 (§3, "Found by P3-1"): no member that a layer to
the right writes is of the check but the results of §4.9 and the check's place, which the analysis and the schedule
now set through `ozni_sema_site_enter` and `ozni_sema_site_leave`, so the table stands with two corrections: `failed`
is gone, and the IR is the member `graph` of `irb`. `struct sema` holds `pr`, `c` and the 12 parts in the table's order, and nothing else since P3-2; the rule `parts`
(P3-3) holds it. The notes are `until_note` (`attend`, `unknown`, `pending`, `time_unstated`, `request`, `axis`,
`value`, `text`, `food`), `vessel_hint` (`file`, `node`, `note`, `ok`), `alt_note` (`assigned`, `diners`) and
`need_note` (`volume_bound`, `volume_missing`, `req_missing`), defined in `sema_int.h`. The part names are member
names of no other struct of `core/src`.

- **S25** The members of `struct sema` are `pr`, `c` and the 12 parts of the table, each once (`G-CORE-LAYERS`, rule
  `parts`).
- **S26** None of the 18 notes is a member of `struct sema` or of a part's type; each group is a struct of its own
  passed by pointer from the function that makes it to those that read it (`G-CS-SHAPE` `d`), and each read gives
  the value the member gave at the range start, nested calls included (P3-2's harness: the members kept beside the
  arguments in a scratch build that stops when they differ, run over the comparison's inputs and D7's mutants, 0
  stops; one line of the commit message).
  The vessel hint is shared by every evaluation under the block that owns it, so a nested block clears the hint of
  the statement around it (probe `cs/vessel-nested.ozen`); `ozni_sema_eval_in` starts a hint of its own.
- **S27** `sema_int.h` declares `struct sema_estimates`, `struct sema_sched` and `struct sema_outputs` and does not
  define them; `estimate.h`, `plan.h` and `run.c` define them, each once (`G-CS-SHAPE`).
- **S28** A file of the check that reads a member of `settled`, `sched` or `outputs` does not compile (P3-1's
  mutation: `s->sched->time_done` written in `eval.c` breaks the build; one line of the commit message).
- **S29** The output functions write to the buffer they are given as an argument; no file of the output layer
  names the part `outputs` (`G-CORE-LAYERS`, rule `reach`).
- **S30** `run.c` writes no member of a part of the check: an entry's start and end are `ozni_sema_begin_entry` and
  `ozni_sema_end_entry`, and the tables of a run are set up by `ozni_sema_init`, functions of the check
  (`G-CORE-LAYERS`, rule `write`).
- **S31** The rule `parts` fails on a member of `struct sema` not listed, a part listed twice, a part listed that is
  no member, a part's name that is a member of another struct of `core/src`, no `struct sema` found and no `part:`
  line (self-tests `parts-unlisted`, `parts-twice`, `parts-not-member`, `parts-name-shared`, `parts-no-struct`,
  `parts-none-listed`).
- **S32** The rule `reach` fails when a file of the check names `->sched`, and passes when a file of the schedule
  names `->irb` (self-tests `reach-right`, `reach-left-ok`).
- **S33** The rule `write` fails when `plan_out.c` assigns `s->config.level`, when `run.c` increments
  `s->irb.ir_count`, takes `&s->eval.values`, writes `s.unitset.dims =` or calls
  `ozni_table_truncate(s->asks.unstated_times, 0)`, and passes when `config.c` assigns `s->config.level` (self-tests
  `write-assign`, `write-increment`, `write-address`, `write-value-struct`, `write-table-call`, `write-own-ok`).
- **S34** The `ask` rule keeps its patterns of the context (`steps_json`, `record_json`) and drops its patterns of
  `struct sema`'s members (`fields`, `out`), and `G-CORE-LAYERS` prints no "found nowhere" line (self-test
  `ask-out-gone-ok`).
- **S52** The analysis and the schedule save and restore the check's place (`quiet`, `trail`, `mod`, `file`) only
  through `ozni_sema_site_enter` and `ozni_sema_site_leave`; no assignment of those members is in `plan.c` or
  `estimate_stage.c` (`G-CS-SHAPE` `i`). Their writes of results into the IR, the record and `unstated_times` are
  §4.9's list for plan F.

### 4.5 The order of `run.c` and the long functions (D11, D13)

- **S35** In `eval_entry`, between `ozni_sema_begin_entry` and `ozni_sema_end_entry`, each call to a function of the
  check comes before every call to a function of the analysis, the schedule or the output layer, each call of the
  analysis before every call of the schedule and the output, and each call of the schedule before every call of the
  output, except the calls §4.9 lists (`G-CS-ORDER`: the number of late calls equals §4.9's count). A direct write
  to a buffer (`ozni_buf_*`) counts as an output, and a `static` helper of `run.c` that `eval_entry` calls must be
  one `G-CS-ORDER` knows the stage of (`settle_estimates`, `write_schedule`), or the goal fails naming it.
- **S36** No function of `core/src` has a body longer than 250 lines (`G-CS-SHAPE`).

### 4.6 Strings to structure (D14 to D17)

- **S37** The identity of a cut is made from the IR node's label, action and arguments as values; `cut_key` and its
  text buffer are gone (`G-CS-SHAPE` `f`), and the new key and the text key agree on every input of the comparison
  (P4-1's harness, one line of the commit message).
- **S38** A cut whose range start text key holds 512 bytes or more gets no key, and one of 511 bytes keeps it:
  `sched/cut-key-long` passes unchanged.
- **S39** Whether a heated step is on a burner is decided by its heat source's mode compared with the language item
  `stovetop`, and agrees with the text comparison on every input of the comparison (P4-1's harness); no file of
  `core/src` holds `"stovetop>"` (`G-CS-SHAPE` `f`), and `G-CORE-LANG-ITEMS` holds the new item.
- **S40** The food of a wash mark is the pair of its type and its lowest doneness; when the type's length plus the
  state's plus 1 passes 256 bytes it keys the type alone, as at the range start (`wash/food-key-long` unchanged on
  both sides); `food_key` is gone (`G-CS-SHAPE` `f`).
- **S41** No string literal equal to the name of a row of `fields.def` or `estimate_fields.def` is an argument of a
  field accessor or of a text comparison (`str_is`, `str_eq`, `ozni_strcmp`) in a `.c` file of the check, analysis,
  schedule or driver layer outside `lex.c` and `parse.c` (`G-CORE-FIELD-NAMES`; self-tests `field-literal`,
  `field-literal-lex-ok`, `field-literal-keyword-ok` for `parse.c`'s `at_kw`, `field-literal-diag-arg-ok` for a
  diagnostic's argument, `field-literal-output-ok`).
- **S42** (D16) Each row of the two tables has an identifier made of its whole owner (dots as
  underscores) and its name, unique among the rows; `scripts/check-tables.py` refuses one that is not so made and two
  rows of one identifier (self-tests `field-id-mismatch`, `field-id-collision`), and the accessors take an
  `ozni_field_id`.
- **S43** `G-CORE-UNREAD-FIELDS` still reports a row that no code reads, after the literals become identifiers
  (self-test `unread-after-ids`).
- **S44** One function prints a name as JSON (`ozni_out_json_name`); a second function of the output layer with its
  body, its locals named otherwise, fails `G-CORE-WRITERS` (self-test `writers-json-name-copy`, written as the range
  start's `json_name`).
- **S45** No loop that stores `'0' + V % 10` and divides `V /= 10` is outside `core/src/buf.c`; one in `plan.c` fails
  `G-CORE-WRITERS`, and a fraction's digits (`sema.c:245`'s form) pass (self-tests `writers-digits`,
  `writers-buf-ok`, `writers-fraction-ok`).
- **S46** (D14) The narration is the check's part `narration`; only `run.c` prints it, and it is
  reset through `ozni_sema_end_entry` (`G-CORE-LAYERS`, rules `reach` and `write`).
- Corrections of S37 to S43 found by P4-1 and P4-2:
  - S37: "The identity of a cut is made from the IR node's label, its inputs' divisors and types, its arguments and
    unstated arguments (`ir_args`), its until mark, its requirements, its time where no slot was left and whether it is
    unattended, as values; `cut_key` and its text buffer are gone …" (the rest as written).
  - S39: "… compared with the language item `stovetop`, a value of the trait `HeatSource` (one of its `modes:`, which
    `scripts/check-lang-items.py` reads), and agrees …".
  - S41: drop `ozni_sema_entry_field` from the accessors named by D16 (it reads a kitchen entry's spec, §3 "Found by
    P4-2"); the self-tests are `field-literal`, `field-literal-accessor`, `field-literal-lex-ok`,
    `field-literal-keyword-ok`, `field-literal-diag-arg-ok`, `field-literal-output-ok`, `field-literal-other-word-ok`
    and `field-names-empty-input`.
  - S42: "… and the accessors take an `ozni_field_id` (or an `ozni_est_field_id` for `estimate_fields.def`, whose
    layer the check may not include)"; self-tests `field-id-mismatch`, `field-id-collision`, `field-id-missing`.
  - S43: "… a row is read when its name is a literal of the core or the identifier of a row of that name is named"
    (self-test `unread-after-ids`).
- Corrections of S44 to S46 found by P4-3 and P4-4:
  - S44: "… a second function of the output layer with its body, its parameters and locals named otherwise, fails
    `G-CORE-WRITERS` (self-tests `writers-json-name-copy`, written as the range start's `json_name`, and
    `writers-json-name-missing`)".
  - S45: "No function that stores `'0' + V % 10` and divides `V /= 10` is in a file of `core/src` but `core/src/buf.c`
    …; the fraction digits are `units.c`'s (`'0' + (frac / sc) % 10`) (self-tests `writers-digits`,
    `writers-digits-for`, `writers-buf-ok`, `writers-fraction-ok`, `writers-two-functions-ok`, `writers-empty-input`)".
  - S46: "… (`G-CORE-LAYERS`, rules `reach` and `write`; self-tests `write-narration`, `write-narration-driver`,
    `narration-check-ok`, `narration-print-driver-ok`). That no output file prints it is held by the code, not a rule
    (§3, "Found by P4-4")."

### 4.7 The definition checks (D19)

- **S47** The definition checks of the range start's `sema.c:8674`–`:9269` are in `decl.c`, and `ozni_sema_std` and
  `ozni_sema_run` call them only through `ozni_decl_check`, whose callers `scripts/deciders.txt` counts (2);
  `ozni_decl_check` is the only extern function of `decl.c` (`G-CS-SHAPE` `j`), and `ozni_sema_check_definitions`
  is gone (`G-CORE-LAYERS`, rule `calls`; `G-CS-SHAPE` `f`).

### 4.8 The gate and the cost (D12, D20, D21)

- **S48** (D12) `G-CORE-SIZE` fails on a `.c` file of `core/src` or `cli/src` longer than 2,500
  lines and prints the longest file and function (self-tests `size-over`, `size-ok`).
- **S49** (D20) `G-CORE-SPEED` times `check` of the generated recipe of 80 chains beside its two
  commands and wants it to exit 0 on both builds.
- **S50** Each lint the plan adds runs in under 1 s and exits 0, and `scripts/goals.sh --lint` stays under 10 s
  (`G-CS-LINT-TIME`).
- **S51** At the end, the plan's new lints are rows of `ci/goals.tsv` with the gate `lint`, and no row names
  `plan:plans/ozen-core-split.md`.

### 4.9 Left for plans E and F

Filled by the tasks: each step that would have changed an output, with the input of the comparison that shows it.
At writing it holds what D17, D19 and D21 leave. For plan E: the four string writers that escape differently
(`buf.c:48`, `:63`, `defs.c:16`, `plan_out.c:28`); the definition checks the two checkers make twice (`minDoneness`,
`defcheck.c`'s `lowest_doneness` to `min_doneness`, `:1607`–`:1704` at P2-3, and `ledger.c`'s `doneness_rank` to
`ozni_sema_min_doneness`, `:770`–`:860`; the defaults, `defcheck.c`'s `defaults`, `:645`, and `decl.c`'s `check_defaults`,
`:407`, which `ozni_decl_check` calls); the move of
`ozni_defcheck` out of `ozni_project_load`; the limits of 512 and 256 bytes kept by D15. For plan F: the results the
analysis and the schedule write into the check's parts (`estimate_stage.c:17`–`:31`, `:63`; `plan.c:1208`), after
which the rule `write` covers those layers too. P3-4 adds the calls of `eval_entry` that stay where they are, if
any; at writing `G-CS-ORDER` counts 22 late calls (§3), and the target is 0.

P2-3 (S47) changed no output and left nothing for plan E beyond D19's list: `ozni_decl_check` calls every check
of `decl.c` in the order `ozni_sema_check_definitions` called them, then loads the rules (`load_rules`) for a
project, which `ozni_sema_run` had done after `ozni_sema_check_kitchens`, `ozni_sema_setup_configs` and the
estimates' check; only `plan.c` reads the rules, and `G-CS-SAME` gives `compare: 2922 contexts, 87271 runs, 0
differ, 0 allowed, 0 stale, 0.0% allowed`. `ozni_defcheck` and `ozni_estimate_check` stay where they are called
(D19): the std's path in `check.c` (`ozni_defcheck`, `ozni_estimate_check`, `ozni_sema_std`) and the project's
(`ozni_defcheck` at the end of `ozni_project_load`, `resolve.c:1919`; `ozni_estimate_check` in `ozni_sema_run`
when the estimates are on).

P3-1 changed no output and left for plan F what the analysis and the schedule still write into the check's parts
after it (taken at the task's last commit with the same tool): the analysis (`estimate_stage.c`) writes the results
of the requests into `asks.est_requests` (`found`, `first`, `estimated`, `lowered`, through `ozni_table_at`), the
times of the IR's nodes and variants into `irb.graph` and `irb.time_slots` (`place_time`), and the origin
`RO_ESTIMATE` of a record slot into `recs.rslots` (`estimate_until`); the schedule (`plan.c`) truncates
`asks.unstated_times` (`ozni_sema_unknown_times`). Each layer writes its own part (`settled`, `sched`, `outputs`)
and, through `ozni_sema_site_enter` and `ozni_sema_site_leave`, the check's place; no other write of a part of the
check is in `estimate_stage.c`, `plan.c` or `run.c`.

P3-4 changed no output and leaves one call of `eval_entry` out of the layers' order: `ozni_limit_steps`
(`limits.c`, the check), which reports `MAC001` at the entry's name when the steps used pass the limit, comes after
`ozni_sema_schedule_entry`, because the schedule's own work counts in those steps (`sched.c`'s `*steps_used +=
work`). Called before the schedule, it misses that work: `tests/golden/limits/steps-unknown-time` (`check --entry
dinner --kitchen home --options today --estimates off --max-steps 100`) loses its `error MAC001 fuelExhausted
steps-unknown-time.ozen:12:6-12:12 args=["100"]` and exits 0 instead of 1. Called at the end of
`ozni_sema_schedule_entry` instead (the schedule calling a check, a call to its left; `plan.c` includes `limit.h`),
the outputs are the same (a scratch build of P3-4's last commit: `compare: 2922 contexts, 87271 runs, 0 differ, 0
allowed, 0 stale, 0.0% allowed`), and `eval_entry` would then have no call out of order. That is a change of `plan.c`,
outside P3-4's file, so it is left for plan E (decided at P3-4, 2026-12-19: D13 lets a call stay when §4.9 names it with its input). Every other call moved, one commit each, each at
`G-CS-SAME` `0 differ`: the heading to the outputs' stage; `ozni_sema_wrap_entry`, `ozni_sema_no_plating` and
`ozni_sema_level_assumptions` before the estimates; `ozni_sema_finish_entry` before the estimates, with the second
`settle_estimates` removed; the schedule before the outputs. `G-CS-ORDER` gives `order: 29 calls, 1 late`, so the
layer check gains no rule for the driver's order (D13).

P4-1 changed no output. The value identity of a cut no longer reads what the text key held by accident, which no
input of the comparison or of D7's mutants reaches (the harness): the output of a vague or unstated amount from
`[any amount]` or `[unstated]` up to the requirements (the text key kept it, since `[` ended the output), a `%`,
`" -> "` or `[` inside an argument's value or an until text, and the spacing of an until text (the identity compares
the until mark's axis and value). The burner reads the type arguments, so `HeatSource <stovetop>` written with a
space is a burner where the text was not. `g.on_burner` still asks whether the requirement's text starts with
`HeatSource`. The limits of 512 and 256 bytes stay as D15 keeps them (`text_key_len`, `wash_food_of`).

### 4.10 Where the code goes

| Part | Files |
| --- | --- |
| D6 | `tests/golden/sched/cut-key-long.*`, `tests/golden/wash/food-key-long.*` (new), `scripts/red-first-exceptions.txt` |
| D8 | `core/src/sema.c`, the new files of §4.3, `core/src/ledger.c`, `core/src/sema_int.h`, `scripts/layers.txt`, `scripts/rules_core.py` (`state`, `ledger`), `scripts/test-rules-core.sh`, `scripts/state-functions.txt`, `scripts/ledger-functions.txt`, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `scripts/unknown-exceptions.txt`, `core/README.md`, `docs/gates.md` |
| D9, D10, D13 | the files of the check, `core/src/estimate.h`, `core/src/estimate_stage.c`, `core/src/estimate.c`, `core/src/plan.h`, `core/src/plan.c`, `core/src/ir_out.c`, `core/src/record_out.c`, `core/src/plan_out.c`, `core/src/run.c`, `core/src/state.c`, `scripts/unknown-exceptions.txt` (the texts Phase 3 rewrites) |
| D14 | `core/src/ir_record.c`, `core/src/eval.c`, `core/src/serve.c`, `core/src/dish.c` (the narration's writers), `core/src/run.c` |
| D11 | `core/src/plan.c`, `core/src/call.c`, `core/src/plan_out.c`, `core/src/dish.c`, `core/src/sched.c`, `core/src/ir_out.c` |
| D15 | `core/src/plan.c`, `core/src/require.c`, `core/src/allergen.c` (the dirt mark, if B2 left it text), `core/src/lang_items.def`, `scripts/lang-items-allow.txt` if `G-CORE-LANG-ITEMS` asks |
| D16 | `core/src/fields.def`, `core/src/estimate_fields.def`, the files that read them, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `scripts/rules_core.py` (`field-names`, `unread-fields`), `scripts/test-rules-core.sh`, the other readers §3.1's P4-2 finds, `ci/goals.tsv` |
| D17 | `core/src/buf.c`, `core/src/buf.h`, the 16 loops' files, `core/src/ir_out.c`, `core/src/record_out.c`, `scripts/rules_core.py` (`writers`), `scripts/test-rules-core.sh`, `ci/goals.tsv` |
| D18 | `core/CMakeLists.txt`, `cli/CMakeLists.txt`, `scripts/build-configs.sh`, `scripts/build-plain.sh`, `scripts/rules_core.py` (`includes`; the comment of `:146`–`:147`), `scripts/test-rules-core.sh`, `ci/goals.tsv`, `core/README.md` |

| D19 | `core/src/decl.c`, `core/src/run.c`, `core/src/sema_int.h`, `scripts/deciders.txt`, `scripts/test-check-layers.sh` |
| D21 | `scripts/check-layers.py`, `scripts/test-check-layers.sh`, `scripts/layers.txt` (`part:` lines), `docs/gates.md`, `core/README.md` |
| D12, D20 | `scripts/rules_core.py` (`size`, `speed`), `scripts/test-rules-core.sh`, `ci/goals.tsv` (`size`), `docs/gates.md` |

---

## 5. Goals

`START` is the range start of §9. The commands run from the repository root, by hand, at the tasks and phase gates
of §6. `G-CS-SHAPE` prints one number per structural target; a task's done condition names the letters it brings to
0, and the last gate wants every number 0.

| ID | Command | Passes when |
| --- | --- | --- |
| `G-CS-LINT` | `scripts/goals.sh --lint` | exit 0, no `FAIL` line |
| `G-CS-PUSH` | `scripts/goals.sh --push-local` | `push-local: N goals, N passed, 0 failed, S not run`, and the `not run:` lines are those §9 records at P0-1 |
| `G-CS-CI` | the fifth block below | `ci: ok`; for a push of `plans/` only (`ci.yml` ignores `plans/**`), the `agents.yml` run of `HEAD` and the `ci.yml` run of the last commit outside `plans/` |
| `G-CS-SAME` | the first block below; at the gates of Phases 3 and 5 also with `CC=clang` in the environment (`scripts/build-plain.sh` reads `CC`) | exactly one line, `compare: N contexts, M runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed` (S1, S2, S6, S13, S38, S40, S53) |
| `G-CS-TIME` | `scripts/goals.sh --local G-CORE-SPEED` (plan A's standing goal, D3) | `goal G-CORE-SPEED: pass` (S8) |
| `G-CS-MUTANTS` | the sixth block below (D7): the comparison of `G-CS-SAME` over the mutants of B2's sweep in a scratch folder | a line `mutants: C cases, N mutants` and exactly one line `compare: …, 0 differ, 0 allowed, 0 stale, 0.0% allowed`, with no `differ:` line (S7) |
| `G-CS-SURFACE` | the second block below | `surface: 0 0 0 0 0` (S3–S5) |
| `G-CS-SHAPE` | the second block below | `shape: 0 0 0 0 0 0 0 0 0 0` at the last gate; each task names its letters (S17, S19, S24, S26, S27, S36, S37, S39, S40, S47, S52) |
| `G-CS-EXTERN` | the second block below | `extern: N functions, 0 only in their own file` (S10) |
| `G-CS-MOVE` | the third block below, with the two commits `A` and `B` | `move: N functions, R renamed, 0 changed, 0 lost, 0 added, 0 declarations differ` (S15–S17) |
| `G-CS-ORDER` | the fourth block below | no `unknown:` line, and `order: N calls, K late` with `K` the number of calls §4.9 lists (S35) |
| `G-CS-PUBLIC` | `OZEN_PUSH_RANGE="$START..HEAD" scripts/goals.sh G-REPO-PUBLIC` (plan A's standing goal, D3) | `goal G-REPO-PUBLIC: pass` (S9) |
| `G-CS-LINT-TIME` | the fifth block below | `lint-time: ok` (S50) |

```bash
CS=plans/ozen-core-split.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$CS")
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
git worktree add --detach "$w/start" "$START" >/dev/null

# G-CS-SAME (S1, S2, S6, S13, S38, S40, S53): the range start's build on its own inputs, HEAD's on HEAD's; nothing allowed
python3 -B scripts/compare-outputs.py --base-inputs "$w/start" "$w/base/ozen" "$w/new/ozen" \
  tests/golden samples renderers/test/inputs | grep -E '^(removed|stale|differ|compare): '

# G-CS-TIME is plan A's G-CORE-SPEED (the table above, D3)
git worktree remove --force "$w/start"
rm -rf "$w"
```

```bash
CS=plans/ozen-core-split.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$CS")
# G-CS-SURFACE (S3-S5): the folders the plan does not touch, the tests but the pins, core/ and cli/ outside their files
a1=$(git diff --name-only "$START" HEAD -- core/tests bindings renderers stdlib estimates phrases reference schemas \
  spec tools VERSION | wc -l)
a2=$(git diff --name-only --diff-filter=MDR "$START" HEAD -- tests | wc -l)
n=$(git diff --name-only --diff-filter=A "$START" HEAD -- tests ':!tests/golden/sched/cut-key-long.*' \
  ':!tests/golden/wash/food-key-long.*' | wc -l)
b=$(git diff --name-only "$START" HEAD -- core ':!core/src' ':!core/CMakeLists.txt' ':!core/README.md' | wc -l)
c=$(git diff --name-only "$START" HEAD -- cli ':!cli/src/main.c' ':!cli/CMakeLists.txt' | wc -l)
d=$(git diff -U0 "$START" HEAD -- cli/src/main.c | grep -E '^[-+]' | grep -vE '^(\+\+\+|---) ' | grep -vcE '^[-+]#include ')
echo "surface: $((a1 + a2)) $n $b $c $d"

# G-CS-SHAPE: a, a .c over 2,500 lines (S19); b, sema.c over 800 (S19); c, a body over 250 lines (S36); d, a note in
# struct sema or a part type (S26); e, the opaque parts' definitions (S27); f, the text keys and "stovetop>" (S37,
# S39, S40); g, sema.c or "either file" in docs/gates.md and the lists' comments (S24); h, a macro keeping an old name
# (S17); i, the check's place written in plan.c or estimate_stage.c (S52); j, the old definition check, and decl.c's
# extern functions other than one (S47)
a=$(for f in core/src/*.c cli/src/*.c; do [ "$(wc -l < "$f")" -gt 2500 ] && echo "$f"; done | wc -l)
b=$(( $(wc -l < core/src/sema.c) > 800 ))
body='import glob, re
F = re.compile(r"^(?!static\b|typedef\b|extern\b|struct\b|enum\b|union\b)(?:inline\s+)?[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)
A = re.compile(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)
T = re.compile(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"|'"'"'(?:\\.|[^'"'"'\\\n])*'"'"'", re.S)
def blank(p):
    return T.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), open(p).read())
def bodies(p, rx=A):
    t = blank(p)
    for m in rx.finditer(t):
        d, i = 0, m.end() - 1
        while True:
            d += {"{": 1, "}": -1}.get(t[i], 0)
            if d == 0:
                break
            i += 1
        yield m.group(1), t.count("\n", m.start(), i) + 1'
c=$(python3 -B -c "$body
print(sum(n > 250 for p in glob.glob('core/src/*.c') for _, n in bodies(p)))")
d=$(python3 -B -c 'import re
t = open("core/src/sema_int.h").read()
parts = re.findall(r"^(?:typedef\s+)?struct\s+sema(?:_\w+)?\s*\{(.*?)^\}", t, re.M | re.S)
notes = r"\b(attend|until_(unknown|pending|request|axis|value|text|food)|time_unstated|volume_(bound|missing)|req_missing|vessel_(file|node|note|ok)|alt_(assigned|diners)|until_note|vessel_hint|alt_note|need_note)\b"
print(sum(len(re.findall(notes, p)) for p in parts) + (0 if parts else 1))')
def() { grep -cE "^(typedef )?struct $1 \{" "$2"; }
e=$(( $(def sema_estimates core/src/estimate.h) != 1 || $(def sema_sched core/src/plan.h) != 1 ||
      $(def sema_outputs core/src/run.c) != 1 || $(grep -cE '^(typedef )?struct sema_(estimates|sched|outputs) \{' core/src/sema_int.h) != 0 ))
f=$(git grep -hcE '\b(cut_key|food_key)\b|"stovetop>"' -- core/src | awk '{s += $1} END {print s + 0}')
g=$(git grep -hcE 'sema\.c|either file' -- docs/gates.md scripts/state-functions.txt scripts/ledger-functions.txt | awk '{s += $1} END {print s + 0}')
h=$(git grep -hcE '^#[ \t]*define[ \t]+([a-z_][a-z0-9_]*)[ \t]+ozni_sema_\1\b' -- core/src | awk '{s += $1} END {print s + 0}')
i=$(git grep -hcE '(->|\.)(eval\.)?(quiet|trail|mod|file)[ \t]*([-+*/|&]?=[^=]|\+\+|--)' -- core/src/plan.c core/src/estimate_stage.c | awk '{s += $1} END {print s + 0}')
j=$(( $(git grep -hc 'ozni_sema_check_definitions' -- core/src | awk '{s += $1} END {print s + 0}') +
      $( [ -f core/src/decl.c ] && python3 -B -c "$body
print(int(len(list(bodies('core/src/decl.c', F))) != 1))" || echo 1) ))
echo "shape: $a $b $c $d $e $f $g $h $i $j"

# G-CS-EXTERN (S10): every extern function of core/src is used by another file (a .c file, or a header's macro or
# static inline function; a header's prototype is no use)
python3 -B -c 'import glob, re
F = re.compile(r"^(?!static\b|typedef\b|extern\b|struct\b|enum\b|union\b)[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)
T = re.compile(r"/\*.*?\*/|//[^\n]*|\"(?:\\.|[^\"\\\n])*\"", re.S)
P = re.compile(r"^(?![ \t])[^#;{}=]*\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*;", re.M)
files = glob.glob("core/src/*.[ch]") + glob.glob("cli/src/*.c") + glob.glob("core/tests/**/*.c", recursive=True) + glob.glob("core/fuzz/*.c") + glob.glob("bindings/**/*.c", recursive=True)
text = {p: T.sub(" ", open(p, errors="replace").read()) for p in files}
text = {p: (P.sub(" ", t) if p.endswith(".h") else t) for p, t in text.items()}
public = set(re.findall(r"\b(recipe_\w+)\s*\(", open("core/include/ozen.h").read()))
ext = [(p, m.group(1)) for p in sorted(glob.glob("core/src/*.c")) for m in F.finditer(text[p]) if m.group(1) not in public]
used = lambda p, n: any(re.search(r"\b%s\b" % re.escape(n), t) for q, t in text.items() if q != p)
alone = ["%s: %s" % (p, n) for p, n in ext if not used(p, n)]
print("\n".join(alone + ["extern: %d functions, %d only in their own file" % (len(ext), len(alone))]))'
```

```bash
# G-CS-MOVE (S15-S17): every function of A's core/src is in B's with the same declaration and body, and every
# file-scope type, datum and macro is the same, once the renames are applied: a name that gained the prefix
# ozni_sema_, and the lines "Renamed: OLD -> NEW" of the commit messages of A..B. A and B are a move commit's parent
# and the commit, or the ends of P2-2's range.
A=$1 B=$2
python3 -B - "$A" "$B" <<'PY'
import collections, re, subprocess, sys
F = re.compile(r"^(?:static\s+|inline\s+)*[A-Za-z_][\w \t*]*?\b([A-Za-z_]\w*)\s*\([^;{}]*\)\s*\{", re.M)
T = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
git = lambda *a: subprocess.run(["git", *a], capture_output=True, text=True).stdout
def parse(rev):
    funcs, decls = [], []
    for p in git("ls-tree", "-r", "--name-only", rev, "core/src").split():
        if not p.endswith((".c", ".h")):
            continue
        raw = git("show", "%s:%s" % (rev, p))
        kept = T.sub(lambda m: m.group(0) if m.group(0)[0] in "\"'" else re.sub(r"[^\n]", " ", m.group(0)), raw)
        t = T.sub(lambda m: re.sub(r"[^\n]", " ", m.group(0)), raw)
        rest, last = [], 0
        for m in F.finditer(t):
            d, i = 0, m.end() - 1
            while True:
                d += {"{": 1, "}": -1}.get(t[i], 0)
                if d == 0:
                    break
                i += 1
            head = re.sub(r"^(static|inline)\s+", "", " ".join(kept[m.start():m.end() - 1].split()))
            head = re.sub(r"^(static|inline)\s+", "", head)
            funcs.append((m.group(1), head + " " + " ".join(kept[m.end() - 1:i + 1].split())))
            rest.append(kept[last:m.start()])
            last = i + 1
        rest.append(kept[last:])
        top = "".join(rest)
        decls += [" ".join(l.split()) for l in re.findall(r"^[ \t]*#[ \t]*define(?:[^\n]*\\\n)*[^\n]*", top, re.M)]
        top = re.sub(r"^[ \t]*#(?:[^\n]*\\\n)*[^\n]*", " ", top, flags=re.M)
        depth, cur = 0, ""
        for ch in top:
            cur += ch
            depth += {"{": 1, "}": -1}.get(ch, 0)
            if ch == ";" and depth == 0:
                s = " ".join(re.sub(r"\b(static|extern)\s+", "", cur).split())
                if s and not re.fullmatch(r"[^=({]*\([^{}]*\)\s*;", s):
                    decls.append(s)
                cur = ""
    return funcs, decls
a, ad = parse(sys.argv[1])
b, bd = parse(sys.argv[2])
an, bn = {n for n, _ in a}, {n for n, _ in b}
ren = {n: "ozni_sema_" + n for n in an if "ozni_sema_" + n in bn and "ozni_sema_" + n not in an}
for o, n in re.findall(r"^Renamed: (\w+) -> (\w+)$", git("log", "--format=%B", "%s..%s" % (sys.argv[1], sys.argv[2])), re.M):
    ren[o] = n
back = {v: k for k, v in ren.items()}
rx = re.compile(r"\b(%s)\b" % "|".join(map(re.escape, back))) if back else None
norm = lambda s: rx.sub(lambda m: back[m.group(1)], s) if rx else s
ca = collections.Counter(a)
cb = collections.Counter((back.get(n, n), norm(body)) for n, body in b)
gone, new = ca - cb, cb - ca
gn, nn = {n for n, _ in gone}, {n for n, _ in new}
dd = collections.Counter(ad) - collections.Counter(norm(x) for x in bd)
dd += collections.Counter(norm(x) for x in bd) - collections.Counter(ad)
print("move: %d functions, %d renamed, %d changed, %d lost, %d added, %d declarations differ" % (
    len(a), len(ren), len(gn & nn), len(gn - nn), len(nn - gn), sum(dd.values())))
PY
```

```bash
# G-CS-ORDER (S35): the calls of eval_entry by the layer of the function called; a call is late when a call of a
# layer to its right came before it. Calls of the base layer and the entry's start and end (D13) do not count; a
# direct write to a buffer is an output; run.c's own helpers count as their stage, and one the goal does not know
# fails it.
python3 -B - <<'PY'
import re
rank = {n: i for i, n in enumerate(["base", "check", "analysis", "schedule", "output", "driver", "entry"])}
layer = dict(l.split("\t") for l in open("scripts/layers.txt").read().split("\n") if l and not l.startswith("#"))
owner = {}
for p, lay in layer.items():
    if p.startswith("core/src/") and p.endswith(".c"):
        for m in re.finditer(r"^(?!static\b)[A-Za-z_][\w \t*]*?\b(ozni_\w+)\s*\([^;{}]*\)\s*\{", open(p).read(), re.M):
            owner[m.group(1)] = lay
for bracket in ("ozni_sema_begin_entry", "ozni_sema_end_entry"):
    owner.pop(bracket, None)
for name in ("ozni_buf_put", "ozni_buf_puts", "ozni_buf_putu", "ozni_buf_json", "ozni_buf_quoted"):
    owner[name] = "output"
stage = {"settle_estimates": "analysis", "write_schedule": "output"}
run = open("core/src/run.c").read()
statics = set(re.findall(r"^static\s[^;{}()]*?\b(\w+)\s*\([^;{}]*\)\s*\{", run, re.M)) - {"eval_entry"}
m = re.search(r"^static void eval_entry\([^)]*\)\s*\{", run, re.M)
d, i = 0, m.end() - 1
while True:
    d += {"{": 1, "}": -1}.get(run[i], 0)
    if d == 0:
        break
    i += 1
names = re.findall(r"\b([A-Za-z_]\w*)\s*\(", run[m.end():i])
unknown = sorted({c for c in names if c in statics and c not in stage})
owner.update(stage)
calls = [(c, rank[owner[c]]) for c in names if c in owner and owner[c] != "base"]
late = [c for k, (c, r) in enumerate(calls) if any(r2 > r for _, r2 in calls[:k])]
print("".join("unknown: %s\n" % c for c in unknown) + "".join("late: %s\n" % c for c in late)
      + "order: %d calls, %d late" % (len(calls), len(late)))
PY
```

```bash
# G-CS-CI, G-CS-LINT-TIME
# G-CS-CI: the ci.yml run of the newest pushed commit with HEAD's files outside plans/, and the agents.yml run of HEAD
B=""; for c in $(gh run list --workflow ci.yml --branch main --event push -L 20 --json headSha -q '.[].headSha'); do
  git merge-base --is-ancestor "$c" HEAD 2>/dev/null && git diff --quiet "$c" HEAD -- ':!plans' && { B=$c; break; }; done
scripts/check-ci-green.sh --sha "$B" --ref refs/heads/main --wait 3000 >/dev/null && c1=ok || c1=failed
c2=$(gh run list --workflow agents.yml --commit "$(git rev-parse HEAD)" --json conclusion -q '.[0].conclusion')
[ "$c1" = ok ] && [ "$c2" = success ] && echo "ci: ok" || echo "ci: ci.yml $c1, agents.yml $c2"
# G-CS-PUBLIC is plan A's G-REPO-PUBLIC over the range (the table above, D3)
# G-CS-LINT-TIME (S50): the commit-time lint within Q12's 10 s, and each lint the plan adds, of those rules_core.py
# lists, within 1 s and exit 0 (best of 3)
python3 -B -c 'import re, subprocess, time
def best(cmd):
    runs = []
    for _ in range(3):
        s = time.perf_counter()
        r = subprocess.run(cmd, capture_output=True)
        runs.append((time.perf_counter() - s, r.returncode))
    return min(t for t, _ in runs), max(c for _, c in runs)
table = re.search(r"^COMMANDS = \{(.*?)^\}", open("scripts/rules_core.py").read(), re.M | re.S).group(1)
keys = set(re.findall(r"\"([\w-]+)\":", table))
whole, _ = best(["scripts/goals.sh", "--lint"])
new = [best(["python3", "-B", "scripts/check-layers.py"])] + [best(["python3", "-B", "scripts/rules_core.py", k])
       for k in ("field-names", "writers", "includes", "size") if k in keys]
ok = whole <= 10 and all(t <= 1 and c == 0 for t, c in new)
print("lint-time: ok" if ok else "lint-time: %.2f s; new lints %s" % (whole, ["%.2f s exit %d" % x for x in new]))'
```

```bash
CS=plans/ozen-core-split.md
START=$(sed -n 's/^- Range start: \([0-9a-f]\{40\}\)$/\1/p' "$CS")
# G-CS-MUTANTS (S7, D7): the comparison of G-CS-SAME over the mutants of B2's safety sweep. The sweep keeps its
# mutants in a folder it deletes, so the block loads HEAD's scripts/safety-sweep.py and writes each mutant of the
# cases it shows as a package of its own (its files, an empty expected.out, and its flags as args); both builds run
# the same folder.
w=$(mktemp -d)
scripts/build-plain.sh "$START" "$w/base" >/dev/null && scripts/build-plain.sh HEAD "$w/new" >/dev/null
python3 -B - "$w/base/ozen" "$w/mutants" <<'PY'
import importlib.util, os, re, shutil, subprocess, sys
spec = importlib.util.spec_from_file_location("sweep", "scripts/safety-sweep.py")
sw = importlib.util.module_from_spec(spec)
spec.loader.exec_module(sw)
ozen, out = os.path.abspath(sys.argv[1]), sys.argv[2]
std = sw.Std(subprocess.run([ozen, "debug", "embedded-std"], capture_output=True, text=True).stdout)
sweep, n, shown = sw.Sweep(ozen), 0, 0
for name, src, files, flags in sw.cases():
    b = sweep.measure(src, flags)
    if b is None or sum(b["safety"].values()) == 0:
        continue
    shown += 1
    case = os.path.join(out, "case")
    shutil.rmtree(case, ignore_errors=True)
    sw.copy_case(src, files, case)
    for f in ("expect.yaml", "expected.out", "args"):
        if os.path.isfile(os.path.join(case, f)):
            os.remove(os.path.join(case, f))
    rels = sorted(os.path.relpath(os.path.join(d, f), case) for d, _, fs in os.walk(case) for f in fs
                  if f.endswith(".ozen") and f != "package.ozen")
    texts = {rel: open(os.path.join(case, rel), encoding="utf-8", errors="replace").read() for rel in rels}
    for kind, default, apply, extra in sw.KINDS:
        if not default:
            continue
        made = [(None, None, extra)] if extra is not None else [
            (rel, new, []) for rel in rels for new in apply(texts[rel], std) if new != texts[rel]]
        for rel, new, more in made:
            n += 1
            m = os.path.join(out, "m%05d-%s" % (n, re.sub(r"\W", "_", kind)))
            shutil.copytree(case, m)
            if rel is not None:
                open(os.path.join(m, rel), "w", encoding="utf-8").write(new)
            open(os.path.join(m, "expected.out"), "w").close()
            open(os.path.join(m, "args"), "w").write("check " + " ".join(flags + more) + "\n")
    shutil.rmtree(case)
print("mutants: %d cases, %d mutants" % (shown, n))
PY
here=$PWD
(cd "$w" && python3 -B "$here/scripts/compare-outputs.py" "$w/base/ozen" "$w/new/ozen" mutants) |
  grep -E '^(differ|compare): '
rm -rf "$w"
```

`G-CS-SAME` runs the range start's comparison tool's paths as `HEAD`'s tool lists them; this plan changes no path of
the tool. The pins of S6 exist at `HEAD` only: the range start's build runs them on `HEAD`'s copy, as the tool does
for an input its first folder lacks (§3), and gives the same output. `G-CS-MOVE` reads two commits, not the working
tree, so it runs on a move commit as soon as it is made. `G-CS-ORDER` and `G-CS-SHAPE` read the working tree.
`G-CS-LINT-TIME` times only the new lints `scripts/rules_core.py` lists, so before P1-3 it times `check-layers.py`
alone. `G-CS-MUTANTS` makes the mutants from `HEAD`'s goldens and samples with `HEAD`'s sweep tool, picks the cases
by the range start's build, and runs both builds on the same folder, in about 5 minutes (§3). `G-CS-PUBLIC` reads
the commit messages of `START..HEAD`, which holds a commit from P0-1 on; over an empty range it fails.

### 5.1 Standing goals this plan adds or changes

| Goal | Gate | What it checks after this plan |
| --- | --- | --- |
| `G-CORE-LAYERS` | `lint` | S18, S25, S29–S34, S46, S47: the new files' lines, the rules `parts`, `reach` and `write`, the `ask` rule without the members' patterns, `ozni_decl_check`'s line of `scripts/deciders.txt` |
| `G-CORE-INCLUDES` (new) | `lint` | S11, S12, S14: no public `core/src`; the targets and build files that pass it |
| `G-CORE-FIELD-NAMES` (new) | `lint` | S41: no literal field name as an accessor's or a comparison's argument outside the tables, `lex.c` and `parse.c` |
| `G-CORE-WRITERS` (new) | `lint` | S44, S45: one JSON name writer, one decimal writer |
| `G-CORE-SIZE` (new, D12) | `lint` | S48: no `.c` file over 2,500 lines |
| `G-CORE-SPEED` (D20) | `gate` | S49: the recipe of 80 chains beside the two commands |
| `G-CORE-STATE`, `G-CORE-LEDGER` | `lint` | S20, S21: the functions of the states and of the ledger in their file and in no other; their other rules over every file of the check |
| `G-CORE-TABLES` | `lint` | S22, S42: `conditions[]` from its one file; the field identifiers (D16) |
| `G-CORE-UNREAD-FIELDS` | `lint` | S43: a field no code reads, after the identifiers |
| `G-CORE-UNKNOWNS` | `lint` | S23: the exception lines that named `sema.c`, one per file, through Phase 3 |
| `G-CORE-LANG-ITEMS` | `lint` | S39: the item `stovetop` |
| `G-CORE-BUILD`, `G-CORE-UNIT`, `G-CORE-GOLDEN`, `G-CLI-TESTS`, `G-CORE-OOM`, `G-CORE-FUZZ` | `linux`, `oom-1`, `oom-2`, `fuzz` | S1, S4, S6, S12, S13, S28, S53: the four configurations, the unit tests' calls, the symbols' prefix after the renames, the pins, the fuzz targets' include folder |
| `G-REPO-SELFTESTS`, `G-REPO-SELFTEST-COVERAGE` | `checks`, `lint` | the cases of `test-check-layers.sh`, `test-rules-core.sh` and `test-check-tables.sh` (§5.2) |
| `G-REPO-RED-FIRST`, `G-REPO-SEPARATION` | `checks`, `lint` | the pins in `scripts/red-first-exceptions.txt`; the expected outputs and the code in separate commits |

A failing test is not weakened; its cause is found. A difference that `G-CS-SAME` shows is undone, or named in §4.9
for plan E with the step that made it (D5).

### 5.2 Self-tests, pins and harnesses

The cases are written first, at the parent of the change they pin. `G-REPO-RED-FIRST` reads only expected files
(§3), so a case of a `scripts/test-*.sh` shows that it fails first by running the new test script against the
parent's rule in a scratch copy (`git show PARENT:scripts/RULE`), written as one line of the commit message. The pins
are green at their parent by design and are commits of their own (D1). Each case's expected result is written by
hand from §4.

| Test | What it decides | Task |
| --- | --- | --- |
| pins `tests/golden/sched/cut-key-long` (keys of 511 and 512 bytes) and `tests/golden/wash/food-key-long` (`TYPE/STATE` of 256 and 257 bytes), their expected outputs the range start's, read against S38 and S40 | S6, S38, S40 | P1-1 |
| `G-CS-EXTERN` | S10 | P1-2, P5-3 |
| `scripts/test-rules-core.sh`: `includes-public`, `includes-third`, `includes-no-lib`, `includes-lint-ok`, `includes-ok` | S11, S12, S14 | P1-3 |
| `scripts/test-rules-core.sh`: `state-elsewhere`, `state-literal-other-file`, `state-matcher-part-other-file`, `ledger-elsewhere`, `ledger-density-other-file`, `ledger-hazard-other-file` (each passes the parent's rule, which reads only `state.c`, `ledger.c` and `sema.c`, so it is red there); `scripts/test-check-tables.sh`: `conditions-other-file`, `conditions-two-files` | S20–S22 | P2-1 |
| `G-CS-MOVE` on each move commit and over P2-2's range; `G-CS-SHAPE` `a`, `b`, `g`, `h` | S15–S19, S24 | P2-2 |
| the line `ozni_decl_check 2 …` of `scripts/deciders.txt` and a case `decider-decl-third` (a third call fails); `G-CS-SHAPE` `j` | S47 | P2-3 |
| `scripts/test-check-layers.sh`: `parts-ok`, `parts-unlisted`, `parts-twice`, `parts-not-member`, `parts-name-shared`, `parts-no-struct`, `parts-none-listed`, `reach-right`, `reach-left-ok`, `write-assign`, `write-increment`, `write-address`, `write-value-struct`, `write-table-call`, `write-own-ok`, `ask-out-gone-ok` | S25, S29–S34 | P3-1, P3-3 |
| the build broken by `s->sched->time_done` in `eval.c` (one line of P3-1's commit message); `G-CS-SHAPE` `e`, `i` | S27, S28, S52 | P3-1 |
| the notes' harness: a scratch build of P3-2's work with the 18 members kept beside the note structs and `abort()` where a read differs, run with `scripts/run-golden.sh` over `tests/golden`, `samples` and `renderers/test/inputs` and D7's mutants: 0 aborts (one line of the commit message); `G-CS-SHAPE` `d` | S26 | P3-2 |
| `G-CS-ORDER` | S35 | P3-4 |
| `G-CS-SHAPE` `c` | S36 | P3-5 |
| the keys' harness: a scratch build of P4-1's parent with both keys and both burner tests computed and `abort()` on a disagreement, run the same way: 0 aborts (one line of the commit message); `G-CS-SHAPE` `f`; the pins | S37–S40 | P4-1 |
| `scripts/test-rules-core.sh`: `field-literal`, `field-literal-lex-ok`, `field-literal-keyword-ok`, `field-literal-diag-arg-ok`, `field-literal-output-ok`, `unread-after-ids`; `scripts/test-check-tables.sh`: `field-id-mismatch`, `field-id-collision` (D16) | S41–S43 | P4-2 |
| `scripts/test-rules-core.sh`: `writers-json-name-copy` (the range start's `json_name`), `writers-digits`, `writers-buf-ok`, `writers-fraction-ok` | S44, S45 | P4-3 |
| `G-CORE-LAYERS` with `narration` a part (D14) | S46 | P4-4 |
| `scripts/test-rules-core.sh`: `speed-chains` (D20: the third command is timed and must exit 0, and a stand-in build 2 times slower on it fails) | S8, S49 | P1-4 |
| `scripts/test-rules-core.sh`: `size-over`, `size-ok` (D12) | S48 | P5-1 |
| `G-CS-SAME`, `G-CS-SURFACE`, `G-CS-TIME`, `G-CS-PUBLIC` at each gate, and `G-CS-MUTANTS` at each gate from P2-4 (D7); `G-CS-SAME` with `CC=clang` at P3-6 and P5-3; `G-CS-LINT-TIME` from P4-5 | S1–S9, S50, S53 | every gate |

The machine checks cover the outputs, the moves, the parts and their layers, the order of the driver, the lengths,
the keys, the names, the writers, the include folders and the cost; §8 holds what a person reads: whether the
files and parts are the concerns a reader looks for.
### 5.3 Coverage

| S | Aspect | Test or goal | Break it by | Task |
| --- | --- | --- | --- | --- |
| S1 | normal | `G-CS-SAME` | change one word that `put_food_line` prints | every task |
| S1 | path | `G-CS-SAME` runs `check` in its three formats, every `--emit`, `debug`, `render`, `build`, `bundle` | change the key `"schedule"` that `write_schedule` prints, which only the JSON schedule paths read | every task |
| S1 | order | `G-CS-SAME` on the diagnostics' order and the order-dependent steps of §3 | report a diagnostic between the two runs of `schedule_unknown`; move a report of two diagnostics at one position and code into another order | P3-4, P3-5 |
| S2 | time | each phase gate's `G-CS-SAME` | push a commit that changes an output | every gate |
| S3 | data | `G-CS-SURFACE` (first and second numbers) | edit a golden's expected output; add a file under `tests/cli` | every gate |
| S4 | data | `G-CS-SURFACE` (third number) | touch `core/tests/unit/test_api.c` | every gate |
| S4 | path | `G-CORE-UNIT` builds the unchanged unit tests | add a parameter to `ozni_sema_run` | P3-1 |
| S5 | data | `G-CS-SURFACE` (fourth and fifth numbers) | add a function to `cli/src/main.c` | P1-3 |
| S6 | boundary | the pins pass at their parent and at `HEAD` (`G-CORE-GOLDEN`, `G-CS-SAME`), each on both sides of its limit | raise `cut_key`'s 512 to 1024; compare `>= 256` in `food_key` | P1-1 |
| S7 | path | `G-CS-MUTANTS` (D7) | drop a report of a check that only a mutant reaches | every gate from P2-4 |
| S8 | cost | `G-CS-TIME` (`G-CORE-SPEED`) | make `track` scan its table once for each pair of values; generate 65 chains in one pot (exit 1) | P1-4, every gate from P1-5 |
| S9 | data | `G-CS-PUBLIC` | a commit message naming a home path, in a scratch clone | every gate |
| S10 | normal | `G-CS-EXTERN` | remove `static` from a helper used by one file | P1-2, P5-3 |
| S10 | path | `G-CS-EXTERN` counts a header's `static inline` use | make `ozni_sema_intern` `static` (the build fails, the goal lists nothing) | P1-2 |
| S11 | normal | `G-CORE-INCLUDES`; case `includes-public` | write `PUBLIC src` back | P1-3 |
| S12 | path | `G-CORE-INCLUDES`; cases `includes-third`, `includes-lint-ok` | add `-I core/src` to a binding's build script in the case | P1-3 |
| S12 | platform | `G-CORE-BUILD`, the `wasm`, platform and `fuzz` jobs (`G-CS-CI`) | drop `PRIVATE src` from `ozen_unit` or a fuzz target | P1-3 |
| S13 | path | `G-CS-SAME` builds the range start with `HEAD`'s `build-plain.sh`; `G-CORE-BUILD` | make `build-plain.sh` pass only `-Icore/include` to the command | P1-3 |
| S14 | data | cases `includes-public`, `includes-third`, `includes-no-lib`, `includes-lint-ok` | make the rule pass when it finds no `ozen_lib` | P1-3 |
| S15 | normal | `G-CS-MOVE` over P2-2's range | change one operator of a moved function | P2-2 |
| S15 | boundary | `G-CS-MOVE` (the declaration and the file-scope declarations) | change a moved function's parameter type; change a row of the built-ins' table at `sema.c:5330` | P2-2 |
| S16 | time | `G-CS-MOVE` on each move commit | fold an edit into a move commit | P2-2 |
| S17 | normal | `G-CS-MOVE` (added), `G-CS-SHAPE` `h` | keep `#define call_action ozni_sema_call_action` | P2-2 |
| S17 | data | `G-CS-MOVE` with a `Renamed:` line, for a name taken (`enum_has`) or a `static` shared by two files (`bind`) | rename `bind` in both files to `ozni_sema_bind` without a line | P2-2 |
| S18 | data | `G-CORE-LAYERS` | leave a new file out of `scripts/layers.txt` | P2-2 |
| S19 | boundary | `G-CS-SHAPE` `a`, `b` | merge `eval.c` into `ledger.c` (2,726 lines; with `dish.c` it is 2,435, under the cap) | P2-2 |
| S20 | normal | `G-CORE-STATE`; cases `state-elsewhere`, `state-literal-other-file`, `state-matcher-part-other-file` | keep the rules reading only `state.c` and `sema.c` | P2-1 |
| S21 | normal | `G-CORE-LEDGER`; cases `ledger-elsewhere`, `ledger-density-other-file`, `ledger-hazard-other-file` | keep the rules reading only `ledger.c` and `sema.c` | P2-1 |
| S22 | data | `G-CORE-TABLES`; cases `conditions-other-file`, `conditions-two-files` | keep reading `conditions[]` from `sema.c` | P2-1 |
| S23 | data | `G-CORE-UNKNOWNS`, plan A's dead-line check | leave one line for a text that two files hold | P2-2 |
| S23 | time | `G-CORE-UNKNOWNS` after Phase 3's rewrites | keep the line `s->servings = (ozni_qty){0};` after it becomes `s->eval.servings` | P3-1 |
| S24 | data | `G-CS-SHAPE` `g` | keep "either file" in `docs/gates.md` | P2-2 |
| S25 | normal | `G-CORE-LAYERS` `parts`; case `parts-unlisted` | add a plain member to `struct sema` | P3-1, P3-3 |
| S26 | normal | `G-CS-SHAPE` `d` | keep `until_axis` in `sema_eval` | P3-2 |
| S26 | order | the notes' harness | stop clearing the vessel note at the end of `ozni_sema_eval_block` in the argument form | P3-2 |
| S27 | normal | `G-CS-SHAPE` `e` | define `struct sema_sched` in `sema_int.h` | P3-1 |
| S28 | platform | the build | write `s->sched->time_done` in `eval.c` | P3-1 |
| S29 | path | `G-CORE-LAYERS` `reach` | read `s->outputs->out` in `plan_out.c` | P3-1, P3-3 |
| S30 | path | `G-CORE-LAYERS` `write` | reset `s->eval.portions` in `run.c`; write `s.unitset.dims =` in `ozni_sema_run` | P3-1, P3-3 |
| S31 | data | cases `parts-twice`, `parts-not-member`, `parts-name-shared`, `parts-no-struct`, `parts-none-listed` | skip the uniqueness of the parts' names; pass when no `struct sema` is found | P3-3 |
| S32 | normal | cases `reach-right`, `reach-left-ok` | compare the ranks the wrong way | P3-3 |
| S33 | normal | cases `write-assign`, `write-increment`, `write-address`, `write-value-struct`, `write-table-call`, `write-own-ok` | match only `=` through `->` | P3-3 |
| S34 | data | `G-CORE-LAYERS`; case `ask-out-gone-ok` | keep the `out` pattern after `outputs` is opaque | P3-1 |
| S35 | order | `G-CS-ORDER` | call `ozni_sema_level_assumptions` after the schedule | P3-4 |
| S35 | path | `G-CS-ORDER` (`unknown:`, the buffer writes) | gather the outputs into a new `static` helper of `run.c`; write the heading before the checks | P3-4 |
| S36 | boundary | `G-CS-SHAPE` `c` | join the stages of `ozni_sema_call_action` back until its body passes 250 lines (two joined make 112; P3-5) | P3-5 |
| S37 | normal | the keys' harness, `G-CS-SAME`, `G-CS-SHAPE` `f` | leave the arguments out of the cut's key | P4-1 |
| S38 | boundary | pin `sched/cut-key-long` | drop the 512-byte condition | P4-1 |
| S39 | normal | the keys' harness (the burner), `G-CS-SAME`, `G-CS-SHAPE` `f`, `G-CORE-LANG-ITEMS` | compare the mode with `oven` | P4-1 |
| S40 | boundary | pin `wash/food-key-long`, `G-CS-SHAPE` `f` | drop the fallback to the type | P4-1 |
| S41 | normal | `G-CORE-FIELD-NAMES`; cases `field-literal`, `field-literal-lex-ok`, `field-literal-keyword-ok`, `field-literal-diag-arg-ok`, `field-literal-output-ok` | write `str_is(name, "density")` in `ledger.c` | P4-2 |
| S42 | data | `G-CORE-TABLES`; cases `field-id-mismatch`, `field-id-collision` | an identifier `ingredient_props_densty`; two rows named `props_density` | P4-2 |
| S43 | data | `G-CORE-UNREAD-FIELDS`; case `unread-after-ids` | keep the rule reading literals only | P4-2 |
| S44 | normal | `G-CORE-WRITERS`; case `writers-json-name-copy` | keep `json_name` in `record_out.c` | P4-3 |
| S45 | normal | `G-CORE-WRITERS`; cases `writers-digits`, `writers-buf-ok`, `writers-fraction-ok` | keep `plan.c:53`'s loop | P4-3 |
| S46 | path | `G-CORE-LAYERS` `reach`, `write` | append to `s->narration` in `plan_out.c` | P4-4 |
| S47 | normal | `G-CORE-LAYERS` `calls`; case `decider-decl-third`; `G-CS-SHAPE` `j` | call `ozni_decl_check` from `check.c` too; make a check of `decl.c` extern and call it from `run.c` | P2-3 |
| S48 | boundary | `G-CORE-SIZE`; cases `size-over`, `size-ok` | count from line 2 | P5-1 |
| S49 | cost | `G-CORE-SPEED`; case `speed-chains` | leave the third command out of the timing | P1-4 |
| S50 | cost | `G-CS-LINT-TIME` | make `field-names` read each file 100 times | P4-5, P5-3 |
| S51 | data | P5-4's `grep -c 'plan:plans/ozen-core-split.md' ci/goals.tsv` is 0 | leave a `plan:` row | P5-4 |
| S52 | path | `G-CS-SHAPE` `i` | keep `s->eval.quiet++` in `plan.c` | P3-1 |
| S53 | platform | `G-CS-SAME` with `CC=clang`; `G-CORE-GOLDEN` in the four configurations | leave a field of an `until_note` unset where the member was zero | P3-6, P5-3 |

The independent audit of the draft (Phase 10 of the writing; 24 findings on the coverage and the goals, 7 on §3's
facts, 4 on paths that could change an output, 2 on §8) was taken as follows:

- Taken into §2 to §5: the rule `write` met the existing writes of the analysis and the schedule (A1): D21's scope,
  S30, S33, S52, `ozni_sema_init`, §4.9 for plan F. The `ask` rule's `out` pattern would be "found nowhere" (A2):
  D21, S34. The recipe of 160 chains measured an error path (A3): §5's generator of 80 chains in pots of 40, exit 0
  required, D14's and D20's figures taken again. The notes' lifetime across a nested block (A4): D10, S26's
  harness, R10. `G-CORE-INCLUDES` and `nofloat`, and the fuzz job (A5): D18, S12, S14. The identifiers collided
  (A6): D16, S42. The fraction digits (A7): D17, S45. Field names that are keywords or arguments (A8): D16, S41.
  The exception lines split and rewritten (A9): S23, §4.10, §7. `G-CS-MOVE` compared bodies only, missed file-scope
  declarations and shared static names (A10): §5's block, D8, S15, S17. `G-CS-ORDER`'s helpers and buffer writes
  (A11): §5's block, S35, D13's heading. Red-first does not read a self-test case (A12): §5.2's first paragraph. The
  pins on both sides of each limit, the wash key's real condition and the dirt mark's key (A13): S6, S38, S40, D15,
  §3. The state and ledger rules' other parts (A14): S20, S21. `G-CS-SHAPE` `g` (A15). Empty parts (A16): S31.
  `G-CS-LINT-TIME`'s subcommands and exit statuses (A17). Locals in the JSON writers (A18): D17, S44. A second
  compiler (A19): S53, D6. `decl.c`'s one function and the split of `f` (A21): S47, `j`. The unit tests' signatures
  (A22): S4. The documents (A23): §4.10. The burner in the harness (A24): S39.
- Facts corrected in §3 and §4.3 (B1 to B7): the 13 functions of `sema.c:1867`–`:2083` are `food.c`'s, functions
  that cross a row's bounds belong whole to one file, 384 functions, no `sema.c` line in `lang-items-allow.txt`,
  `run.c:201`–`:209`, the `.c` files of the field literals, the unit tests' headers, `ozni_buf_quoted`.
- Paths that could change an output (C1 to C4): the order-dependent steps (§3, R6, S1's order row), the interning
  order (R11), the stack (R12), and the note type `vessel_note` renamed `vessel_hint` with `d` reading every part
  type.
- Answered without a test: A20 (out-of-memory in the other modes): the output of a failed allocation is the
  `MAC004` line alone in every mode, since `check.c` discards the partial output (§3), so where the allocation fails
  does not change the bytes; `G-CORE-OOM` keeps every point free of a crash.
- §8 (E): which parts a file names is decidable and is held by the rules `reach` and `write`; a file's cohesion and
  the names' clarity stay a person's reading, and the item says so.
- Found by P2-2's breaks:
  - S17 data ("rename `bind` in both files to `ozni_sema_bind` without a line"): `sema.c`'s `bind` took the prefix
    (`ozni_sema_bind`, `ledger.c`), as D8 wants; renaming `resolve.c`'s static `bind` to `ozni_sema_bind` too passes
    `G-CS-MOVE` (`0 changed`), since the goal maps every name that gained the prefix back, wherever it is; the
    rename changes no output and compiles (`resolve.c` does not include `sema_int.h`). A rename of `sema.c`'s `bind`
    to a name without the prefix and with no `Renamed:` line fails it (`6 changed, 1 lost, 1 added`). The goal's
    blind spot is a gratuitous prefix on a homonym; `check-symbols.sh` does not see it either (static).
  - S19 ("merge `eval.c` into `dish.c`"): the two make 2,435 lines, under 2,500, so `G-CS-SHAPE` `a` stays 0 (`b`
    reads `sema.c`); merging `eval.c` into `ledger.c` (2,726 lines) makes `a` 1. The row's break is better written
    with `ledger.c`.
- Found by P3-2's and P3-3's breaks:
  - S26 normal: `until_axis` kept in `sema_eval`: `shape: 0 0 6 1 0 7 0 0 0 0`; undone, `d` 0.
  - S26 order: the clearing at the end of a `let` removed from the argument form: the harness aborts 75 times; undone,
    0.
  - S25 (P3-1, P3-3): `bool loose;` in `struct sema`: `parts	core/src/sema_int.h	loose`, 1 finding; undone, 0.
  - S29: `s->outputs->out` read in `plan_out.c`: `reach	core/src/plan_out.c	outputs`, 1 finding; undone, 0.
  - S30 (P3-1, P3-3): `s->eval.portions = nullptr;` in `run.c`: `write	core/src/run.c	eval`; `s.unitset.dims =
    nullptr;` in `ozni_sema_run`: `write	core/src/run.c	unitset`; undone, 0.
  - S31: uniqueness skipped: `parts-name-shared` fails; no struct sema let pass: `parts-no-struct` fails.
  - S32: ranks compared the wrong way: `reach-right`, `reach-output-driver`, `reach-left-ok` fail (and the write cases,
    whose fixtures then name parts to the left).
  - S33: only `=` through `->`: 7 write cases fail (`write-increment`, `write-prefix-compound`, `write-address`,
    `write-value-struct`, `write-designated`, `write-table-call`, `write-table-at`).
- Found by P4-1's breaks: S37, the arguments left out of the identity: `G-CS-SAME` against `HEAD`'s build `140
  differ` (the first `tests/golden/estimates/order-time.ozen | check.emit-schedule`), and the harness aborts in 367
  runs; S38, the 512-byte condition dropped: `sched/cut-key-long` fails; S39, the mode compared with `oven`: `551
  differ` (the first `tests/golden/control/kitchen-unwritten-field.ozen --kitchen home | check.emit-schedule`);
  S40, the fallback to the type dropped: `wash/food-key-long` fails; each passes at `HEAD`.
- Found by P4-2's breaks: S41, `str_is(name, "density")` in `ledger.c`: `field-names: 88 items, 1 failed`; S42, the
  identifier `ingredient_props_densty`: `tables: 12 tables, 199 rows, 1 differences`, and two rows of
  `props_density`: `3 differences` (`props_density is the identifier of 2 rows`); S43, the unread rule reading
  literals only: `unread-after-ids` fails and `ingredient.estimates.thickness` is reported unread; each passes once
  undone.
- Found by P4-3's and P4-4's breaks: S44, `json_name` put back in `record_out.c`: `writers: 164 items, 1 failed`
  (`core/src/record_out.c:349: json_name has the body of ozni_out_json_name`); S45, `plan.c`'s `unit_label` of the
  range start put back: `writers: 163 items, 1 failed` (`core/src/plan.c:59: the digits of number`); S46,
  `ozni_buf_puts(&s->narration, "schedule\n")` at the start of `plan_out.c`'s `ozni_sema_schedule_text`: `write
  core/src/plan_out.c narration`, `layers: 94 files, 4617 edges, 1 findings, 0 malformed`; and the rule `write`
  counting the address only of a member of a part (`&s->eval.values`) fails `write-narration` alone; each passes once
  undone.
- Found by P5-2's audit (§1, §4, §8, the tables of §4.3 and §4.4, the §3 paragraphs "Found by …", the cases of the
  four test scripts and the two pins, read at `10e40634`):
  - A fault, fixed with its case first: `G-CORE-WRITERS` took the spans of the functions from a text that keeps the
    character literals (the digit pattern needs `'0'`), so a lone `'{'` in a file of `core/src` stretched a function
    over the next and a digit and a division of one name in two functions read as one loop (§3, "Found by P5-1").
    The case `writers-brace-literal-ok` fails at the parent's rule (`test-rules-core: 247 cases, 1 failed`); the
    spans now come from the same file with every literal blanked, at the same offsets, and it passes (`247 cases, 0
    failed`; `writers: 163 items, 0 failed`). S45's cases gain `writers-brace-literal-ok`.
  - Cases written by the plan that no row names, each holding a claim of its row: S14 `includes-interface`,
    `includes-third-cmake`, `includes-public-include-ok`, `includes-lint-elsewhere`, `includes-empty-input`; S33
    `write-read-ok`, `write-own-driver-ok`; S41 `field-literal-ok`; S48 `size-brace-literal-ok`,
    `size-over-no-newline`, `size-over-cli`, `size-other-files-ok`, `size-empty-input` (§3, "Found by P5-1"); S49
    `speed-chains-exit`, `speed-chains-recipe`. Every case name §3 to §5 gives is a case of `scripts/test-*.sh`.
  - S4 (path): the OOM and stdcheck tests' calls are built unchanged by `G-CORE-BUILD`
    (`scripts/build-configs.sh` builds them, §3 "Found by P1-3 and P1-4") and run by `G-CORE-OOM`; the fuzz targets'
    by the CI job `fuzz` (`G-CS-CI`). No row is added.
  - S6 (boundary): the row's breaks name `cut_key` and `food_key`, which P4-1 removed. At `HEAD`'s names, in a
    scratch build, `text_key_len(s, node) >= 1024` for `>= 512` (`plan.c`) fails `sched/cut-key-long`, and `>= 256`
    for `> 256` in `wash_food_of` (`require.c`) fails `wash/food-key-long`; undone, both pass. The pins sit on both
    sides of their limits: a type name of 252 and 253 bytes with `raw` or `par` gives a `TYPE/STATE` of 256 and 257.
  - S1 (order): the row's second break, two diagnostics at one position and code reported in the other order, does
    not fail when their arguments differ (§3, "Found by P3-4's breaks"), so the row's break is the first one alone (a
    diagnostic between the two runs of `schedule_unknown`, 2,906 `differ:` lines); the comparison shows the order of
    creation only where the sort's key (file, start, code, arguments) ties, and no input of the comparison is known
    to tie.
  - S18: held also by the existing case `file-not-listed` (`core/src/new.c: not in scripts/layers.txt`).
  - S24: `G-CS-SHAPE` `g` reads `docs/gates.md` and the lists' comments, not `core/README.md`; each of the 15 files
    of §4.3 is named in `core/README.md`'s table of layers and has its line `PATH<TAB>check` in `scripts/layers.txt`
    at `10e40634` (`grep` for each). No letter is added: the README changes at a person's edit, and a stale name
    there changes no output.
  - §4.3's table at `HEAD`: 398 of its 401 functions are defined in their row's file, by their name or with the
    prefix `ozni_sema_` (`load_rules` for `ozni_sema_load_rules`); the other three are gone as §3 records
    (`ozni_sema_after_head` and `food_key`, P4-1; `ozni_sema_check_definitions`, now `ozni_decl_check`, P2-3).
  - §4.4's table at `HEAD`: `struct sema` holds `pr`, `c` and the 12 parts in the table's order, and every part type,
    the three opaque ones and the four notes hold the table's members, but `sema_ir` also holds `input_types`, which
    P4-1 added (§3, "Found by P4-1"); the row of `irb` should name it.
  - S46: "only `run.c` prints it" and "reset through `ozni_sema_end_entry`" are held by the code (§3, "Found by
    P4-4"); `git grep -n narration -- core/src` names `run.c` (`:121`–`:124`, the one read) and `entry.c` (`:169`,
    `:267`–`:268`) beside the check's writers `dish.c`, `eval.c`, `ir_record.c`, `serve.c` and `sema_int.h`.
  - §4.9's list for plan F: `scripts/check-layers.py` with `WRITE_LAYERS` widened to the analysis and the schedule
    (a scratch copy) gives `layers: 94 files, 4616 edges, 4 findings, 0 malformed`: `estimate_stage.c` writes through
    `irb`, `recs` and `asks`, and `plan.c` through `asks`, as §4.9 lists; plan F, which ends those writes, widens the
    rule.
  - `G-CS-EXTERN`'s pattern keeps character literals; with them blanked too it gives the same `extern: 450
    functions, 1 only in their own file`. `ozni_ir_input.divisor`, which P1-2 found written and never read, is read
    since P4-1 (`plan.c:425`, the cut's identity), so nothing is left to remove.
  - §8: that the names of §4.3 and §4.4 stand at `HEAD` as the tables give them is decided by the two checks above;
    the item says so.

---

## 6. Phases and tasks

Each phase gate runs `G-CS-PUSH`, `G-CS-SAME`, `G-CS-SURFACE`, `G-CS-TIME`, `G-CS-PUBLIC` (and `G-CS-MUTANTS` from
P2-4, D7), `scripts/goals.sh G-REPO-NOREPLY`, pushes, and reads `G-CS-CI` before the next phase. Reports
name each platform: "Linux: goals pass. macOS, iOS, Android, WebAssembly: in CI". A test's mutation check (§5.3,
"Break it by") is part of each task's done condition: the break makes the test fail and the undo makes it pass,
recorded as a self-test case or one line of the commit message. No task writes a `- Changed output:` line: a task
whose step changes an output undoes the step and names it in §4.9 (D5).

### Phase 0 — start

| ID | Task | Done when |
| --- | --- | --- |
| P0-1 | With every decision of §2 decided (D7, D9, D12, D14, D16 and D20 by the owner on 2026-12-17, as recommended; P0-1 checks them again against the facts at the range start, §3.1): commit this file and the overview item (``- `plans/ozen-core-split.md`: the core's check split into files and parts by layer, with no output changed (plan D); goals `G-CS-*`. In progress.``, generated files included); record the range start and the not-run goals in §9; the confirmation of §3.1 for P0-1, with §3, §4.3, §4.4 and D10 corrected; `G-CS-MUTANTS`' block (D7) | `grep -c '^### D[0-9]*\. .*\[decided\]' plans/ozen-core-split.md` is 22, `grep -c '^### D[0-9]*\. .*\[open\]' plans/ozen-core-split.md` is 0, `grep -c '^- \*\*Decision:\*\*' plans/ozen-core-split.md` is 22; the range start equals `git rev-parse HEAD~1` at that commit; the two commands of §5.3's check give nothing and 0; `G-CS-LINT` |
| P0-2 | Phase gate (push of the start) | `G-CS-SAME` (`0 differ, 0 allowed` against itself); `G-CS-CI` |

### Phase 1 — pins, subtraction and the include folders

| ID | Task | Done when |
| --- | --- | --- |
| P1-1 | D6: the confirmation of §3.1 for P1-1; the pins `sched/cut-key-long` and `wash/food-key-long`, each on both sides of its limit and each a commit, and their line in `scripts/red-first-exceptions.txt` (S6) | the pins pass (`G-CORE-GOLDEN`); `G-CS-SAME`; `G-REPO-RED-FIRST` |
| P1-2 | Subtraction: the functions of `G-CS-EXTERN`'s list that stay in one file after §4.3's split made `static` and their declarations removed from the headers (the others, which §4.3 shares, named in the commit message); the one-caller wrapper `ozni_sema_enum_has` collapsed into its callers; any function or member no code uses, removed (S10) | `G-CS-EXTERN` lists only the functions the commit message names; `G-CS-SAME`; `G-CORE-UNIT` |
| P1-3 | D18: the cases of `G-CORE-INCLUDES` first; `PRIVATE src` in `core/CMakeLists.txt` and the targets' own include folders, the fuzz targets' among them; `cli/CMakeLists.txt`; `scripts/build-configs.sh` and `scripts/build-plain.sh`; `rules_core.py includes`, its row of `ci/goals.tsv` (gate `lint`), and the comment of `rules_core.py:146`–`:147`; the paragraph of `core/README.md` on building (S11–S14) | the cases fail at the parent and pass; `G-CORE-INCLUDES`; `G-CORE-BUILD`; `G-CS-SAME`; `G-CS-SURFACE`'s fourth and fifth numbers 0 |
| P1-4 | D20 (moved from P5-1 at P0-1): the case `speed-chains` first; `G-CORE-SPEED`'s third command, `check` of the recipe of 80 chains generated into a scratch folder, exit 0 required on both builds; `docs/gates.md`'s line on `G-CORE-SPEED` (S8, S49) | the case fails at the parent and passes; `scripts/goals.sh --local G-CORE-SPEED` prints `speed: 3 items, 0 failed`; `G-REPO-SELFTESTS` |
| P1-5 | Phase gate | `G-CS-PUSH`, `G-CS-SAME`, `G-CS-SURFACE`, `G-CS-TIME`, `G-CS-PUBLIC`, `G-CS-CI` |

### Phase 2 — the files

| ID | Task | Done when |
| --- | --- | --- |
| P2-1 | The tools that named `sema.c`, before the move: the cases first; every rule of `rules_core.py state` and `ledger` over every file of the check; `check-tables.py`'s `conditions[]` from its one file; the comments of `scripts/state-functions.txt` and `scripts/ledger-functions.txt` (S20–S22) | the cases fail at the parent and pass; `G-CORE-STATE`; `G-CORE-LEDGER`; `G-CORE-TABLES`; `G-REPO-SELFTESTS` |
| P2-2 | D8: the confirmation of §3.1 for P2-2 and §4.3's table made exact; the move commits, one or more per file of §4.3, each with its line of `scripts/layers.txt`, its declarations grouped in `sema_int.h`, the renames of D8 (with a `Renamed:` line for a name that does not take the prefix) and the exception lines of `scripts/unknown-exceptions.txt` that follow its functions, one per file; then one commit of `core/README.md`'s layers and `docs/gates.md`'s paragraph (S15–S19, S23, S24) | `G-CS-MOVE` on each move commit and over the task's range; `G-CS-SHAPE` `a`, `b`, `g`, `h` are 0; `G-CORE-LAYERS`; `G-CORE-UNIT`; `G-CS-SAME`; `G-CS-TIME` |
| P2-3 | D19: `ozni_decl_check` in `decl.c`, called by `ozni_sema_std` and `ozni_sema_run`; `ozni_sema_check_definitions` removed; the line of `scripts/deciders.txt` and the case `decider-decl-third` first; the list of §4.9 (S47) | the case fails at the parent and passes; `G-CORE-LAYERS`; `G-CS-SHAPE` `j` is 0; `G-CS-SAME` |
| P2-4 | Phase gate | `G-CS-PUSH`, `G-CS-SAME`, `G-CS-SURFACE`, `G-CS-TIME`, `G-CS-PUBLIC`, `G-CS-CI` |

### Phase 3 — the state

| ID | Task | Done when |
| --- | --- | --- |
| P3-1 | D9, D13 (the entry's start and end): the confirmation of §3.1 for P3-1 and §4.4's table made exact; the parts of `struct sema`, the opaque parts and their definitions, the output functions given their buffer, `ozni_sema_init`, `ozni_sema_begin_entry` and `ozni_sema_end_entry`, and `ozni_sema_site_enter` and `ozni_sema_site_leave` for the analysis and the schedule; the lines of `scripts/unknown-exceptions.txt` whose texts change; in the commit that makes `outputs` opaque, the `ask` rule's patterns `fields` and `out` removed with the case `ask-out-gone-ok` (S4, S23, S25, S27–S30, S34, S52) | `G-CS-SHAPE` `e` and `i` are 0; the break of S28 fails the build (commit message); `G-CORE-LAYERS`; `G-CORE-UNKNOWNS`; `G-CORE-UNIT`; `G-CS-SAME`; `G-CS-TIME` |
| P3-2 | D10: the four note structs, passed as arguments and reset where the members were; the notes' harness run before the 18 members are removed in the same task (S26) | the harness's 0 aborts (commit message); `G-CS-SHAPE` `d` is 0; `G-CS-SAME` |
| P3-3 | D21: the cases of `parts`, `reach` and `write` first; the rules in `scripts/check-layers.py`, the `part:` lines of `scripts/layers.txt`, the paragraph of `docs/gates.md` and of `core/README.md` on the layers (S25, S29–S33) | the cases fail at the parent and pass; `G-CORE-LAYERS` with 0 findings; `G-REPO-SELFTESTS` |
| P3-4 | D13: `eval_entry`'s calls in the layers' order, the heading moved to the outputs' stage, each move kept only if `G-CS-SAME` stays at 0; the calls that stay named in §4.9 with the input that shows them; the driver's order rule in `check-layers.py` with its case if no call stays (S35) | `G-CS-ORDER` with no `unknown:` line and at §4.9's count; `G-CS-SAME` |
| P3-5 | D11: the functions over 250 lines cut into named stages, each cut kept only if `G-CS-SAME` stays at 0 (S36) | `G-CS-SHAPE` `c` is 0; `G-CS-SAME`; `G-CS-TIME` |
| P3-6 | Phase gate, with `G-CS-SAME` also built by clang (S53) | `G-CS-PUSH`, `G-CS-SAME` (gcc and clang), `G-CS-SURFACE`, `G-CS-TIME`, `G-CS-PUBLIC`, `G-CS-CI` |

### Phase 4 — strings to structure

| ID | Task | Done when |
| --- | --- | --- |
| P4-1 | D15: the item `stovetop` in `core/src/lang_items.def`; the cut's key, the burner, the wash mark's food and (if B2 left it text) the dirt mark from values; the harness, with the burner, run before the text forms are deleted in the same task (S37–S40) | the harness's 0 aborts (commit message); `G-CS-SHAPE` `f` is 0; the pins; `G-CORE-LANG-ITEMS`; `G-CS-SAME` |
| P4-2 | D16: the confirmation of §3.1 for P4-2; the cases first; the field identifiers, the accessors, `unread-fields`, `rules_core.py field-names` and its row (S41–S43) | the cases fail at the parent and pass; `G-CORE-FIELD-NAMES`; `G-CORE-TABLES`; `G-CORE-UNREAD-FIELDS`; `G-CS-SAME` |
| P4-3 | D17: the cases first; `ozni_u64_digits` and its callers, `ozni_out_json_name`, `rules_core.py writers` and its row (S44, S45) | the cases fail at the parent and pass; `G-CORE-WRITERS`; `G-CS-SAME` |
| P4-4 | D14: the narration as the check's part `narration`, printed only by `run.c` (S46) | `G-CORE-LAYERS`; `G-CS-SAME`; `G-CS-TIME` |
| P4-5 | Phase gate, with `G-CS-LINT-TIME` | `G-CS-PUSH`, `G-CS-SAME`, `G-CS-SURFACE`, `G-CS-TIME`, `G-CS-PUBLIC`, `G-CS-LINT-TIME`, `G-CS-CI` |

### Phase 5 — measure, audit and end

| ID | Task | Done when |
| --- | --- | --- |
| P5-1 | D12: the cases first; `rules_core.py size` and its row (gate `lint`); `docs/gates.md` (S48) | the cases fail at the parent and pass; `G-CORE-SIZE`; `scripts/goals.sh --local G-CORE-SPEED` |
| P5-2 | Audit: a subagent reads §1, §4, §8, the tables of §4.3 and §4.4, the cases and the pins written, and lists claims and aspects missing from §5.3 and items of §8 a command could decide; each is added or answered at the end of §5.3, and a fault it finds is fixed with its test first | the two commands of §5.3's check give nothing and 0; the goals of each fix |
| P5-3 | Last gate | `G-CS-PUSH`, `G-CS-SAME` (gcc and clang), `G-CS-SURFACE`, `G-CS-SHAPE` all 0, `G-CS-EXTERN`, `G-CS-ORDER`, `G-CS-TIME`, `G-CS-PUBLIC`, `G-CS-LINT-TIME`, `G-CS-CI` |

| P5-4 | The commit that records the end in §9, turns the plan's `plan:` rows into `lint` rows, moves this file to a line of `plans/README.md` and removes the overview item; push (D22, S51) | after it, `test ! -e plans/ozen-core-split.md`, `grep -c 'ozen-core-split' .rulesync/rules/overview.md` is 0, `grep -c 'ozen-core-split.md' plans/README.md` is 1, `grep -c 'plan:plans/ozen-core-split.md' ci/goals.tsv` is 0, `G-CS-LINT`, `G-CS-PUBLIC`, and `G-CS-CI` |

§5.3's check (the plan's own consistency, run at P0-1 and P5-2):

```bash
diff <(sed -n '/^## 4\./,/^## 5\./p' plans/ozen-core-split.md | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' plans/ozen-core-split.md | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' plans/ozen-core-split.md | grep '^- ' | grep -vc 'Reason a command cannot decide:'
```

---

## 7. Dependencies and files

| ID | Depends on | Files |
| --- | --- | --- |
| P0-1 | — | this file, `.rulesync/rules/overview.md`, the generated agent files |
| P0-2 | P0-1 | — (push) |
| P1-1 | P0-2 | `tests/golden/sched/cut-key-long.*`, `tests/golden/wash/food-key-long.*`, `scripts/red-first-exceptions.txt`, this file (§4.6 if a limit is unreached) |
| P1-2 | P0-2 | the files of `core/src` whose functions become `static`, `core/src/sema_int.h` and the headers that declared them; the callers of `ozni_sema_enum_has` |
| P1-3 | P0-2 | `core/CMakeLists.txt`, `cli/CMakeLists.txt`, `scripts/build-configs.sh`, `scripts/build-plain.sh`, `scripts/rules_core.py` (`includes`), `scripts/test-rules-core.sh`, `ci/goals.tsv`, `core/README.md` (building) |
| P1-4 | P1-3; D20 | `scripts/rules_core.py` (`speed`), `scripts/test-rules-core.sh`, `docs/gates.md` |
| P1-5 | P1-1, P1-2, P1-4 | this file (§9) |
| P2-1 | P1-5 | `scripts/rules_core.py` (`state`, `ledger`), `scripts/test-rules-core.sh`, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `scripts/state-functions.txt`, `scripts/ledger-functions.txt` |
| P2-2 | P2-1 | `core/src/sema.c`, the new files of §4.3, `core/src/ledger.c`, `core/src/sema_int.h`, `scripts/layers.txt`, `scripts/unknown-exceptions.txt`, `core/README.md` (layers), `docs/gates.md`, this file (§4.3) |
| P2-3 | P2-2 | `core/src/decl.c`, `core/src/run.c`, `core/src/sema_int.h`, `scripts/deciders.txt`, `scripts/test-check-layers.sh`, this file (§4.9) |
| P2-4 | P2-3 | this file (§9) |
| P3-1 | P2-4; D9 | the files of the check, `core/src/sema_int.h`, `core/src/estimate.h`, `core/src/estimate.c`, `core/src/estimate_stage.c`, `core/src/plan.h`, `core/src/plan.c`, `core/src/ir_out.c`, `core/src/record_out.c`, `core/src/plan_out.c`, `core/src/run.c`, `scripts/unknown-exceptions.txt`, `scripts/check-layers.py` (`REQUESTS`), `scripts/test-check-layers.sh`, this file (§4.4) |
| P3-2 | P3-1 | `core/src/state.c`, `core/src/call.c`, `core/src/eval.c`, `core/src/dish.c`, `core/src/require.c`, `core/src/ir_record.c`, `core/src/sema_int.h` |
| P3-3 | P3-2; D9 | `scripts/check-layers.py`, `scripts/test-check-layers.sh`, `scripts/layers.txt`, `docs/gates.md`, `core/README.md` (layers) |
| P3-4 | P3-3 | `core/src/run.c`, the check files of the calls it moves, `scripts/check-layers.py` and its cases if the order rule is added, this file (§4.9) |
| P3-5 | P3-4 | `core/src/plan.c`, `core/src/call.c`, `core/src/plan_out.c`, `core/src/dish.c`, `core/src/sched.c`, `core/src/ir_out.c`, this file (§4.9) |
| P3-6 | P3-5 | this file (§9) |
| P4-1 | P3-6 | `core/src/plan.c`, `core/src/require.c`, `core/src/allergen.c` (if B2 left the dirt mark text), `core/src/lang_items.def`, `scripts/lang-items-allow.txt` (if asked) |
| P4-2 | P4-1; D16 | `core/src/fields.def`, `core/src/estimate_fields.def`, every file of `core/src` with a literal field name, `scripts/check-tables.py`, `scripts/test-check-tables.sh`, `scripts/rules_core.py` (`field-names`, `unread-fields`), `scripts/test-rules-core.sh`, the readers §3.1 finds, `ci/goals.tsv` |
| P4-3 | P4-2 | `core/src/buf.c`, `core/src/buf.h`, the 16 loops' files, `core/src/ir_out.c`, `core/src/record_out.c`, `scripts/rules_core.py` (`writers`), `scripts/test-rules-core.sh`, `ci/goals.tsv` |
| P4-4 | P4-3; D14 | the files that write the narration (`core/src/ir_record.c`, `eval.c`, `serve.c`, `dish.c`), `core/src/run.c` |
| P4-5 | P4-4 | this file (§9) |
| P5-1 | P4-5; D12 | `scripts/rules_core.py` (`size`), `scripts/test-rules-core.sh`, `ci/goals.tsv`, `docs/gates.md` |
| P5-2 | P5-1 | this file; for its findings, the files of the part they concern |
| P5-3 | P5-2 | this file (§9) |
| P5-4 | P5-3 | this file, `plans/README.md`, `.rulesync/rules/overview.md`, the generated agent files, `ci/goals.tsv` |

P1-1, P1-2 and P1-3 touch no file in common and run beside each other, each in its own worktree; P1-4 changes
`scripts/rules_core.py` and `scripts/test-rules-core.sh` as P1-3 does and runs after it. Phases 2 to 4 run
in order: each task edits the bodies the one before it moved or reshaped, and P4-1 to P4-4 each touch the files of
the check; a task's commits rebase onto the last before it starts. P3-1 and P3-3 both change
`scripts/check-layers.py` (the `ask` pattern, then the new rules) and run in order.

---

## 8. Handed to the user

- Whether the files of §4.3 and the parts of §4.4 are the concerns a reader looks for (a person opening `call.c` to read what a call does); which parts a file names is decided by the rules `reach` and `write` — Reason a command cannot decide: the checks prove that the code moved without a change and that the layers hold; whether a split lowers a reader's load is a reading, which the playbook's step 7 asks a person to confirm.
- The names of §4.3 and §4.4 (`ir_record.c`, `irb`, `asks`, `settled`), which plans E and F will use; that each name stands at `HEAD` as the tables give it is decided by commands (§5.3, P5-2's audit) — Reason a command cannot decide: a name's clarity is a person's reading; the checks only keep the names unique.

---

## 9. Record

Only three kinds of line: the range start, the phase gates and the end. This plan writes no `- Changed output:` line
(D3, D5). Facts found while working change §3, §4 and §5 directly.

- Range start: d617d9951e23a975136c2a8d9e747491974aace6
- Not run on this machine (`G-CS-PUSH`), the 11 goals of CI-only tools:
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
- Phase gate P0-2: `G-CS-SAME` against itself `compare: 2916 contexts, 87107 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; push `7a2344dc` (the start); ci.yml run 50324337201 and agents.yml run 50324338935 succeeded.
- Phase gate P1-5 (after P1-1 to P1-4): `push-local: 53 goals, 53 passed, 0 failed, 11 not run` (a first run failed `G-REPO-VERSION` and the self-test of `scripts/bump-version.sh`: P1-1's `wash/food-key-long.out` wrote the versions as literals, mended by `9785e718` with the goldens' placeholders); `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CS-SURFACE` `surface: 0 0 0 0 0`; `G-CS-SHAPE` `shape: 1 1 6 18 1 7 9 0 14 5`; `G-CS-EXTERN` `extern: 317 functions, 1 only in their own file`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `9785e718`; ci.yml run 50336589288 and agents.yml run 50336589255 succeeded.
- Phase gate P2-4 (after P2-1 to P2-3): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CS-SURFACE` `surface: 0 0 0 0 0`; `G-CS-SHAPE` `shape: 0 0 6 18 1 7 0 0 14 0`; `G-CS-EXTERN` `extern: 440 functions, 1 only in their own file`; `G-CS-MUTANTS` `mutants: 540 cases, 6148 mutants`, `compare: 21183 contexts, 286454 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `240e6c8c`; ci.yml run 50348404174 and agents.yml run 50348403758 succeeded.
- Phase gate P3-6 (after P3-1 to P3-5): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed` with gcc and with `CC=clang`; `G-CS-SURFACE` `surface: 0 0 0 0 0`; `G-CS-SHAPE` `shape: 0 0 0 0 0 7 0 0 0 0`; `G-CS-EXTERN` `extern: 447 functions, 1 only in their own file`; `G-CS-ORDER` `order: 29 calls, 1 late` (§4.9); `G-CS-MUTANTS` `mutants: 540 cases, 6148 mutants`, `compare: 21183 contexts, 286454 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `adb0b582`; ci.yml run 50376514060 succeeded on its re-run of the failed jobs (the first run's `wasm` job could not reach github.com to fetch Emscripten, and `tools` failed with it) and agents.yml run 50376514032 succeeded.
- Phase gate P4-5 (after P4-1 to P4-4): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CS-SURFACE` `surface: 0 0 0 0 0`; `G-CS-SHAPE` `shape: 0 0 0 0 0 0 0 0 0 0`; `G-CS-EXTERN` `extern: 450 functions, 1 only in their own file`; `G-CS-MUTANTS` `mutants: 540 cases, 6148 mutants`, `compare: 21183 contexts, 286454 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CS-LINT-TIME` `lint-time: ok`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `78e283ce`; ci.yml run 50393020381 and agents.yml run 50393020419 succeeded.
- Last gate P5-3 (after P5-1, the audit P5-2 and `ozni_sema_limit_diag_at` made `static`): `push-local: 53 goals, 53 passed, 0 failed, 11 not run`; `G-CS-SAME` `compare: 2922 contexts, 87271 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed` with gcc and with `CC=clang`; `G-CS-SURFACE` `surface: 0 0 0 0 0`; `G-CS-SHAPE` `shape: 0 0 0 0 0 0 0 0 0 0`; `G-CS-EXTERN` `extern: 449 functions, 0 only in their own file`; `G-CS-ORDER` `order: 29 calls, 1 late` (`ozni_limit_steps`, §4.9); `G-CS-MUTANTS` `mutants: 540 cases, 6148 mutants`, `compare: 21183 contexts, 286454 runs, 0 differ, 0 allowed, 0 stale, 0.0% allowed`; `G-CS-LINT-TIME` `lint-time: ok`; `G-CORE-SPEED` and `G-REPO-PUBLIC` pass; push `3e7433d5`; ci.yml run 50400514774 and agents.yml run 50400514715 succeeded.
- End (2026-12-19): the check of the core lives in the 15 files of §4.3 (`sema.c` 125 lines, the largest `eval.c`), `struct sema` holds `pr`, `c` and 12 parts by layer, the analysis's, the schedule's and the driver's opaque to the check, and the notes are arguments; the layer check's rules `parts`, `reach` and `write` hold them; `eval_entry` calls the layers in order but `ozni_limit_steps` (§4.9); no function passes 250 lines and no file 2,500 (`G-CORE-SIZE`); `core/src` is a private include folder (`G-CORE-INCLUDES`); a cut, a burner and a wash mark's food are keyed by values; the field tables give each row an identifier (`G-CORE-FIELD-NAMES`); one function writes decimal digits and one a JSON name (`G-CORE-WRITERS`); `G-CORE-SPEED` times a recipe of 80 chains; no output changed (`G-CS-SAME` and `G-CS-MUTANTS` at 0 at every gate). Handed on: §4.9's list to plans E and F (the definition checks made twice, the string writers, `ozni_defcheck`'s place, `ozni_limit_steps`, the results the analysis and the schedule write into the check's parts).

---

## 10. Risks

- **R1. Plans B2 and C move the code first**: B2 changes the allergens' code and C the entries' (§3), so the map of
  §4.3 and §4.4 is the writing's; P0-1 takes it again (§3.1), P2-2 makes §4.3 exact and P3-1 §4.4, and plans E and F
  read the names from the tables as they stand then.
- **R2. `git blame` loses the history of moved lines**: a move commit makes the moved lines its own. `git blame -C -C`
  follows lines moved between files of one commit, and a move commit changes no body (`G-CS-MOVE`), so the history
  is one step further back. Each move commit's message names the functions it moves and their file of origin.
- **R3. `build-plain.sh` builds the range start**: `G-CS-SAME` builds the range start with `HEAD`'s
  `scripts/build-plain.sh`; P1-3 keeps `-Icore/src` for every part, which the range start needs, so an older commit
  still builds (S13).
- **R4. A rename breaks a symbol or a name**: a `static` function that becomes shared is renamed `ozni_sema_NAME`
  (`symbols_prefixed`); a name already taken or shared by two files' statics is renamed with a `Renamed:` line of
  the commit message, which `G-CS-MOVE` reads, or it counts a change (D8).
- **R5. The check is slower across files**: a helper that was `static` in one file and is now called across files may
  no longer be inlined (no link-time optimization in the builds). `G-CS-TIME` (`G-CORE-SPEED`) measures the three
  commands at each gate from P1-5 (D20); a helper that costs time is kept `static inline` in `sema_int.h`, which
  `G-CS-MOVE` reads as a move.
- **R6. A reorder changes an output**: the diagnostics are sorted by file, start, code and arguments (§3), so only
  diagnostics equal in all four can swap; but some steps read a table's position or count (`schedule_unknown`'s
  second run, the fix attached to the last diagnostic, the ledger's counts before and after, `limit_hit`, §3), where
  a moved call changes what follows. `G-CS-SAME` compares the outputs byte for byte, and a reorder that changes one
  is not made (D13); S1's order row breaks it on purpose once.
- **R7. An allocation moves**: the parts allocate their tables where `run.c` allocated them; a changed order of
  allocations changes which allocation `--fail-alloc-at N` fails. `tests/golden/diag/out-of-memory.ozen` fails the
  third allocation, before the check (§3), and `G-CS-SAME` runs it; a failed allocation prints the `MAC004` line alone
  in every mode, so the point does not change the bytes; `G-CORE-OOM` wants no failure at any point, not a number of
  points.
- **R8. The pre-commit limit and the size of Phase 2**: P2-2's move commits can pass 30 unpushed commits; the task
  pushes when it nears the limit, after `G-CS-MOVE` and `G-CS-SAME` hold, rather than using `OZEN_UNPUSHED_OK`.
- **R9. The field identifiers meet plan B1's column**: B1 adds a column to `fields.def` (`ONCE`/`EACH`), and D16 adds
  another; P4-2 reads the table as B1 left it, and the readers §3.1 lists change in the same
  commit.
- **R10. A note's lifetime crosses nested calls**: a member set by one statement and cleared by a nested block
  (`eval_make` calling `ozni_sema_eval_block`, D10) is read differently when it becomes an argument that the nested
  call does not clear. P3-2's harness keeps the members beside the arguments and stops where a read differs, over the
  comparison's inputs and D7's mutants; a note struct left unset where the member was zero shows under
  clang (S53).
- **R11. The interning order changes**: dropping the text keys (D15) interns fewer names and in another order, so
  names get other identifiers; no output orders by a name's identifier (P4-1 confirms with the harness and
  `G-CS-SAME`), and a step that did would show in the comparison.
- **R12. The stack grows**: the stages of a cut function and the note structs add frames to the recursive `eval`,
  `make` and `call`; the WebAssembly build has 8 MiB of stack (`cli/CMakeLists.txt`), and the `wasm` job runs the
  goldens at each gate (`G-CS-CI`). A deep golden that fails there is answered by passing the note by pointer and
  keeping large locals out of the recursive path.
