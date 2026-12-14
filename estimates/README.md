# The estimates package `estimates`

`estimates/` is the package `estimates`, written in Ozen and embedded in the compiler beside
[`std`](../stdlib/README.md). It holds the data of the approximate models that estimate what a
recipe does not write:

- [`prelude.ozen`](prelude.ozen): `enum Hardness { soft, medium, hard }`, which no estimate
  reads since the order of adding compares heating times; `property nominalCutSize`, sizes of
  cut styles, which no estimate reads either: a cut written without a size is estimated at the
  default size of `cut`. Both stay because their names are visible to the language. And
  `property riseTime`, the time to bring a liquid to the boil at each heat; and `property
  waitLimit`, the longest time a hazardous food may wait in waiting steps in a row.
- [`ingredients.ozen`](ingredients.ozen): an `estimates` section for ingredients of `std`,
  given with `extend ingredient`: the `thickness` of an ingredient and its `heating` times for
  each action.

What the estimates do with this data, and their diagnostics, are described in
[reference/estimates.md](../reference/estimates.md).

Its definitions are visible in every module, as those of `std` are, and the name `estimates`
is reserved for it. A project gives the data of its own ingredients in an `estimates` section,
or with `extend ingredient` for an ingredient of another module; the data of the project
replaces that of the package.

- `ozen debug embedded-estimates` prints the package as the compiler holds it.
- `ozen debug std-check` checks it together with `std`.
- A bundle does not copy it; its header names the estimates it was made with.

## Version

The `version` of [`package.ozen`](package.ozen) is the version of the estimates. It started at
`0.1.0` and is raised by hand whenever a model or a value changes, so that an estimate can be
traced to the data that gave it.

## Where the values come from

Every time here, each size of `nominalCutSize`, each rate of `riseTime` and `waitLimit` is a
provisional value,
`@source(provisional)`, a source declared in
[`stdlib/sources.ozen`](../stdlib/sources.ozen). The search for a primary source of each value
is recorded in [`spec/sources/search-log.yaml`](../spec/sources/search-log.yaml), under keys
such as `ingredients.Onion.estimates.heating.simmer.heatUp`. `tools/stdcheck/provenance.py
--module estimates` checks that each time has a source, and `tools/stdcheck/sources.py
--module estimates` that each provisional time has a search.
