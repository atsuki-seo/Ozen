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
  - The queries and the consulted titles of `spec/sources/search-log.yaml` and the quotes of sources (`stdlib/sources.ozen`, `spec/vocab/sources.yaml`) are kept as written; a search's `reason` is English.
  - A list of candidates that was written before this rule and is not carried out yet stays Japanese: `plans/ozen-authoring-support.md`. New text added to it is written in English.
- The language of chat and of work that is not committed (notes, drafts, plan reviews in progress) follows each person's own settings.

## Design rules

- Before adding a feature, decide its layer. The language (the core and the standard library) holds only what has one meaning, one check and one place: written values, data, declared results and their arithmetic. A model that predicts a state from time, size or temperature (heating, evaporation, phases) belongs to the estimates, outside the language. An estimate never decides a type or whether there is an error; it changes only `ASM010`, the codes of `EST` and the times (`G-API-ESTIMATES-LAYER`).
- Every new check runs at a gate that runs without being asked: give its goal a row in `ci/goals.tsv` with the gate `lint` or `lint2` (commit time) or a job of `ci/jobs.txt` (CI). A check that only a plan runs by hand is not a gate.
- Order the work by what it depends on, not by the dates of papers, talks or releases.

## Plans

Each plan names its goals in its §5; the commands in the §5 code blocks are authoritative. Work happens on `main`. Each plan's history range starts at the commit recorded in its §9. Each phase gate of a plan runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs of that push before the next phase starts; a plan does not leave its first CI run to its last phase. When a plan ends, its §9 records the result, the goals that keep a lasting rule get a gate of their own in `ci/goals.tsv`, the rest are removed from it, and the plan file leaves `plans/` for a line in `plans/README.md`, the index of ended plans. A plan in progress is listed here with the words `In progress.`; its goals run by hand, as the commands of its §5 or as rows of `ci/goals.tsv` with the gate `plan:PLAN-FILE`.

- `plans/ozen-gate-exceptions.md`: the gates' exceptions, dead lines, counts of items and the rules the plans made again (plan A); goals `G-GX-*`. In progress.
- `plans/ozen-authoring-support.md`: candidates for making Ozen easier to write for people and agents; not started.
- The plans of the eighth structure review, written and not started; they run on `main` in the order A and G (side by side), B1, B2 (release `0.9.0`), C, D, E, F (release `0.10.0`), each decided at its P0-1:
  - `plans/ozen-docs-one-place.md` (G): the rules of the language written only in `reference/`; documents and data no one reads removed.
  - `plans/ozen-duplicates.md` (B1): a key, field, axis or argument written twice is one error everywhere.
  - `plans/ozen-safety-closed.md` (B2): a safety judgement is never dropped by an error, a relaxed diagnostic, a dependency or a shadowing name.
  - `plans/ozen-cli-entries.md` (C): the CLI's arguments that select nothing or drop a value are errors; one way to find the entries.
  - `plans/ozen-core-split.md` (D): `sema.c` and `struct sema` split by layer, with no change of output.
  - `plans/ozen-one-judgment.md` (E): units, people, built-ins, definitions and limits each judged in one place.
  - `plans/ozen-estimates-boundary.md` (F): the estimates choose their own models from a neutral record; heating steps with no data are said so.

## Publishing

- The repository is public (`atsuki-seo/Ozen`). Never publish a personal email address: commits use a GitHub noreply address, and every address in a commit, a tag or a tracked file matches a line of `scripts/email-allowed.txt`. The owner's clone is set up with `scripts/setup.sh --maintainer`, and its commits use the noreply address `146819854+atsuki-seo@users.noreply.github.com` (set as this repository's `user.email`).
- Run `scripts/goals.sh G-REPO-NOREPLY` before every push. The pre-push hook in `.githooks/` runs it too; `scripts/setup.sh` turns the hook on.
- The pre-commit hook runs the lint goals (`scripts/goals.sh --lint`). Fix what it reports; do not skip it with `--no-verify`.
- The gates and the two tiers (contributor and maintainer) are described in `docs/gates.md`.
