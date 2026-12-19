# The Ozen compiler core

`core/` is the compiler in C23 with no I/O of its own: parsing, imports, compile-time
evaluation, type checking (dimensions, states, linear use of quantities and resources),
the IR, and the scheduler. The [estimates](../reference/estimates.md) are a stage of their own
(`src/estimate_stage.c`): the check queues what it asks of them, and after each dish is
checked they read the data of the package [`estimates`](../estimates/README.md) and report
only `ASM010` and the codes of `EST`. `src/estimate_check.c` checks the estimates sections of
the project before the dishes, and those of the package under `ozen debug std-check`. The [`ozen` command](../cli/README.md) reads the files
and calls it, and the [platform bindings](../bindings/README.md) call it from Swift,
JavaScript, and JNI.

## Layers

Each file of `src/`, `include/` and `../cli/src/` belongs to one layer, listed in
[`scripts/layers.txt`](../scripts/layers.txt). From left to right:
base, check, analysis, schedule, output, driver and entry.

| Layer | Files |
|---|---|
| base | memory, strings, numbers, the context, the diagnostics and the tables of names (`lang_items.def`, `builtins.def`, `emit.def`, `diag_codes.def`, `diag_layers.def`) |
| check | lexing, parsing, resolving, the check of definitions (`defcheck.c`; its tables `fields.def` and `annotations.def`, and `keys.def`, the places where a key is chosen by the writer, each with the golden of `tests/golden/duplicates/` that writes its key twice), the walk that reports a key written twice in any of them (`keys.c`, `keys.h`), the check of the entries, whose files declare their functions in `sema_int.h` under the name of the file (the helpers each of its files uses, `sema.c`: interning, reporting a diagnostic and a limit, keeping a record for the estimates, entering a node, the narration's predicate; dimensions and units, `units.c`; foods, their copies for the records and kinds, `food.c`; the IR of a step and the steps' records, `ir_record.c`; the allergens of foods and declarations, `allergen.c`; kitchens and options, `config.c`; an action's requirements and the wash marks, `require.c`; the call of an action, its arguments, its time and `until:`, `call.c`; the evaluation of expressions and blocks, `eval.c`; serving, its plates, waves and vessels, `serve.c`; dishes, `make`, `choose` and the alternatives, `dish.c`; the record checks of `--record`, `record.c`; the definition checks that need the check's state, `decl.c`; which entries run, the setup of a run and the start and end of an entry, and the diagnostics reported once, `entry.c`), the levels of the diagnostics and the codes no relaxation lowers (`levels.c`, `diag_fixed.def`), the marks of the declarations whose errors leave the safety material of a food unknown (`safety.c`, `safety.h`), the ledger of amounts and safety (`ledger.c`: the tracking of values, the end of an entry, the values and parts that do not end, edibility and soil, whole sizes, the volume of a food and the capacities of a plate and of a step), the states of a food (`state.c`: its axes, the requirements and effects of an action, value arguments, `until:` and the checks of their definitions), the records of the steps and platings the estimates read, which name no model (`step_record.h`) |
| analysis | the estimates (`estimate.c`, `estimate_stage.c`, which chooses the models of each record of the check, `estimate_check.c`, `estimate_fields.def`, `estimate_items.def`) |
| schedule | the scheduler (`sched.c`) and the plan of a menu (`plan.c`) |
| output | the writers of the IR, the record, the plan and the definitions (`ir_out.c`, `record_out.c`, `plan_out.c`, `defs.c`, `render.c`) |
| driver | the steps of the entry and of a bundle (`run.c`, `check.c`, `bundle.c`) |
| entry | the public API (`api.c`, `include/ozen.h`) and the `ozen` command |

A file may include and call only what its own layer and the layers to its left define;
output files report no diagnostic and call no function that reports one, the check does not read
which outputs were asked for, a file of the base, check or schedule layer reports only the codes of its own layer
(`diag_layers.def`), the analysis reports only its own codes, and no other layer names them.
`scripts/check-layers.py` checks these rules and allows no exception, `scripts/rules_core.py state`
(`G-CORE-STATE`) keeps the functions of the states in `state.c`, and `scripts/rules_core.py ledger`
(`G-CORE-LEDGER`) keeps the functions of the ledger in `ledger.c`.

The state of the check of an entry is `struct sema` (`src/sema_int.h`): `pr`, `c` and one part for each layer and
concern, listed with its layer in `scripts/layers.txt` (`part:NAME<TAB>LAYER`). The parts of the check are members
by value; `settled` (analysis), `sched` (schedule) and `outputs` (driver) point to types that `sema_int.h` declares
and does not define, so a file of the check that reads one does not compile. A file names no part of a layer to its
right, and a file of the analysis, the schedule, the output or the driver layer writes no member through a part of
another layer: the analysis keeps its results in `settled`, and the schedule and the outputs read an estimated time or
origin through `ozni_estimate_step_time` and `ozni_estimate_slot` (`src/estimate.h`). A note that one
function leaves for another is an argument, not a member: `until_note`, `vessel_hint`, `alt_note` and `need_note`.

The check reads the text of the sources, so three uses pass it unseen:

- An edge through a table of data: a function pointer stored in a table and called elsewhere is not a name the
  caller uses. Telling it apart needs the types of the table, which a text scan does not have.
- An output request read under another name: a request passed as an argument, or copied into a field of another
  name, is read in the callee without its name. Following it needs the data flow of a compiler.
- Text passed through an argument: a string built in one layer and printed by another carries no mark of the layer
  that built it.

A diagnostic chosen through a variable is caught in the output layer, where any call of a reporting function is a
finding.

## Public API

The public API is [`core/include/ozen.h`](include/ozen.h) (`recipe_build` returns the
result as JSON). The JSON outputs follow the schemas in [`schemas/`](../schemas/)
(draft 2020-12), and `--format sarif` follows SARIF 2.1.0.

## Building

`scripts/build-core.sh` builds the core and the `ozen` command. See
[CONTRIBUTING.md](../CONTRIBUTING.md) for the four configurations and the golden tests.

The library `ozen_lib` gives its users only `include/`: `src/` is a private include folder
of the library. The parts that use the internal headers name it themselves: the `ozen`
command (`ozni.h` and `emit.def`), the unit tests, the OOM and std-check tests and the fuzz
targets in CMake, and `scripts/build-configs.sh` and `scripts/build-plain.sh`, which build
without CMake. `G-CORE-INCLUDES` (`scripts/rules_core.py includes`) refuses a public include
folder of `ozen_lib` other than `include/`, and any other tracked build file that passes
`core/src` as an include folder.
