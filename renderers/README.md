# The Ozen renderer

`renderers/` turns the JSON result into text and HTML. `ozen render --kind KIND` gives one
of five kinds:

- `recipe`: a recipe text;
- `schedule`: a schedule with a Gantt chart;
- `shopping`: a shopping list;
- `html`: a self-contained HTML page with print styles (the default);
- `settings`: a settings form generated from the type definitions.

`renderers/tools/render-all.mjs`, which the gates use to render the samples, also writes a
book for each sample: one HTML page of every entry of the sample. `ozen render` gives no book.

It is JavaScript with no build step, uses Mozilla's Fluent
([`renderers/vendor/fluent-bundle/`](vendor/fluent-bundle/)) for the phrases, and runs
in node and in browsers. `node renderers/tools/bundle.mjs` makes one file for WebViews.

## Example

`ozen render` calls the renderer through node. With this recipe,
`ozen render --kind recipe --lang en soup.ozen` prints:

<!-- file: soup.ozen -->
```ozen
recipe soup(servings: 2) {
  ingredients {
    water: 200 ml per serving
    onion: 0.5 pcs per serving
    carrot: 0.5 pcs per serving
  }
  let onionCut = onion |> peel |> cut(slice, 3 mm)
  let carrotCut = carrot |> peel |> cut(rollCut, 20 mm)
  let soup = simmer([water, onionCut, carrotCut], 15 min)
}
```

<!-- run: ozen render --kind recipe --lang en soup.ozen -->
```text
# soup

## Ingredients
- water, 400 ml
- onion, 1
- carrot, 1

## Steps
1. Peel onion, then cut into slices (3 mm).
2. Peel carrot, then cut into rolling wedges (20 mm).
3. Simmer water, onion, carrot over low heat for 15 min.
```

## Phrases

Phrases are layered as `std`, then the dependencies in the order of their package names, then
the project's own `phrases/<lang>.ftl`, and a later layer replaces a phrase of the same key; a
missing phrase falls back to English and then to a name made from the identifier. The phrases of
`std` are in [`phrases/`](../phrases/).

A phrase's key is the kind of the definition and its name in kebab case: `ingredient-buri`,
`action-cut`, `diag-unended`. A part of an ingredient takes `ingredient-TYPE-PART`
(`ingredient-buri-collar`) when there is one, and otherwise the ingredient's phrase and the
part's. A count (`pcs`) takes the counter `counter-TYPE` (`counter-carrot`) after the number,
or `counter-default` when there is none; the English counters are empty. The heading of a group
of steps (`@group(NAME)`) is the phrase `group-NAME`, or NAME split into words when there is
none.

The phrase of an action receives, beside each food argument `PARAM`, its kind as `PARAM-kind`:
`noodle`, `grain`, `root`, `leafy-vegetable`, `vegetable`, `meat`, `fish`, `fruit`, `dairy` or
`seasoning` from the food's traits, `egg` for an egg, and otherwise `other`. A phrase chooses its
words by it, as `action-wash` says `Rinse` for a grain.

`--lang` is `ja` (the default) or `en`; `--stage` (`adult` by default) and `--dialect`
(`kanto` by default) choose among the variants of a name, such as the names of a fish by its
size and region. `node renderers/tools/phrases-check.mjs` reports the actions without a phrase
and the arguments of a phrase that are not in the action's signature.

## Texts

The recipe text makes one sentence of the steps done one after another on the same food, as
in the example above. The schedule heads each course `Serve NAME (TIME)`; the work done between
courses, which needs no cook, goes under `During the meal`, and the work before the first
course is split into `Preparation` and `Cooking` at 30 minutes before it is served.

The shopping list adds up the amounts of the same food across the recipes of a menu.
