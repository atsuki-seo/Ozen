# The estimates

The language checks what a recipe writes. The estimates guess what it leaves out: the time of
a heating step written with `until:` and no time, whether a written heating time is long enough
for its food, whether the ingredients added to a pot cook evenly, whether a hazardous food waits
too long, whether an uncovered pot boils its liquid away, and whether a plated mixture holds
enough liquid to spill. They are a stage of their
own: it runs after each dish is checked and before its schedule, reads the values and the
plates, and reports only its own diagnostics. Turning it off changes nothing else that `ozen`
reports.

## Diagnostics

| Code | Name | Severity | Reported when |
| --- | --- | --- | --- |
| `ASM010` | `estimatedDuration` | info | a step with `until:` and no time gets its time from the heating model |
| `EST001` | `unevenAddition` | warning | a step that heats adds a raw ingredient whose estimated time starts after that of one already heated ends |
| `EST002` | `liquidOnDryVessel` | warning | a plated mixture holds at least as much liquid as other food, on a vessel without `HoldsLiquid` |
| `EST003` | `unknownEstimatesField` | warning | an `estimates` section has a field that is not listed below, or `riseTime` or `evaporationRate` a key that is no value of `Heat` |
| `EST004` | `estimatesFieldType` | warning | a field of an `estimates` section, or a value of `riseTime`, `evaporationRate` or `waitLimit`, has a value of the wrong kind, dimension or value |
| `EST005` | `unknownEstimatesMethod` | warning | a section of `heating` names no action |
| `EST006` | `duplicateEstimates` | warning | an ingredient has two `estimates` sections of the same origin |
| `EST007` | `estimatesOverride` | info | a section of the project replaces the package's for an ingredient |
| `EST008` | `estimatesValueRange` | warning | a time, `at` or `thickness` of an `estimates` section, or a value of `riseTime`, `evaporationRate` or `waitLimit`, whose lower end is not above 0 |
| `EST009` | `incompleteModel` | warning | a section of `heating` has one or two of `heatUp`, `at` and `soften` |
| `EST011` | `reversedData` | warning | a range of an `estimates` section, or a value of `riseTime`, `evaporationRate` or `waitLimit`, written from high to low |
| `EST013` | `shortHeating` | warning | a heating step's written time is shorter than an ingredient's estimated time |
| `EST014` | `hazardWait` | warning | waiting steps in a row on a food with a `Hazard` ingredient last longer than `waitLimit` |
| `EST015` | `liquidBoilsAway` | warning | an uncovered step's written time is longer than its liquids last at the `evaporationRate` of its heat |
| `EST016` | `heatingNotJudged` | info | a heating step's written time is not compared for an ingredient, since the estimates have no time for the action and the value |

No code of the category `EST` is an error by default. `@deny`, `deny:` in the options and
`--deny` raise them as they raise any code, and `--deny EST` names the whole category.

## Turning them off

The estimates are on unless they are turned off:

- `--estimates off` (or `--estimates on`) on `check`, `build`, `bundle`, `render` and each
  `debug` command that evaluates;
- the field `estimates: off` of the options (`EstimatesMode`, `on` by default); the flag
  replaces the field.

With the estimates off:

- no `EST` diagnostic and no `ASM010` is reported, and an `@expect` of one gives no
  `expectUnfulfilled`;
- a step with `until:` and no time is `SCH012 durationUnknown` (a warning); its dish is
  scheduled with that time counted as 0, and a diagnostic whose decision reads a time (the codes
  of `core/src/diag_times.def`) is reported only when the run at 0 gives it, as an info (with
  `--strict`, a warning when its default is a warning or an error), or when a run with that time
  far beyond any written time agrees;
- every other diagnostic, the number of errors and the exit status stay the same, and the
  package `estimates` is still loaded; its sections are not checked (below).

## What the output says

When at least one diagnostic of the estimates is reported, after `@allow` and the other
changes of severity, the text output of `check` and `build` has one line just before the result line:

```text
estimates version=0.6.0 sources=provisional
```

`version` is the version of the package `estimates`. `sources` names the `source` of each value
that a diagnostic of the estimates used, sorted, including a diagnostic that `@allow` or
another change of severity hides: `provisional` for a value of the package that no
primary source gives yet, the name of a source declared in `estimates/sources.ozen` for one that
a source gives (`waitLimit` cites `cdcPreventingFoodPoisoning`), and `unsourced` for a value of
the project without `@source`; every value of the package has one. Values of `std`, such as
densities, are not listed, so a line for `EST002` or `EST016` alone ends with `sources=`.

The JSON result (`schemaVersion` 3) always has the field `estimates`, with `on`, `version` and
`sources` (an empty array when nothing was used); SARIF has the same object in
`runs[0].properties.estimates`.

## Lower severity

When the schedule of a dish or a menu uses a time of `ASM010`, each diagnostic of that
schedule is reported one step below its severity: an error becomes a warning, and a warning an
info. Such a schedule rests on an estimate, so it does not decide an error. `EST002` follows
the same rule when the volumes only overlap (below).

## The data

The data of the estimates is the package `estimates` in [`estimates/`](../estimates/README.md),
which `ozen` holds beside `std`, and the name `estimates` is reserved for it. Its names, such as
`riseTime`, `evaporationRate`, `waitLimit` or the sources it declares in `estimates/sources.ozen`, are seen only in
the estimates' places: the package's own modules, and the inside of an `estimates` section, of an
ingredient or of an `extend ingredient`, whose values and annotations may name them (a section's
`@source(cdcPreventingFoodPoisoning)`). Anywhere else a name of the package is a name no module
declares, `NAM001 undefined`, with the estimates on and off: `property limit = waitLimit` is
`NAM001`, and so are `@source(cdcPreventingFoodPoisoning)` on a project's `props` and a type's
field `firmness: waitLimit`. An import of a module of the package, such as
`import estimates.prelude.{waitLimit}`, is `NAM007 unknownModule`. So the data of the package
decides no error of the language, whatever it holds. A project may declare a name the package declares: the definition is the project's own,
seen as any of its names, and a project's `riseTime`, `evaporationRate`, `waitLimit` or source replaces the
package's for the estimates (`EST007`, an info). An ingredient's data is its `estimates` section:

<!-- file: taro.ozen -->
```ozen
ingredient Taro : Vegetable, Peelable {
  axes: doneness, form, surface, temp
  initial: { temp: room }
  props {
    unitWeight: 40..60 g/pcs
  }
  estimates {
    heating {
      simmer {
        heatUp: 3..5 min
        at: 10 mm
        soften: 8..12 min
      }
    }
  }
}
```

<!-- run: ozen check taro.ozen -->
```text
result ok errors=0 warnings=0 infos=0
```

- `thickness`: the thickness of the whole ingredient (its smallest dimension), a length, such
  as `thickness: 30..40 mm`.
- `heating`: a section for each action. `heatUp` is the time to heat through at the thickness
  `at`; `soften` is added whatever the size. A value of `doneness`, such as `par: 1..2 min` or
  `done: 3..6 min`, is the time to reach it whatever the size. A time that does not depend on
  the size is written with the value it reaches, as `done:`.
- `property riseTime` of the package gives, for each value of `Heat`, the time to bring a
  volume of liquid to the boil, such as `low: 8..15 min/L` (a `Time / Volume`). A project's
  `property riseTime` replaces the package's (`EST007`, an info).
- `property evaporationRate` of the package gives, for each value of `Heat`, the volume an
  uncovered pot loses in a time, such as `low: 2..8 ml/min` (a `Volume / Time`). Its values are
  provisional: no source found gives them (`spec/sources/search-log.yaml`). A project's
  `property evaporationRate` replaces the package's (`EST007`, an info), and a bundle keeps it
  as it keeps `riseTime` and `waitLimit`.
- `property waitLimit` of the package is the longest time a food with a `Hazard` ingredient may
  wait in waiting steps in a row, such as `2 h` (a `Time`). A project's `property waitLimit`
  replaces the package's (`EST007`, an info).

The estimates check these fields, and only when they are on; the language checks the syntax
of the section, the annotations written inside it, and a key written twice in it
(`duplicateArgument`, NAM014). A field that is not listed above is
`EST003 unknownEstimatesField`, a value of the wrong kind (a length where a time is wanted) is
`EST004 estimatesFieldType`, and a section of `heating` whose name is
no action is `EST005 unknownEstimatesMethod`. A time, `at` or `thickness` whose lower end is not above 0 is
`EST008 estimatesValueRange`, and a section of `heating` with one or two of `heatUp`, `at` and
`soften` is `EST009 incompleteModel`, which names the first missing, and a range written from
high to low is `EST011 reversedData`. An ingredient whose section has one of them has no data
in that run: a step with `until:` on it is `SCH012`, as for an ingredient without data. A key
of `riseTime` that is no value of `Heat` is `EST003`;
a key of it written twice is `duplicateArgument` (NAM014), an error of the language with the estimates
on and off ([Writing twice](language.md#writing-twice));
a value of another kind or dimension, or a `riseTime` that is not a record, is `EST004`; a value whose lower end is not above 0 is `EST008`, and a range written
from high to low `EST011`. Such a value is not used: a step that would read it gets no rise.
`evaporationRate` is checked in the same way, with values of the dimension `Volume / Time`, and
a value it refuses is not used either.
A `waitLimit` of another kind or dimension is `EST004`, one whose lower end is not above 0
`EST008`, and a range written from high to low `EST011`; such a limit is not used, and no wait
is judged.
`ozen debug std-check` runs the same checks on the package `estimates`.

`extend ingredient NAME { estimates { ... } }` gives the data for an ingredient of another
module, such as one of `std`; it holds nothing but `estimates`. The data of the project replaces
that of the package for that ingredient (`EST007 estimatesOverride`, an info). Two sections of
the same origin for one ingredient are `EST006 duplicateEstimates`, and the ingredient has no
data in that run. Writing `heating` or `hardness` inside `props` is `removedSyntax`.

The version of the package is raised whenever a model or a value changes; see
[`estimates/README.md`](../estimates/README.md).

## The models

### The time of `until:` (`ASM010`)

A heating step written with `until:` and no time gets its time from the ingredients it heats,
those inside a mixture included, that have a `heating` section for its action:

- if the section has a time for the target value, such as `par` or `done`, that time, whatever
  the size;
- for the target `done` without one, `heatUp × (thickness ÷ at)² + soften`.

The thickness is the size of the ingredient's pieces as the checked recipe gives it: the size
written in its last cut, or the default size of `cut` when the cut writes none, so that
`cut(roughChop)` is estimated as `cut(roughChop, 3 mm)`. An uncut ingredient (`form: whole`) is
its section's `thickness` thick, and `at` thick when the section has none; one in pieces without
a size (`tear`), and one of another form (blended, dissolved, clumped, foam), counts as `at`
thick. The time of the step goes from the smallest lower end to the
largest upper end over its ingredients. An onion cut `cut(roughChop, 10 mm)` and simmered
`until: doneness >= done` takes `1..1.5 min × (10 ÷ 10)² + 7..13.5 min`, so the step is reported as
`ASM010` with the arguments `simmer`, `480..900 s` and `heating`. The range of the argument is
in whole seconds, rounded outward; the step keeps the exact value.

<!-- file: soup.ozen -->
```ozen
recipe onionSoup {
  ingredients {
    onion: 1 pcs
  }
  let soup = onion |> peel |> cut(roughChop, 10 mm) |> simmer(until: doneness >= done)
}
```

<!-- run: ozen check soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:1:8-1:17 args=["1200 s"]: The critical path is 1200 s
--> soup.ozen:1
 | recipe onionSoup {
 |        ^~~~~~~~~
info ASM010 estimatedDuration soup.ozen:5:14-5:87 args=["simmer", "480..900 s", "heating"]: The time of simmer is estimated as 480..900 s by heating
--> soup.ozen:5
 |   let soup = onion |> peel |> cut(roughChop, 10 mm) |> simmer(until: doneness >= done)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=provisional
result ok errors=0 warnings=0 infos=2
```

When none of the step's ingredients is heated yet (its `doneness` is `raw`), the time of each
ingredient also counts bringing the step's liquids to the boil: the volume of the liquids whose
`temp` is below `boiling`, times the `riseTime` of the step's `heat`. The heat is the argument
whose parameter is of the std's `enum Heat`; a value named `low` of another enum is no heat,
and a liquid is at the boil by its `temp` only. A step without a `heat` argument, without such
a liquid, with a liquid whose volume or `temp` is unknown, whose heat has no usable value in
`riseTime`, or whose rise overflows, adds nothing; a liquid taken in by another food
(`absorbs:`, as `season` takes its seasoning) is not one of the step's liquids. A step written
with a time adds nothing to it. An onion cut `cut(roughChop, 10 mm)` and simmered with `500 ml`
of water at `heat: low`, with `riseTime = { low: 10 min/L }`, takes `480..900 s` and `5 min`
more: `780..1200 s`.

A step whose ingredients have no such data, or whose `until:` names a vague value or a cue,
has no time: `SCH012`, with the estimates on or off. `ozen debug record` gives a time estimated
this way the origin `estimate`; with the record checks on (`--record`), no time is estimated,
and such a step is `SCH012`.

### Written times (`EST013`, `EST016`)

A heating step written with a time, such as `simmer(5 min)`, is compared with the time of each
ingredient it heats whose `doneness` before the step is below the value the step gives it, read
from the same data as the time of `until:`: the field named by that value, or the model for
`done`. The rise of a liquid is not added. If the written time's upper end, rounded up to a
whole second, is below an ingredient's lower end, rounded down to a whole second, the step is
`EST013 shortHeating`, a warning, with the action, the ingredient, the written time and the
ingredient's time, both in whole seconds as for `ASM010`. Among such ingredients the one with
the largest lower end is named, and a step gets one `EST013`. A written time that reaches the
lower end gives nothing, however long it is, and so does one that reaches it only once rounded
(`424.5 s` against `425..819 s`); a time the parameter's default supplies is not written and is
not compared, and neither is an ingredient already at the value. An ingredient without data for
the action and the value is not compared either, and the step says so: it is `EST016
heatingNotJudged`, an info, with the action, the ingredient and the value, once for each
ingredient and value however many of its leaves the step heats, whatever the ingredient's traits
(a pot of dashi counts). The data is looked up by the action's name, so a project's action gets
`EST016` unless a section of `heating` names it. A step written with a time and `until:` is
compared with its written time, and a time that fails its own check is not compared. With the
record checks on, the comparison is made as without them. An onion cut `cut(roughChop, 10 mm)`
and simmered for `1 s` is `EST013` with `simmer`, `Onion`, `1 s` and `480..900 s`; simmered for
`4..7 min`, with `240..420 s` in place of `1 s`; simmered for `8 min` or `5..9 min`, it gives
nothing. Tofu simmered with the onion for `10 min` is `EST016` with `simmer`, `Tofu` and `done`,
since the package has no time for tofu; the estimates line is printed with it.

<!-- file: tofu.ozen -->
```ozen
recipe tofuSoup {
  ingredients {
    onion: 1 pcs
    tofu: 1 pcs
  }
  let soup = [onion |> peel |> cut(roughChop, 10 mm), tofu |> cut(dice, 15 mm)] |> simmer(10 min)
}
```

<!-- run: ozen check tofu.ozen -->
```text
info SCH009 criticalPath tofu.ozen:1:8-1:16 args=["900 s"]: The critical path is 900 s
--> tofu.ozen:1
 | recipe tofuSoup {
 |        ^~~~~~~~
info EST016 heatingNotJudged tofu.ozen:6:14-6:98 args=["simmer", "Tofu", "done"]: simmer is not checked against the estimates for Tofu at done, for which they have no heating data; check that it is cooked through
--> tofu.ozen:6
 |   let soup = [onion |> peel |> cut(roughChop, 10 mm), tofu |> cut(dice, 15 mm)] |> simmer(10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=2
```

### Waits (`EST014`)

A waiting step is a step of an action with `waits: true`, such as `rest`. Waiting steps in a row
on one value make a run: a step that does not wait ends it, and so does a waiting step without a
written time that passes its own check. The run's time is the sum of its written times. If the
value holds an ingredient with the trait `Hazard` and the run's lower end is above the upper end
of `waitLimit`, the last step of the run is `EST014 hazardWait`, a warning, with the first such
ingredient, the run's time and the limit, both in whole seconds as for `ASM010`. A run that
reaches the limit and no more gives nothing. A waiting step holds no temperature, so the
ingredient's `temp` is not read: a chilled food rested counts. The waits the schedule makes,
between a dish and its plate, are not counted. A fried chicken rested for `5 h` is `EST014`
with `Chicken`, `18000 s` and the package's `7200 s`; rested for `1 h` and then `1.5 h`, with
`9000 s`; rested for `1 h` twice, or with a step between two rests of `1.5 h`, it gives nothing.

### Evaporation (`EST015`)

A step written with a time whose argument of the std's `enum Lid` is `uncovered`, such as
`simmer(20 min, lid: uncovered)`, is compared with the time its liquids take to boil away: the
volume of the liquids it heats, those inside a mixture included, divided by the
`evaporationRate` of the step's `heat`, and, when none of its ingredients is heated yet, the rise
of those liquids to the boil added as for the time of `until:`. The volumes are those of the
checked recipe, so `--servings` scales them; the kitchen's calibration is not read. If the
written time's lower end, rounded down to a whole second, is above the boil-away time's upper
end, rounded up to a whole second, the step is `EST015 liquidBoilsAway`, a warning, with the
action, the written time in whole seconds, and the boil-away time rounded outward, each end of a
minute or more to a whole minute and a shorter end to a whole second, so that a renderer prints it
in the unit of a written time; the comparison reads the boil-away time to the second. A step gets
at most one `EST015`.

A lid `covered`, not written or written `lid: none` is not judged: the estimates do not take an
open pot for a recipe that does not say so. Nor is a step with `until:` and no time, whose time is
itself an estimate (a step with a time and `until:` is judged by its written time), a step without
a liquid, with a liquid whose volume is unknown, whose heat has no usable value in
`evaporationRate`, or whose arithmetic overflows, the rise's included. Nor is a step whose foods
that are not `Liquid` may weigh more than its liquids hold, a gram counted as a millilitre (the
upper end of their summed mass, of the foods whose mass is known, above the lower end of the
liquids' volume): the liquid of such a pot comes mostly from its foods, as from tomatoes, which the
ledger does not count. `Oil` does not boil away, so it is left out of the liquids whose volume is
divided by the rate, though not of the rise; a `Sauce` counts as a liquid and a frozen liquid as
neither. With the record checks on, the step is judged as without them. Each step is judged alone: the ledger does not lower a liquid by what it loses,
so two uncovered steps in a row do not add up, and no amount, volume or concentration of the
language reads evaporation. A parameter named `lid` of another enum is no lid, and a project's
action whose parameter of the std's `Lid` has another name is judged.

An onion cut `cut(slice, 3 mm)` simmered uncovered with `500 ml` of water at `heat: low` keeps
its water for `500 ml ÷ 2..8 ml/min = 62.5..250 min`, and its rise adds `0.5 L × 8..15 min/L =
4..7.5 min`, so `66.5..257.5 min`: simmered for `258 min`, it is `EST015` with `simmer`, `15480 s`
and `3960..15480 s` (`66..258 min`); for `257.5 min` or `250..260 min`, nothing. The same onion
already simmered adds no rise, so `251 min` is `EST015` with `15060 s` and `3720..15000 s`.

<!-- file: broth.ozen -->
```ozen
recipe broth {
  ingredients {
    onion: 1 pcs
    water: 500 ml
  }
  let broth = [onion |> peel |> cut(slice, 3 mm), water] |> simmer(258 min, lid: uncovered)
}
```

<!-- run: ozen check broth.ozen -->
```text
info SCH009 criticalPath broth.ozen:1:8-1:13 args=["15780 s"]: The critical path is 15780 s
--> broth.ozen:1
 | recipe broth {
 |        ^~~~~
warning EST015 liquidBoilsAway broth.ozen:6:15-6:92 args=["simmer", "15480 s", "3960..15480 s"]: simmer uncovered for 15480 s boils its liquid away, which lasts 3960..15480 s by the estimates; cover the pot, add liquid, or shorten the time
--> broth.ozen:6
 |   let broth = [onion |> peel |> cut(slice, 3 mm), water] |> simmer(258 min, lid: uncovered)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=provisional
result ok errors=0 warnings=1 infos=1
```

### The order of adding (`EST001`)

A step that sets `doneness` on its output and combines values compares the ingredients it
combines, all of those inside the mixtures it is given included. Each one's time is its time to
`done` by the step's action, read from the same data as the time of `until:`, without the rise
of a liquid. If an ingredient that is already heated (its `doneness` is above `raw`) has a time
whose upper end is below the lower end of the time of one that is still `raw`, the step is
`EST001`, with the heated ingredient and the raw one: the heated one will be overcooked before
the raw one is done. A step gets at most one, for the first such pair. Times that overlap, or
whose ends are equal, give nothing, and an ingredient without data for the action or without
`doneness` is not compared. A heated onion cut `cut(slice, 3 mm)` (`425..819 s` by `simmer`)
simmered with a raw carrot cut `cut(roughChop, 25 mm)` (`855..1283 s`) is `EST001` with `Onion`
and `Carrot`; with a raw carrot cut `cut(roughChop, 20 mm)` (`720..1080 s`), it gives nothing.

### Liquid mixtures (`EST002`)

For a plated mixture, `L` is the volume of its `Liquid` ingredients and `R` the volume of the
others. Each volume comes from the amount: a volume as written, a mass divided by the `density`
of the ingredient, or a count through its `unitWeight` and `density`. An ingredient with
`contains` counts as one ingredient.

- If every value of `L` is at least every value of `R` (`L = R` and `R = 0` included), the
  mixture is liquid: `EST002`, a warning, for each vessel without `HoldsLiquid` that the plate
  may use.
- If the ranges only overlap, `EST002` is reported one step below its severity: an info, or a
  warning under `deny`.
- If a volume cannot be computed, nothing is said.

The vessels checked are those that `TYP014` checks: each vessel written with `or`, the vessels
named by a `vesselOrder` property, and a property with `dryOnly: true`. A single liquid food,
such as water, on such a vessel is `TYP014 vesselLiquid`, an error of the language with the
estimates on or off; a whipped (`form: foam`) or frozen one is not a liquid. A value of a dish
that declares `liquid: true` ([language.md](language.md#dishes)) is `TYP014` there too, whatever
its volumes, and the estimates do not judge it. A soup whose recipe names no such dish is judged here: on a flat
plate it is this warning, not an error.

## Codes that are no longer reported

`SCH004 softBeforeHard` and `TYP022 untilTime` are retired: the order of adding is `EST001`, and
`until:` without a time is estimated or is `SCH012`.

