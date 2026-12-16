# The estimates package `estimates`

`estimates/` is the package `estimates`, written in Ozen and embedded in the compiler beside
[`std`](../stdlib/README.md). It holds the data of the approximate models that estimate what a
recipe does not write:

- [`prelude.ozen`](prelude.ozen): `enum Hardness { soft, medium, hard }`, which no estimate
  reads since the order of adding compares heating times; `property nominalCutSize`, sizes of
  cut styles, which no estimate reads either: a cut written without a size is estimated at the
  default size of `cut`. Both stay, and `nominalCutSize` keeps its checks (`EST010`,
  `EST012`), until a version of the package removes them: the language no longer sees the
  package's names outside the estimates' places (below), so a project that names either gets
  `NAM001` whether they stay or not, and removing a name and two codes is a choice of what the
  package keeps, made apart from the rule that hides them. And
  `property riseTime`, the time to bring a liquid to the boil at each heat; `property
  evaporationRate`, the volume an uncovered pot loses in a minute at each heat; and `property
  waitLimit`, the longest time a hazardous food may wait in waiting steps in a row.
- [`ingredients.ozen`](ingredients.ozen): an `estimates` section for ingredients of `std`,
  given with `extend ingredient`: the `thickness` of an ingredient and its `heating` times for
  each action.
- [`sources.ozen`](sources.ozen): the sources the package's values cite, primary sources and
  guides (below).

What the estimates do with this data, and their diagnostics, are described in
[reference/estimates.md](../reference/estimates.md).

Its names are seen only in the estimates' places: its own modules, and the inside of an
`estimates` section, of an ingredient or of an `extend ingredient`, where a value's `@source` may
name a source of `sources.ozen`. Elsewhere a name of the package is `NAM001 undefined`, with the
estimates on and off, and an import of one of its modules is `NAM007 unknownModule`, so the data
of the package decides no error of the language. The name `estimates` is reserved for it. A
project's own definition with a name of the package is the project's, and its `riseTime`,
`evaporationRate`, `waitLimit` or source replaces the package's for the estimates (`EST007`). A project gives the data of its own ingredients in an `estimates` section,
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

Every value of the package carries `@source`. A source declared in [`sources.ozen`](sources.ozen)
is of the kind `primary` (a measurement, a specification, a standard or a public body's table of
data) or `guide`: a cooking guide that a government, a public body or a university (its
extension service included) publishes. A guide names its `publisher`, and the host of its `url`
ends with a public body's suffix that `tools/stdcheck/sources.py` lists (`.gov`, `.edu`,
`.go.jp`, `.ac.jp`, `.lg.jp`, `.gov.uk`, `.ac.uk`, `.gc.ca`); a cookbook, a recipe site, a
magazine's test kitchen and an encyclopedia are not guides. Either kind's `quote` holds the
numbers of each value that cites it; a source of the kind `calculation` names its `title` and
its `basis`, the sentence of the calculation, which holds them in the same way. A guide gives a total time for a food prepared one way, so
its time becomes a section's `soften` (or `done` without a model), and `heatUp` stays
provisional. `waitLimit` cites a primary source, whose `quote` holds the value's numbers. Every other value
(each time, `at`, `thickness`, and each entry of `nominalCutSize`, `riseTime` and `evaporationRate`) is
`@source(provisional)`, a source declared in [`stdlib/sources.ozen`](../stdlib/sources.ozen),
until a primary source is found. The search for a primary source of each value is recorded in
[`spec/sources/search-log.yaml`](../spec/sources/search-log.yaml), under keys such as
`ingredients.Onion.estimates.heating.simmer.heatUp`, `property.riseTime.low` and
`property.evaporationRate.low`.
`tools/stdcheck/provenance.py --module estimates` checks that each value has a source, and
`tools/stdcheck/sources.py --module estimates` that each provisional value has a search and that
each primary source's quote holds the numbers of each value that cites it.
