# Language A: checkable recipes and menus

- Written: 2026-12-27
- Source: the owner's request of 2026-12-27 to implement Ozen's A (strict description and sharing of recipes and menus) inside the language. Authoring decisions used as given: Q2 (`ozen check` defaults to English, `--lang ja` for Japanese), Q3 (apply only a unique fix candidate, never a `SAF` fix), Q6 (canonical form is subject-first `|>`). C13, C23 and C11 are done. C24 is not made. The candidate list `plans/ozen-authoring-support.md` is not this plan.
- Repository: `atsuki-seo/Ozen`, on `main`. Range start: `ab7d1978`.
- Rules: `.rulesync/rules/overview.md`, `docs/concept.md` (language vs estimates), `docs/gates.md`. Estimates keep their current behaviour. Taste, heating time, evaporation and order stay outside the language.

## 0. How to read this plan

Work proceeds in the eight stages of §1, in dependency order. Each stage ends in a commit after its checks pass. Output-changing edits and output-preserving moves stay in separate commits. Expected outputs and the implementation they follow stay in separate commits (`G-REPO-SEPARATION`). This run does not push.

The candidate list's state table is from 0.8.0. §2 records the probes taken at 0.10.0 (`ab7d1978`, `ozen 0.10.0`) before any change.

## 1. Goal and scope

**Goal.** A cook or an agent writes a recipe in `std`'s vocabulary, `ozen check` reports mistakes with a readable diagnostic, a unique fix can be applied, the recipe can be passed with `ozen bundle`, and the same `ozen check` on the other side accepts or rejects it. The scheduler still assigns who does what when from written times, `std` action times and resource limits.

### In scope

1. Diagnostics a reader can act on: close-name candidates, no `LIN006` cascade from an unknown name, `related` on a cause at another span, source lines with `^~~~`, subject-first fixes, `TYP036` wording that matches selection by name (C1, C2, C3, C5, C10, C26).
2. Fixes as a span plus replacement text, in JSON and SARIF; `ozen fix` or `check --apply-fixes`; unique candidates only; no `SAF` fixes (C8, C9).
3. `ozen check --lang ja|en` using `phrases/` `diag-*`; syntax errors that name the expected token; `ozen explain`; `ozen doc`; a list of each value's type and state; Japanese and English words for `std` traits; `type` fields and `check` in `ozen debug definitions` (C4, C6, C7, C12, C15, C27, C28).
4. `ozen fmt` with subject-first canonical form; a diagnostic on the call form that does not change meaning (C18, C19).
5. One document of the compatibility promise (C25).
6. Language checks that need only written values and declarations: heating declares a `temp` change; `Beef` block vs mince `minDoneness`; Length unit `in`. No heating-time model.
7. A closed list of `std` ingredients and the actions `bake`, `steam`, `grill`. No heating model. Missing models stay `EST016`.
8. After 1–7: C14 (`_`), C16 (two-version diff), C17 (`--watch`), C20 (`ozen new`). Not C21 or C22.

### Out of scope

- Estimates models, replacing provisional heating values, reducing `EST016`.
- Taste, appearance, optimal heat or optimal heating time as a type or an error.
- LSP, highlighting, MCP, Cooklang, robots, sensors, network sync.
- Holding resources beyond the current holding tool, preparation time, no-gap continuation, container contents, steps inside a running step, appliance settings. These stay design notes: each would add new language meaning, and A already checks a written procedure with the current meaning.
- Ingredients and actions outside the closed list of stage 7, except a sample alias that already stands in for a missing ingredient.

## 2. State at 0.10.0

Taken on 2026-12-27 at `ab7d1978` with `build/core-gcc-release/ozen` (`ozen 0.10.0`). Probes lived in `/tmp/ozen-a-baseline`.

| Item | State | Evidence |
| --- | --- | --- |
| C1 | applies | `simer` gives `NAM001 undefined` and nothing more |
| C2 | applies | unknown `simer` leaves `water` as `LIN006 unended` |
| C3 | partly done | `LIN001 doubleUse` JSON has `related: []` |
| C5 | applies | text output has no source line and no `^~~~` |
| C10 | applies | `--fixes` prints `peel(onion)` |
| C26 | applies | `--deny TYP901` is `NAM017`; `TYP036` still asks for a code |
| C8 | applies | `fixes` items are strings |
| C9 | applies | no `ozen fix`; `--apply-fixes` is unknown |
| C4 | applies | `ozen check --lang ja` exits 2 |
| C6 | applies | `boil(water 3 min)` is `SYN003 unexpectedToken` with `args=["3"]` |
| C7, C12, C18, C20 | applies | `explain`, `doc`, `fmt`, `new` print the usage, exit 2 |
| C15 | partly done | `--emit types` lists kitchen fields only |
| C19 | applies | `cut(peel(onion), slice, 3 mm)` checks ok |
| C27 | applies | no `trait-` phrase keys |
| C28 | applies | `type` members are not printed (`ozen debug definitions` needs a well-formed `check`) |
| C14 | applies | `carrot \|> _` is `NAM001` for `_` |
| C16, C17 | applies | no two-version diff; `--watch` unknown |
| heating `temp` | applies | `simmer`/`fry` do not change `temp` (`reference/language.md`) |
| Beef mince | applies | `Beef` `minDoneness: surface`; README says mince is not distinguished |
| inch | applies | `1 in` is `SYN009 reservedWord`; `in` is a keyword |

## 3. Design

Diagnostic data stays on `ozni_diag`. A close name is an extra argument and, when unique, a fix. A food records the span of its first use so `LIN001` can fill `related`. An unknown call mentions its argument values so they are not also `LIN006`. Text output keeps the current first line and adds the source line and marks. Fixes become `{span, replacement}` in stage 2; stage 1 only changes the replacement text to subject-first form.

`in` is a reserved word used in `Time in 0 s<..`. Stage 6 keeps the keyword and accepts `in` as a Length unit after a number, the same way a reserved word is already allowed as a field name.

Heating actions declare `temp: hot` (or the existing `warm` / `boiling` where that is already the meaning). Duration is not judged.

`Beef` keeps `minDoneness: surface` for a block. A leaf whose `form` is `pieces(mince, …)` uses `minDoneness: done`.

## 4. Sequence

Each stage is one implementation commit and, when outputs change, one expected-output commit. Lasting checks get a `lint`, `lint2` or CI job row.

## 5. Goals

Prerequisite goals: `G-CORE-GOLDEN`, `G-CLI-TESTS`, `G-STD-LISTS`, `G-DOCS-EXAMPLES`, `G-DOCS-LINKS`, `G-CLI-FLAGS`.

Plan goals, run by hand as `plan:plans/ozen-language-a.md` until a lasting row exists:

```bash
# G-LA-PROBES: the stage probes of this plan
python3 -B scripts/check-language-a.py --ozen build/core-gcc-release/ozen
```

A lasting row is added when a stage lands.

## 6. Decisions

- D1. Close names use edit distance; a fix is emitted only for a unique best candidate.
- D2. Unknown-call arguments are mentioned, which is the existing path for a refused value (`ozni_sema_refuse`).
- D3. `related.kind` gains `firstUse` beside `via`.
- D4. Canonical form is subject-first `|>` (Q6).
- D5. `in` stays reserved as a keyword and is accepted as a unit after a number.
- D6. Heating sets `temp` by declaration; estimates still own duration.
- D7. Beef mince is distinguished by `form: pieces(mince, …)`, not by a new ingredient.

## 7. Out of scope leftovers

Design only, not implemented: holding beyond the current holding tool, preparation time, no-gap continuation, container contents, steps inside a running step, appliance settings.

## 8. Verification

Each stage runs `scripts/build-core.sh --only core-gcc-release`, the stage probes, `scripts/goals.sh --lint`, and the goldens the stage changes. Stage 7 also runs `G-STD-LISTS`.

## 9. Record

- Range start: `ab7d1978`.
