---
root: true
targets: ["*"]
description: "Notes for AI agents working on Ozen"
globs: ["**/*"]
cursor:
  alwaysApply: true
  description: "Notes for AI agents working on Ozen"
  globs: []
---

# Notes for AI agents

`CLAUDE.md`, `AGENTS.md` and the other agent files are generated from `.rulesync/` by `scripts/rulesync.sh generate`. Edit `.rulesync/rules/overview.md` or `.rulesync/permissions.jsonc`, then generate; never edit the generated files.

## Language

- Files committed to this repository are written in English: source code, comments, developer-facing strings, commit messages, README files, documents under `docs/`, plans under `plans/`, YAML comments, scripts and build files.
- Exceptions:
  - The introduction page under `site/` is written in Japanese for its readers; its CSS and script comments stay in English.
  - The MEXT attribution wording is written in Japanese as MEXT requires.
  - Values in `phrases/ja.ftl` are Japanese; values in `phrases/en.ftl` are English.
  - Three plans that were written before this rule and are not carried out yet stay Japanese: `plans/ozen-cooking-feedback.md`, `plans/ozen-authoring-support.md` and `plans/ozen-dev-environment.md`. New text added to them is written in English.
- The language of chat and of work that is not committed (notes, drafts, plan reviews in progress) follows each person's own settings.

## Design rules

- Before adding a feature, decide its layer. The language (the core and the standard library) holds only what has one meaning, one check and one place: written values, data, declared results and their arithmetic. A model that predicts a state from time, size or temperature (heating, evaporation, phases) belongs to the estimates, outside the language. An estimate never decides a type or whether there is an error; it changes only `ASM010`, the codes of `EST` and the times (`G-API-ESTIMATES-LAYER`).
- Every new check runs at a gate that runs without being asked: list its goal in `scripts/lint.txt` (commit time) or `ci/goals.txt` (CI). A check that only a plan runs by hand is not a gate.
- Order the work by what it depends on, not by the dates of papers, talks or releases.

## Plans

Each plan names its goals in its §5; the commands in the §5 code blocks are authoritative, and `scripts/goals.sh` runs them. Work happens on `main`. Each plan's history range starts at the commit recorded in its §9. Each phase gate of a plan runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs of that push before the next phase starts; a plan does not leave its first CI run to its last phase. When a plan ends, its §9 records the result, the goals that keep a lasting rule move to `scripts/lint.txt` or to standing goals, and the rest are removed from `scripts/goals.sh`. A plan that has ended leaves none of its goals in `scripts/goals.sh`; a plan in progress lists its goals in `scripts/plan-goals.txt`, and they run by hand.

- `plans/ozen-roadmap.md`: the implementation plan; its goals are the `G-*` goals of its §5, and its range starts at the tag `plan-start`.
- `plans/ozen-syntax-refresh.md`: the syntax refresh, the test rewrite and the prototype removal; goals `G-RF-*`, from the tag `refresh-start`. The roadmap goals it lists in its §5 remain prerequisites.
- `plans/ozen-readme-compact.md`: the compact README and the per-folder documents; goals `G-RD-*`, from the tag `readme-start`.
- `plans/ozen-quantity-checks.md`: checking quantity arguments and non-positive amounts; goals `G-QC-*`, from the tag `qc-start`.
- `plans/ozen-cooking-feedback.md`: the cooking feedback (cracking eggs, `until:` and subject-first calls); goals `G-FB-*`, from the tag `fb-start`.
- `plans/ozen-dev-setup.md`: agent rules, the development setup, English documents, the reference and releases; goals `G-DS-*`, from the tag `ds-start`.
- `plans/ozen-record-checks.md`: using Ozen as a checkable record (unstated and supplied values, sources, positions and the record checks); goals `G-RC-*`, from the tag `rc-start`.
- `plans/ozen-language-restructure.md`: restructuring the language (removed syntax, the definition stage, general rules for arguments, composites and effects, menus and people, one path for the outputs); goals `G-LR-*`, from the tag `lr-start`.
- `plans/ozen-estimates-split.md`: moving the approximate models out of the language (the estimates stage and its package, the estimate of `until:`, the order of adding and liquid composites); goals `G-ES-*`, from the tag `es-start`.
- `plans/ozen-gates-repair.md`: repairing the verification gates (every check runs at a gate and fails on empty input or a missing tool, no check relies on a plan, the weekly schedule); goals `G-GR-*`, from the tag `gr-start`.
- `plans/ozen-gate-escapes.md`: closing the escapes of the gates (goals with no checks, hidden zero counts, plan goals, swallowed failures in the workflows, tools outside the fixed list, the pushed commits and the addresses); goals `G-GE-*`, from the tag `ge-start`.
- `plans/ozen-layer-boundaries.md`: the layer boundaries and the tables (the comparison of outputs, the layer check and the table checks, the split of `sema.c` into layers); goals `G-LB-*`, from the tag `lb-start`.
- `plans/ozen-estimates-rest.md`: the rest of the estimates boundary (the C1 lines, the food of `until:`, the checks of the estimates data in the analysis, the variants of the estimates layer check), with the changed outputs listed; goals `G-ER-*`, from the tag `er-start`.
- `plans/ozen-gate-feedback.md`: moving the gates forward and making them speak and stop (commit-time checks of the sources, the details of a failing goal, the local push class, red `main`, the conditions of the CI jobs and the wait of the release); goals `G-GF-*`, from the commit recorded in its §9. In progress: its goals are in scripts/plan-goals.txt.

## Publishing

- The repository is public (`atsuki-seo/Ozen`). Never publish a personal email address: commits must use the GitHub noreply address `146819854+atsuki-seo@users.noreply.github.com` (set as this repository's `user.email`), and tracked files must not contain a personal address.
- Run `scripts/goals.sh G-REPO-NOREPLY` before every push. The pre-push hook in `.githooks/` runs it too; `scripts/setup.sh` turns the hook on.
- The pre-commit hook runs the lint goals (`scripts/goals.sh --lint`). Fix what it reports; do not skip it with `--no-verify`.
