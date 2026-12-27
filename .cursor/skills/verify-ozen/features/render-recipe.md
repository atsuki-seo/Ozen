# Render a recipe

Render turns a checked recipe into reader-facing text. The English recipe kind lists ingredients and numbered steps.

## Sub-features

- `render-recipe-en` writes an English recipe with a title, ingredients, and steps.
- `render-needs-file` refuses to run with no file and no package.

## How to get to it (user POV)

- Run `ozen render --kind recipe --lang en FILE`.
- Run `ozen render --kind recipe --lang en --entry NAME` inside a package.

## Driving it with control-ozen

Preconditions:

- `control-ozen doctor` reports ready, including `node`.
- `$WORK/render/tea.ozen` is a copy of `fixtures/tea.ozen`.

- **Render English recipe.** Run `control-ozen cli --cwd "$WORK/render" --save render-recipe-en -- render --kind recipe --lang en tea.ozen`. Exit code `0`. Stdout starts with `# tea`, contains `## Ingredients`, `- water, 300 ml`, `## Steps`, and `Bring water to a boil`.
- **Missing file at repo-like cwd.** From an empty `$WORK/empty` with no `package.ozen`, run `control-ozen cli --cwd "$WORK/empty" --save render-needs-file -- render --kind recipe --lang en`. Exit code `2`. Stderr contains `no FILE given and no package.ozen`.
- **Proof.** Keep both `--save` directories. The successful render transcript is the user-visible recipe text.

## Gotchas

- `ozen render` needs `node`. Doctor fails when `node` is missing.
- `--kind`, `--lang`, `--dialect`, and `--stage` belong to `render` only. Passing them to `check` exits 2.
- Render output is phrasing, not a diagnostic dump. Do not assert `result ok` on recipe text.
