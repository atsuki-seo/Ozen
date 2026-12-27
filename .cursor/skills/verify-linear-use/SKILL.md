---
name: verify-linear-use
description: Check that Ozen still reports double use (LIN001), unended values (LIN006), and insufficient portions (LIN002) on a bounded exhaustive set of recipes. Use when a change touches ledger.c, eval.c, food.c, call.c, serve.c, dish.c, or linear diagnostics.
---

# Verify linear use

**Property.** Every food value in a recipe is used at most once, every leftover amount is reported, and a portion that asks for more than remains is refused.

**Harm.** A missed `LIN001` lets a cook follow a recipe that uses the same rice twice. A missed `LIN006` hides a forgotten ingredient. A missed `LIN002` hides a split that takes more than the food holds.

**Tool.** CBMC, TLA+, and z3 are not installed on this machine, and no C verifier is on `PATH`. This skill therefore runs the real `ozen` compiler on every recipe in a bounded grammar (one or two ingredients; wash, boil, discard, store, list, and `/ 2` portions). It does not model the checker in another language.

## Scope

Verified, for the cases in `check-linear-use.py`:

- unused ingredient → `LIN006`
- wash / boil then discard or store, or wash as the recipe result → no `LIN` code
- second use of a consumed name, including `discard` twice and `[washed, washed]` → `LIN001`
- `/ 2` once with the rest unused → `LIN006`
- `/ 2` twice with both halves ended → no `LIN` code
- `/ 2` three times → `LIN002`
- two ingredients, each combination of used / unused / used twice

Not covered: menus, `make`, plating, `choose`, absorbed water, estimates, kitchens, or recipes outside this grammar. `SAF001` and `SCH009` may appear; the check ignores them. A pass covers these cases, not every recipe.

## Coverage

| File | Functions |
| --- | --- |
| `core/src/ledger.c` | `ozni_sema_use_food`, `ozni_sema_consume`, `ozni_sema_report_left`, `ozni_sema_report_ended_items`, `report_unused` |
| `core/src/eval.c` | portion divide (`f->consumed` / `f->divided` around the `/` node), consume on use |
| `core/src/food.c` | consume of list items |
| `core/src/call.c` | consume of action arguments |
| `core/src/diag_codes.def` | `LIN001`, `LIN002`, `LIN006` |

Sync commit: `e1a4beadf34f373a8b20d0f49ab851836a8b460e`

If any covered file changed after that commit, rerun the check, confirm the cases still match the code, then move the sync commit forward. Do not move it on a failed run.

## Run

From the repository root, with `build/core-gcc-release/ozen` built (`scripts/build-core.sh --only core-gcc-release`):

```bash
python3 -B .cursor/skills/verify-linear-use/check-linear-use.py --ozen build/core-gcc-release/ozen
```

Pass: last line `linear-use: N cases, 0 findings` and exit 0.

## Reading a failure

A `finding:` line names the case and the LIN codes wanted versus got. Open the recipe text in `check-linear-use.py` for that case name. Reproduce with:

```bash
build/core-gcc-release/ozen check --format json PATH.ozen
```

If the compiler is right and the expected set is wrong, the case is a modeling error: fix the case, do not weaken the property. If the compiler missed `LIN001`, `LIN006`, or `LIN002`, that is a product bug. Report the recipe and the JSON; do not change the compiler unless asked.

A crash or non-JSON stdout is a finding.

## After a change

1. If the change is outside the coverage table, this skill does not apply.
2. Rebuild `ozen`.
3. Run the command above.
4. On a pass, update the sync commit to `HEAD` only after reading the covered functions again.
