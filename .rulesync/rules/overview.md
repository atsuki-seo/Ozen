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
  - Two lists of candidates that were written before this rule and are not carried out yet stay Japanese: `plans/ozen-authoring-support.md` and `plans/ozen-dev-environment.md`. New text added to them is written in English.
- The language of chat and of work that is not committed (notes, drafts, plan reviews in progress) follows each person's own settings.

## Design rules

- Before adding a feature, decide its layer. The language (the core and the standard library) holds only what has one meaning, one check and one place: written values, data, declared results and their arithmetic. A model that predicts a state from time, size or temperature (heating, evaporation, phases) belongs to the estimates, outside the language. An estimate never decides a type or whether there is an error; it changes only `ASM010`, the codes of `EST` and the times (`G-API-ESTIMATES-LAYER`).
- Every new check runs at a gate that runs without being asked: give its goal a row in `ci/goals.tsv` with the gate `lint` or `lint2` (commit time) or a job of `ci/jobs.txt` (CI). A check that only a plan runs by hand is not a gate.
- Order the work by what it depends on, not by the dates of papers, talks or releases.

## Plans

Each plan names its goals in its §5; the commands in the §5 code blocks are authoritative. Work happens on `main`. Each plan's history range starts at the commit recorded in its §9. Each phase gate of a plan runs `scripts/goals.sh --push-local`, pushes, and reads the CI runs of that push before the next phase starts; a plan does not leave its first CI run to its last phase. When a plan ends, its §9 records the result, the goals that keep a lasting rule move to `scripts/lint.txt` or to standing goals, the rest are removed from `ci/goals.tsv`, and the plan file leaves `plans/` for a line in `plans/README.md`, the index of ended plans. A plan in progress is listed here with the words `In progress.`; its goals run by hand, as the commands of its §5 or as rows of `ci/goals.tsv` with the gate `plan:PLAN-FILE`.

- `plans/ozen-gate-simplify.md`: a table of goals and one runner in place of the hand-written goals and their parser, and smoke tests for the process scripts; goals `G-GS-*`. In progress.
- `plans/ozen-authoring-support.md`: candidates for making Ozen easier to write for people and agents; not started.
- `plans/ozen-dev-environment.md`: candidates for the development setups and documents for each kind of reader; not started.

## Publishing

- The repository is public (`atsuki-seo/Ozen`). Never publish a personal email address: commits use a GitHub noreply address, and every address in a commit, a tag or a tracked file matches a line of `scripts/email-allowed.txt`. The owner's clone is set up with `scripts/setup.sh --maintainer`, and its commits use the noreply address `146819854+atsuki-seo@users.noreply.github.com` (set as this repository's `user.email`).
- Run `scripts/goals.sh G-REPO-NOREPLY` before every push. The pre-push hook in `.githooks/` runs it too; `scripts/setup.sh` turns the hook on.
- The pre-commit hook runs the lint goals (`scripts/goals.sh --lint`). Fix what it reports; do not skip it with `--no-verify`.
- The gates and the two tiers (contributor and maintainer) are described in `docs/gates.md`.
