# The Ozen language

Ozen describes a cooking procedure as a program. A recipe lists its ingredients and the
steps that turn them into a dish. The compiler checks the amounts, the state each step
needs, that every value ends exactly once and that every food is safe to serve, and it can
render the recipe as text or plan a schedule for a kitchen.

Every example on this page is run by `scripts/check-readme-example.sh`, so the output shown
is the output of the current `ozen`.

<!-- ai-guide:begin -->
## Quick syntax

<!-- file: salad.ozen -->
```ozen
// One recipe: ingredients first, then one step per line.
recipe salad(servings: 2) {
  ingredients {
    cabbage: 0.25 pcs per serving
    carrot: 0.5 pcs per serving
    dressing: Dressing 1 tbsp per serving
  }
  let cabbageCut = cabbage |> wash |> cut(julienne, 2 mm)
  let carrotCut = carrot |> peel |> cut(julienne, 2 mm)
  let mixed = mix([cabbageCut, carrotCut])
  let dressed = season(mixed, with: dressing)
}
```

<!-- run: ozen render --kind recipe --lang en salad.ozen -->
```text
# salad

## Ingredients
- cabbage, 0.5
- carrot, 1
- dressing, 30 ml

## Steps
1. Wash cabbage, then cut into julienne (2 mm).
2. Peel carrot, then cut into julienne (2 mm).
3. Mix cabbage, carrot.
4. Season cabbage, carrot with dressing.
```

- A file holds declarations: `recipe`, `menu`, `dish`, `kitchen`, `options`, `import`, and
  the declarations of a library (`action`, `ingredient`, `alias`, `unit` and others).
- `recipe NAME(servings: N) { ... }` declares a recipe. Parameters are written `name: value`
  or `name: Type`.
- `ingredients { name: [Type] AMOUNT [per serving] }` lists what the recipe uses. Without a
  type, the name is looked up as an ingredient of `std` (`carrot` is `Carrot`).
- `let name = expression` names the result of a step. Every value ends exactly once: it is
  served, given to a step, stored (`store`), discarded (`discard`) or the recipe's result. A
  value that never ends is the error `unended`, and a second use is `doubleUse`.
- A call is `action(x, positional, named: value)`. `x |> action(args)` is the same as
  `action(x, args)`, so steps chain from left to right. A call without arguments can drop
  `()`: `x |> peel`.
- `[a, b]` passes several ingredients to one step; the step makes a mixture of them.
- Amounts have units: `200 ml`, `0.5 pcs`, `1 tbsp`, `3 mm`, `15 min`, `170 degC`. A range is
  written `1..3 min`.
- A type can name the state it needs: `Food<skin: removed>`. Calling a step on an ingredient in
  another state is an error, for example `beat` before `crack`.
- `recipe r -> Type` declares the type of the result. `dish NAME { ... }` declares a dish once
  for every recipe that names it after `->`: its `food` (the result type), `liquid: true`,
  `concentration { Salt: 0.6..1.2 % }` (a share by mass), `serve: chilled` or `frozen`, and
  `check` lines that read `servings`, `mass`, `volume` and `mass(TYPE)` per serving.
- `alias CookedRice = Rice<doneness: done>` names a state of one food, and
  `alias Meats = Pork | Beef` candidates; a mixture is the `food` of a `dish`, not an alias.
- `menu NAME(people: N) { ... }` combines recipes with `make RECIPE(args)` and plates them
  with `serve` and `plate`. `choose perPerson from { make a, make b }` lets each diner pick.
- `kitchen NAME { places {...} tools {...} tableware {...} }` describes the equipment, and
  `ozen debug schedule --entry MENU -k KITCHEN-FILE FILE` plans the work.
- `options NAME { cooks: 2 }` gives today's conditions, such as the cooks and the `diners`
  with their `picks` (recipes or bought foods) and `allergies`; `--options NAME` selects the
  block. `options NAME : TYPE { ... }` is a block of one's own type, which extends `Options`.
- `action NAME(x: Food<...>) -> x<axis: value> { ... }` defines a step: the state it needs,
  the state it gives, and in its body what it `uses` and how long it `takes`. Every action
  declares an effect: a state it changes, foods it joins, a place it puts the food, or
  `waits: true`.
- The axes of a food in `std` are `form`, `skin`, `shell`, `surface`, `hydration`, `temp`,
  `doneness` and `browning`: `Food<form: pieces(dice, 10 mm)>`, `Food<surface has wet>`,
  `Food<temp >= hot>`.
- A food is served safely when its `doneness` is at least its `minDoneness`: `undercooked`
  (an error) below it, `lightlyCooked` (a warning) between a `minDoneness` of `surface` or
  `par` and `done`. A carrot or a potato starts `surface has soil`; serve it after `wash` or
  `peel`, or it is `soilServed` (an error).
- `boil` and `parboil` take their water, boiled first: `boil(x, boilWater(water), 10 min)`, the
  water written as an ingredient (`water: Water 1 L`); the step drains it off. `cookRice(x,
  riceWater)` takes the water the rice absorbs. `simmer` keeps its liquid in the list:
  `simmer([onion, dashi], 15 min)`.
- Comments are `// to the end of the line` and `/* ... */`.
<!-- ai-guide:end -->

## Files, packages and imports

A file is a module named after its path. A folder with a `package.ozen` is a package:

```
package kitchenBook {
  version: "0.1.0"
  license: "CC-BY-4.0"
  requires: {
    std: "0.2"
  }
}
```

The fields of `package` are `version`, `requires` (the packages it depends on, with their
versions), `license` and `record` (`on` or `off`, see [Records](#records)). Another field is
the error `PKG004`, and a package without `version` is `missingPackageField` (PKG011).
A version has three numbers (`"0.1.0"`; another form is `badVersion`, PKG010). In `requires`,
`"1.3"` asks for 1.3 or a later version of the same major version: an older one is
`requiresNewer` (PKG006), another major version `requiresIncompatible` (PKG007), and a range
such as `">=1.3"` is `requiresRange` (PKG008). A project that holds two versions of one package
is `twoVersions` (PKG009).

`std` is built into `ozen` and has the version of `ozen`: a `requires` of `std` is compared with
it, so asking for a newer `std` is `requiresNewer` (PKG006). The name is reserved: a package
or a module named `std` is `stdReserved` (PKG005), an error. The modules of a package are its
files whose names end in `.ozen`, so here `notes.txt` is not read:

<!-- file: package.ozen -->
```ozen
package std {
  version: "0.1.0"
}
```

<!-- file: tea.ozen -->
```ozen
recipe tea {
  ingredients {
    water: 300 ml
  }
  let hot = water |> boilWater
}
```

<!-- file: notes.txt -->
```ozen
recipe draft {
  ingredients {
    rice: 300 g
  }
  let washed = wash(rice)
}
```

<!-- run: ozen check -->
```text
error PKG005 stdReserved package.ozen:1:1-3:2 args=["std"]: std is reserved for std
--> package.ozen:1
 | package std {
 | ^~~~~~~~~~~~~
info SCH009 criticalPath tea.ozen:1:8-1:11 args=["600 s"]: The critical path is 600 s
--> tea.ozen:1
 | recipe tea {
 |        ^~~
result error errors=1 warnings=0 infos=1
```

A file named on the command line is read whatever its name: `ozen check notes.txt` reports the
raw rice of `draft`.

A module's name is its package's name and its folder path, such as `kitchenBook.pantry.fish`
for `pantry/fish.ozen`. Inside its own package an import leaves the package's name out
(`import pantry.fish`); the modules of another package start with its name. A dependency is
copied into `deps/NAME/`, and a top folder of the package named like a dependency is
`topFolderClash` (PKG003).

`import soup.{soup}` makes the recipe `soup` of the module `soup` visible, and `import M`
makes the names of `M` visible as `M.name`; `import M as A` names them `A.name`. A unit of
another module is written with its module and no space: `1 jp.cup`. `std.prelude` is always
visible, and the modules `std.units.jp` and `std.units.us`, each of which declares a `cup`
(200 ml and 240 ml), are imported by name:

<!-- file: cups.ozen -->
```ozen
import std.units.jp as japan
import std.units.us.{cup}

recipe drinks {
  ingredients {
    milk: 1 japan.cup
    water: 1 cup
  }
  let chai = simmer([milk, water |> boilWater], 3 min)
}
```

<!-- run: ozen debug steps cups.ozen -->
```text
recipe drinks
  milk : Milk 200 ml
  water : Water 240 ml
  %1 = boilWater(water) : Water<temp: boiling> 240 ml
  %2 = combine([milk, %1]) : Mixture<contains Milk, contains Water<temp: boiling>> 444.356..446.9928 g with Allergen<milk>, RawEdible
  %3 = simmer(%2, 180 s) : Mixture<contains Milk<doneness: done, temp: hot>, contains Water<temp: hot>> 444.356..446.9928 g with Allergen<milk>, RawEdible
info SCH009 criticalPath cups.ozen:4:8-4:14 args=["780 s"]: The critical path is 780 s
--> cups.ozen:4
 | recipe drinks {
 |        ^~~~~~
info ASM013 callForm cups.ozen:9:14-9:55 args=["simmer([milk, water |> boilWater], 3 min)", "[milk, water |> boilWater] |> simmer(3 min)"]: simmer([milk, water |> boilWater], 3 min) is written in call form; write [milk, water |> boilWater] |> simmer(3 min)
--> cups.ozen:9
 |   let chai = simmer([milk, water |> boilWater], 3 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged cups.ozen:9:14-9:55 args=["simmer", "Milk", "done"]: simmer is not checked against the estimates for Milk at done, for which they have no heating data; check that it is cooked through
--> cups.ozen:9
 |   let chai = simmer([milk, water |> boilWater], 3 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=3
```

Declarations may come in any order. A name that two imports make visible is `ambiguous`
(NAM002) where it is used, not where it is imported, and a definition of the file wins over an
import, with the info `localOverride` (NAM006). `import M.*` is `importStar` (SYN015). A
definition marked `local` is visible only in its module: importing it is `importLocal`
(NAM005), also inside a bundle. A module of recipes that imports a module of menus is
`recipeImportsMenu` (PKG002), modules that import each other are `importCycle` (PKG001), and a
recipe or a menu that names a kitchen is `kitchenReference` (NAM008): the kitchen is given
by `-k`. The diagnostics of a dependency's files are not shown, but for its `SAF` errors and its
fixed errors, and a dependency with errors is one error of the project
([Fixed diagnostics](#fixed-diagnostics)).

## Recipes and ingredients

A recipe has parameters, an ingredient list and steps. `servings` scales every amount
written `per serving`:

<!-- file: tea.ozen -->
```ozen
recipe greenTea(servings: 2) {
  ingredients {
    water: 150 ml per serving
  }
  let hot = water |> boilWater
}
```

<!-- run: ozen render --kind recipe --lang en tea.ozen -->
```text
# green tea

## Ingredients
- water, 300 ml

## Steps
1. Bring water to a boil.
```

An ingredient can name its type before the amount (`salt: Salt 1 pinch`); this is needed
when the name is not an ingredient of `std`. A recipe can also take an ingredient that a
menu passes to it, such as `recipe kamaYaki(kama: Buri<collar>, servings: 4)`.

An amount is a number and a unit. `1/4 pcs` is a fraction, and amounts of one dimension
written in a row are summed: `1 h 30 min`, `1 jp.cup 1/2 tbsp`. An amount written
`per serving` needs the number of servings: the recipe's `servings`, the `people` of the menu
that makes it, or `-s`; without one it is `servingsUnknown` (TYP020):

<!-- file: rice.ozen -->
```ozen
recipe gohan {
  ingredients {
    rice: 75 g per serving
    water: Water 100 ml per serving
  }
  let cooked = rice |> wash |> soak(30 min) |> cookRice(water)
}
```

<!-- run: ozen check rice.ozen -->
```text
info SCH009 criticalPath rice.ozen:1:8-1:13 args=["3180 s"]: The critical path is 3180 s
--> rice.ozen:1
 | recipe gohan {
 |        ^~~~~
error TYP020 servingsUnknown rice.ozen:3:11-3:27: The servings are not known, so an amount per serving has no total
--> rice.ozen:3
 |     rice: 75 g per serving
 |           ^~~~~~~~~~~~~~~~
error TYP020 servingsUnknown rice.ozen:4:18-4:36: The servings are not known, so an amount per serving has no total
--> rice.ozen:4
 |     water: Water 100 ml per serving
 |                  ^~~~~~~~~~~~~~~~~~
info SCH003 variantChosen rice.ozen:6:16-6:63 args=["cookRice", "microwave", "cooker", "earlier"]: cookRice uses microwave (it finishes earlier than cooker)
--> rice.ozen:6
 |   let cooked = rice |> wash |> soak(30 min) |> cookRice(water)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=2
```

<!-- run: ozen check -s 2 rice.ozen -->
```text
info SCH003 variantChosen rice.ozen:6:16-6:63 args=["cookRice", "microwave", "cooker", "earlier"]: cookRice uses microwave (it finishes earlier than cooker)
--> rice.ozen:6
 |   let cooked = rice |> wash |> soak(30 min) |> cookRice(water)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=1
```

`servings` is a number with no dimension, so `4 min * servings` is a time. A quantity of a
dimension other than the one asked is `dimension` (TYP001): in a sum (`wait + 2 g`), in amounts
written in a row (`20 g 2 tbsp`) and in a `takes` ([Defining actions](#defining-actions)):

<!-- file: sweet.ozen -->
```ozen
recipe sweetPork(servings: 2) {
  ingredients {
    pork: 150 g per serving
    sugar: Sugar 20 g 2 tbsp
  }
  let fried = pork |> cut(slice, 2 mm) |> fry(4 min * servings)
  let glazed = season(fried, with: sugar)
}
```

<!-- run: ozen debug ir sweet.ozen -->
```text
ir sweetPork
  %1 = in pork : Pork 300 g
  %2 = op cut %1 style=slice size=2 mm : Pork -> Pork<form: pieces(slice, 2 mm)> 300 g [hands, WorkSurface, CuttingSurface, Knife; 60..180 s]
  %3 = op fry %2 time=480 s heat=medium : Pork<form: pieces(slice, 2 mm)> -> Pork<doneness: done, browning: light, form: pieces(slice, 2 mm), temp: hot> 300 g [hands, HeatSource<stovetop>, FryingPan<heated: heat>; 480 s]
  %4 = in sugar : Sugar
  %5 = op season %3, %4 : Pork<doneness: done, browning: light, form: pieces(slice, 2 mm), temp: hot>, Sugar -> Pork<doneness: done, browning: light, form: pieces(slice, 2 mm), surface has coated(Sugar), temp: hot> [hands; 12..30 s]
info SCH009 criticalPath sweet.ozen:1:8-1:17 args=["690 s"]: The critical path is 690 s
--> sweet.ozen:1
 | recipe sweetPork(servings: 2) {
 |        ^~~~~~~~~
error TYP001 dimension sweet.ozen:4:18-4:29 args=["Mass", "Volume"]: The dimensions differ (Mass and Volume)
--> sweet.ozen:4
 |     sugar: Sugar 20 g 2 tbsp
 |                  ^~~~~~~~~~~
info ASM013 callForm sweet.ozen:7:16-7:42 args=["season(fried, with: sugar)", "fried |> season(with: sugar)"]: season(fried, with: sugar) is written in call form; write fried |> season(with: sugar)
--> sweet.ozen:7
 |   let glazed = season(fried, with: sugar)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=2
```

## Statements and calls

Blocks are written in braces, and indentation has no meaning. A newline ends a statement, and
`;` puts several on one line. A string is `"..."`, or `"""..."""` over several lines, and a
name is ASCII (`nonAsciiIdent`, SYN002). `recipe r` and `make r` may write `()`.

Only an action is called, and only a recipe is made with `make`: `negi.cut(...)` is
`methodCall` (NAM019; write `negi |> cut(...)`), `Onion(negi)` is `notCallable` (NAM020), and a
value has no fields (`c.size` is `valueField`, NAM021). A `let` name is bound once (`rebind`,
NAM003). Positional arguments come before the named ones (`argumentOrder`, SYN017).

<!-- file: calls.ozen -->
```ozen
recipe negiMiso {
  ingredients {
    negi: Onion 1 pcs
  }
  let a = negi.cut(slice, 2 mm)
  let b = Onion(negi)
  let c = negi |> peel |> cut(slice)
  let d = c.size
  let c = fry(c, 8 min, heat: high)
}
```

<!-- run: ozen check calls.ozen -->
```text
info SCH009 criticalPath calls.ozen:1:8-1:16 args=["780 s"]: The critical path is 780 s
--> calls.ozen:1
 | recipe negiMiso {
 |        ^~~~~~~~
error NAM019 methodCall calls.ozen:5:11-5:19 args=["negi", "cut"]: negi.cut is not allowed; chain actions with |> as in negi |> cut
--> calls.ozen:5
 |   let a = negi.cut(slice, 2 mm)
 |           ^~~~~~~~
error NAM020 notCallable calls.ozen:6:11-6:16 args=["Onion", "ingredient"]: Onion is a ingredient: only an action can be called, and only a recipe can be made with make
--> calls.ozen:6
 |   let b = Onion(negi)
 |           ^~~~~
error NAM021 valueField calls.ozen:8:11-8:17 args=["c", "size"]: c has no field size
--> calls.ozen:8
 |   let d = c.size
 |           ^~~~~~
error NAM003 rebind calls.ozen:9:7-9:8 args=["c"]: c is already bound
--> calls.ozen:9
 |   let c = fry(c, 8 min, heat: high)
 |       ^
info ASM013 callForm calls.ozen:9:11-9:36 args=["fry(c, 8 min, heat: high)", "c |> fry(8 min, heat: high)"]: fry(c, 8 min, heat: high) is written in call form; write c |> fry(8 min, heat: high)
--> calls.ozen:9
 |   let c = fry(c, 8 min, heat: high)
 |           ^~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=4 warnings=0 infos=2
```

The right of `|>` is a name or a call, a qualified one included (`onion |> p.peel`); anything
else is `unexpectedToken` (SYN003):

<!-- file: pipe.ozen -->
```ozen
import std.prelude as p

recipe onions {
  ingredients {
    onion: 1 pcs
  }
  let sliced = onion |> p.peel |> p.cut(slice, 3 mm)
  let weighed = sliced |> 3 g
}
```

<!-- run: ozen check pipe.ozen -->
```text
error SYN003 unexpectedToken pipe.ozen:8:27-8:28 args=["3"]: 3 is not expected here; expected { $arg2 }
--> pipe.ozen:8
 |   let weighed = sliced |> 3 g
 |                           ^
result error errors=1 warnings=0 infos=0
```

## Steps and states

Each step is a call of an action. [std.md](std.md) lists the actions of `std`, with the
state each input must be in and the state of the result. Ozen tracks those states, so a
step that needs another state is an error:

<!-- file: egg.ozen -->
```ozen
recipe scrambled(servings: 1) {
  ingredients {
    egg: Egg 2 pcs per serving
  }
  let beaten = egg |> beat
  let cooked = fry(beaten, 2 min, heat: low)
}
```

<!-- run: ozen check egg.ozen -->
```text
info SCH009 criticalPath egg.ozen:1:8-1:17 args=["180 s"]: The critical path is 180 s
--> egg.ozen:1
 | recipe scrambled(servings: 1) {
 |        ^~~~~~~~~
error TYP006 stateRequired egg.ozen:5:16-5:19 args=["beat", "x", "egg"]: egg is not in the state that beat needs for x
--> egg.ozen:5
 |   let beaten = egg |> beat
 |                ^~~
info ASM013 callForm egg.ozen:6:16-6:45 args=["fry(beaten, 2 min, heat: low)", "beaten |> fry(2 min, heat: low)"]: fry(beaten, 2 min, heat: low) is written in call form; write beaten |> fry(2 min, heat: low)
--> egg.ozen:6
 |   let cooked = fry(beaten, 2 min, heat: low)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP006 stateRequired egg.ozen:6:20-6:26 args=["fry", "x", "beaten"]: beaten is not in the state that fry needs for x
--> egg.ozen:6
 |   let cooked = fry(beaten, 2 min, heat: low)
 |                    ^~~~~~
result error errors=2 warnings=0 infos=2
```

`beat` needs `shell: open`, and an egg starts `shell: intact`. Cracking it first fixes the
error:

<!-- file: egg.ozen -->
```ozen
recipe scrambled(servings: 1) {
  ingredients {
    egg: Egg 2 pcs per serving
  }
  let beaten = egg |> crack |> beat
  let cooked = fry(beaten, 2 min, heat: low)
}
```

<!-- run: ozen render --kind recipe --lang en egg.ozen -->
```text
# scrambled

## Ingredients
- egg, 2

## Steps
1. Crack egg into a bowl, then beat, then fry over low heat for 2 min.
```

The state of a food is the value of each of its axes. The axes of `std`:

| Axis | Kind | Values | Changed by |
| --- | --- | --- | --- |
| `form` | one value | `whole`, `clumped`, `pieces(style, size)`, `blended`, `foam`, `dissolved` | `cut`, `tear`, `loosen`, `beat`, `blend`, `whip`, `dissolve` |
| `skin` | one value | `intact`, `removed` | `peel` |
| `shell` | one value | `intact`, `open` | `crack`, `peel` |
| `surface` | `set` | `soil`, `wet`, `coated(with)` | `wash`, `soak`, `drain`, `season` |
| `hydration` | one value | `dry`, `soaked(time)` | `soak` |
| `temp` | `level` | `frozen`, `chilled`, `room`, `warm`, `hot`, `boiling` | `chill`, `freeze`, `warm`, `boilWater` |
| `doneness` | `ordered` | `raw`, `surface`, `par`, `done` | the heating actions and `cookRice` |
| `browning` | `ordered` | `none`, `light`, `golden`, `dark`, `charred` | `fry`, `deepFry` |

The kind of an axis says how its values change and compare:

- **One value** (an axis declared without a word): the food has one of the values, and an
  effect replaces it. A requirement asks for a value (`skin: removed`), refuses one
  (`shell != intact`), or offers alternatives joined with `|`.
- **`ordered`**: an effect raises the value and never lowers it, and a requirement compares by
  the order of the values (`doneness >= done`). `until:` names an ordered axis.
- **`level`**: an effect sets any value, a lower one included (`chill` after `warm` gives
  `temp: chilled`), and a requirement compares by order (`temp >= hot`).
- **`set`**: the food holds any number of the items. An effect `surface has wet` adds an
  item and `surface lacks wet` removes it; a requirement `surface has wet` holds when the item
  is there and `surface lacks wet` when it is not. An item with value arguments is one item
  for each value: `surface has coated(Salt)` and `surface has coated(Pepper)` are two items,
  `surface lacks coated(Salt)` removes the first only and `surface lacks coated` both. `has`
  and `lacks` on an axis of another kind are `effectForm` (TYP028) in an effect and
  `axisValue` (TYP013) in a requirement.

A food without the axis of a requirement meets `axis != value` and `axis lacks item`, and
fails any other requirement on that axis: water, which has only `temp`, may be given where
`shell != intact` is asked, and an egg may not until it is cracked:

<!-- file: absent.ozen -->
```ozen
action stir(x: Food<shell != intact, surface lacks soil>) -> x {
  uses hands, MixingBowl
  takes 1 min
  joins: true
}

recipe sauce {
  ingredients {
    water: 100 ml
    egg: Egg 1 pcs
  }
  let plain = water |> stir
  let eggy = egg |> stir
  discard(plain)
  discard(eggy)
}
```

<!-- run: ozen check absent.ozen -->
```text
info SCH009 criticalPath absent.ozen:7:8-7:13 args=["90 s"]: The critical path is 90 s
--> absent.ozen:7
 | recipe sauce {
 |        ^~~~~
error TYP006 stateRequired absent.ozen:13:14-13:17 args=["stir", "x", "egg"]: egg is not in the state that stir needs for x
--> absent.ozen:13
 |   let eggy = egg |> stir
 |              ^~~
info ASM013 callForm absent.ozen:14:3-14:17 args=["discard(plain)", "plain |> discard"]: discard(plain) is written in call form; write plain |> discard
--> absent.ozen:14
 |   discard(plain)
 |   ^~~~~~~~~~~~~~
info ASM013 callForm absent.ozen:15:3-15:16 args=["discard(eggy)", "eggy |> discard"]: discard(eggy) is written in call form; write eggy |> discard
--> absent.ozen:15
 |   discard(eggy)
 |   ^~~~~~~~~~~~~
result error errors=1 warnings=0 infos=3
```

Every ingredient of `std` but `Water` has `form`, `surface` and `temp`, and `Water` has `temp`
only. A `Peelable` ingredient has `skin` and `Egg` has `shell`; `hydration`, `doneness` and
`browning` belong to the foods that can be soaked, cooked and browned, and
`ozen debug definitions` lists the axes of each. A food starts at the first value of each axis, unless its
`initial:` names another: `temp` starts at `chilled` for a `Refrigerated` food, `frozen` for a
`Frozen` one and `room` for the others, and `SteamedNoodles` start `form: clumped`.

`drain` needs a wet food and leaves it without `wet`, so a second `drain` is an error:

<!-- file: rice.ozen -->
```ozen
recipe gohan {
  ingredients {
    rice: 300 g
  }
  let drained = rice |> wash |> drain |> drain
}
```

<!-- run: ozen check rice.ozen -->
```text
info SCH009 criticalPath rice.ozen:1:8-1:13 args=["300 s"]: The critical path is 300 s
--> rice.ozen:1
 | recipe gohan {
 |        ^~~~~
error SAF001 undercooked rice.ozen:5:17-5:47 args=["Rice", "raw"]: Rice is undercooked (raw)
--> rice.ozen:5
 |   let drained = rice |> wash |> drain |> drain
 |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP006 stateRequired rice.ozen:5:17-5:38 args=["drain", "x", "rice |> wash |> drain"]: rice |> wash |> drain is not in the state that drain needs for x
--> rice.ozen:5
 |   let drained = rice |> wash |> drain |> drain
 |                 ^~~~~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=1
```

Every value ends exactly once ([Ending values](#ending-values)); using a value twice is
`doubleUse` (LIN001), because the first step already consumed it.

Each argument must be of the sort of its parameter: a food, a quantity, a value of an enum or
a piece of equipment. `fry(pork, high, 3 min)` puts a heat where a time is expected, and is
`TYP015`.

A mixture has no state of its own: an effect changes each ingredient in it that has the axis
of the effect, and a requirement is checked ingredient by ingredient. When the step changes a
state, its requirement is checked on the ingredients that its effects reach, or on all of them
when it reaches none: `cookRice([soaked, salt], water)` checks the rice and not the salt, which has
no `doneness`. When the step changes no state, as `layer` and `mix`, its requirement is checked
on every ingredient. A step whose effects reach no ingredient is `effectLost`. Lettuce has no `doneness`, so frying it changes
nothing:

<!-- file: warmSalad.ozen -->
```ozen
recipe warmSalad {
  ingredients {
    lettuce: 100 g
  }
  let fried = lettuce |> wash |> fry(1 min)
}
```

<!-- run: ozen check warmSalad.ozen -->
```text
info SCH009 criticalPath warmSalad.ozen:1:8-1:17 args=["240 s"]: The critical path is 240 s
--> warmSalad.ozen:1
 | recipe warmSalad {
 |        ^~~~~~~~~
result ok errors=0 warnings=0 infos=1
```

`until:` names the state a heating step brings its food to, such as
`simmer(until: doneness >= done)`, or a cue such as `until: boiling`. An action takes `until:`
when its output raises an `ordered` axis, as `simmer` raises `doneness`; its signature in the
definitions lists a parameter `until` whose type names those axes (`until doneness`).
`until:` on another action is `unknownArgument` (NAM013),
and a target on an axis that is not `ordered`, such as `temp >= hot`, is `untilTarget`
(TYP023). The step follows the first leaf of its input that is below
the target on that axis, in the order of the leaves; the JSON IR names its type as
`until.food`. A leaf that has reached the target already is not followed, and the data of the
estimates does not change the choice. A step with `until:` and no time takes its time from the
[estimates](estimates.md#the-time-of-until-asm010).

A target that every leaf with the axis has reached already is `untilTarget` (TYP023) too, and
so are a target on an `ordered` axis that the action does not raise
(`simmer(until: browning >= light)`), a comparison other than `>=` (`doneness <= done`) and a
value that is neither a comparison nor a cue (`until: done`, `until: 30 min`). A
cue, a value of the std's `enum Cue` (`fragrant`, `translucent`, `boiling`, `thickened`) or of
an enum marked `@cue`, changes no state and needs a time: a step with a cue and no time is
`durationUnknown` (SCH012), a warning.

<!-- file: reach.ozen -->
```ozen
recipe soup {
  ingredients {
    onion: 1 pcs
    water: 400 ml
  }
  let cooked = simmer([onion |> peel |> cut(slice), water], 10 min)
  let again = cooked |> simmer(5 min, until: doneness >= done)
}

recipe stews {
  ingredients {
    a: Carrot 1 pcs
    b: Carrot 1 pcs
    c: Carrot 1 pcs
    d: Carrot 1 pcs
  }
  let browned = a |> wash |> simmer(30 min, until: browning >= light)
  let below = b |> wash |> simmer(30 min, until: doneness <= done)
  let bare = c |> wash |> simmer(30 min, until: done)
  let timed = d |> wash |> simmer(until: 30 min)
  let pot = mix([browned, below, bare, timed])
}
```

<!-- run: ozen check reach.ozen -->
```text
info SCH009 criticalPath reach.ozen:1:8-1:12 args=["1200 s"]: The critical path is 1200 s
--> reach.ozen:1
 | recipe soup {
 |        ^~~~
info ASM013 callForm reach.ozen:6:16-6:68 args=["simmer([onion |> peel |> cut(slice), water], 10 min)", "[onion |> peel |> cut(slice), water] |> simmer(10 min)"]: simmer([onion |> peel |> cut(slice), water], 10 min) is written in call form; write [onion |> peel |> cut(slice), water] |> simmer(10 min)
--> reach.ozen:6
 |   let cooked = simmer([onion |> peel |> cut(slice), water], 10 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP023 untilTarget reach.ozen:7:46-7:62 args=["simmer", "doneness >= done"]: simmer cannot go on until doneness >= done
--> reach.ozen:7
 |   let again = cooked |> simmer(5 min, until: doneness >= done)
 |                                              ^~~~~~~~~~~~~~~~
info SCH009 criticalPath reach.ozen:10:8-10:13 args=["2100 s"]: The critical path is 2100 s
--> reach.ozen:10
 | recipe stews {
 |        ^~~~~
error TYP023 untilTarget reach.ozen:17:52-17:69 args=["simmer", "browning >= light"]: simmer cannot go on until browning >= light
--> reach.ozen:17
 |   let browned = a |> wash |> simmer(30 min, until: browning >= light)
 |                                                    ^~~~~~~~~~~~~~~~~
error TYP023 untilTarget reach.ozen:18:50-18:66 args=["simmer", "doneness <= done"]: simmer cannot go on until doneness <= done
--> reach.ozen:18
 |   let below = b |> wash |> simmer(30 min, until: doneness <= done)
 |                                                  ^~~~~~~~~~~~~~~~
error TYP023 untilTarget reach.ozen:19:49-19:53 args=["simmer", "done"]: simmer cannot go on until done
--> reach.ozen:19
 |   let bare = c |> wash |> simmer(30 min, until: done)
 |                                                 ^~~~
error TYP023 untilTarget reach.ozen:20:42-20:48 args=["simmer", "30 min"]: simmer cannot go on until 30 min
--> reach.ozen:20
 |   let timed = d |> wash |> simmer(until: 30 min)
 |                                          ^~~~~~
info ASM013 callForm reach.ozen:21:13-21:47 args=["mix([browned, below, bare, timed])", "[browned, below, bare, timed] |> mix"]: mix([browned, below, bare, timed]) is written in call form; write [browned, below, bare, timed] |> mix
--> reach.ozen:21
 |   let pot = mix([browned, below, bare, timed])
 |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=5 warnings=0 infos=4
```

`simmer` can say whether its pot is covered: `lid: covered` or `lid: uncovered`, the values of
the std's `enum Lid`. Its parameter is `lid: Lid? = none`, so a `simmer` that writes no lid, or
writes `lid: none`, does not say, and with the record checks on (`--record`) it is not asked for
one: a lid left out gets no `defaultArgument` (REC002) and no slot in the record
([Records](#records)). The lid changes no type, state, amount, time or schedule; the rendered
recipe says it. A name that is no value of `Lid` is `undefined` (NAM001), a value of another enum
`axisValue` (TYP013), and `lid:` on another action `unknownArgument` (NAM013).

<!-- file: pots.ozen -->
```ozen
recipe twoPots {
  ingredients {
    onion: 1 pcs
    carrot: 1 pcs
    a: Water 200 ml
    b: Water 200 ml
  }
  let onionSoup = simmer([onion |> peel |> cut(slice, 3 mm), a], 10 min, lid: covered)
  let carrotSoup = simmer([carrot |> peel |> cut(rollCut, 20 mm), b], 15 min, lid: uncovered)
  let soup = mix([onionSoup, carrotSoup])
}
```

<!-- run: ozen render --kind recipe --lang en pots.ozen -->
```text
# two pots

## Ingredients
- onion, 1
- carrot, 1
- water, 200 ml
- water, 200 ml

## Steps
1. Peel onion, then cut into slices (3 mm).
2. Cover and simmer onion, water over low heat for 10 min.
3. Peel carrot, then cut into rolling wedges (20 mm).
4. Simmer carrot, water uncovered over low heat for 15 min.
5. Mix onion, water, carrot, water.
```

## Ending values

Every value of a recipe or a menu ends exactly once. A value ends when it is:

- served (`plate`);
- given to a step: any argument of a call, an item of `[a, b]`, or an argument of `make`;
- stored (`store`) or thrown away (`discard`);
- drained off or taken in by a step ([Water, oil and absorbed foods](#water-oil-and-absorbed-foods));
- the recipe's result, the value of its last step ([Result types](#result-types)).

A part with `discard: true`, such as the skin of the taro in [Definitions](#definitions), ends
by itself at the step that makes it. Any other value that does not end, whether a `let`, an
ingredient never used or a part of a tuple, is `unended` (LIN006), an error at the place that
binds it, with its name and type. The value of an expression statement that binds no name is
`unended` at the statement, named by the text of its expression:

<!-- file: salad.ozen -->
```ozen
recipe salad {
  ingredients {
    lettuce: 100 g
    tomato: 1 pcs
    cucumber: 1 pcs
    dressing: Dressing 1 tbsp
  }
  let leaves = lettuce |> wash |> tear
  let cubes = tomato |> wash |> cut(dice)
  cucumber |> wash
  let bowl = mix([leaves, cubes])
}
```

<!-- run: ozen check salad.ozen -->
```text
info SCH009 criticalPath salad.ozen:1:8-1:13 args=["480 s"]: The critical path is 480 s
--> salad.ozen:1
 | recipe salad {
 |        ^~~~~
error LIN006 unended salad.ozen:6:5-6:13 args=["dressing", "Dressing"]: dressing (Dressing) never ends: serve it, give it to a step, store it or discard it
--> salad.ozen:6
 |     dressing: Dressing 1 tbsp
 |     ^~~~~~~~
error LIN006 unended salad.ozen:10:3-10:19 args=["cucumber |> wash", "Cucumber<surface has wet>"]: cucumber |> wash (Cucumber<surface has wet>) never ends: serve it, give it to a step, store it or discard it
--> salad.ozen:10
 |   cucumber |> wash
 |   ^~~~~~~~~~~~~~~~
info ASM013 callForm salad.ozen:11:14-11:34 args=["mix([leaves, cubes])", "[leaves, cubes] |> mix"]: mix([leaves, cubes]) is written in call form; write [leaves, cubes] |> mix
--> salad.ozen:11
 |   let bowl = mix([leaves, cubes])
 |              ^~~~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=2
```

Seasoning the bowl with the dressing ends both, and `store(dressing)` or `discard(dressing)`
would end the dressing alone; the washed cucumber ends when a step takes it. A food divided with `/` ends when its shares add up to the whole:
after `let half = pork / 2` and a step that uses `half`, the other half of `pork` is `unended`
at `pork`. `allow`, `warn` and `deny` select the code by its name, as for any
`LIN` code: `--warn unended` makes it a warning. A value that has ended cannot end again: an
item of `[a, b]` that was discarded, stored or given to a step before is `doubleUse`.
The foods of a bound list are used when the list is: after `let both = [diced, pork]`, a step
that takes `both` by its name (`combine(both)`, `mix(both)`, `both |> combine`) uses each food
at `both`. A food used before, as in `fry(pork, 5 min)` or an earlier `combine(both)`, is
`doubleUse` there, named as the list writes it (`["pork"]`), and a whole food whose portion
was used is `insufficient` (LIN002). One use of a bound list reports one food, and a food
reported where the list was bound is not reported again. The mixture the list makes is a new
value, which a later step may use.

## Result types

`recipe name -> Type` declares the type of the recipe's result, the value of its last
step. `Type` is a defined ingredient or alias, such as `CookedRice` (the alias
`Rice<doneness: done>`) or `Mixture<contains ...>` below, or a dish ([Dishes](#dishes));
another name is `undefined`. The name of a recipe is not a type. The result must be of that
type, and the states written in `<...>` must hold for it. The check runs each time the recipe
is made, with the arguments of that `make`. A value with arguments, such as
`form: pieces(dice, 3 mm)`, is judged as in a requirement ([Value arguments](#value-arguments)).
The states written are checked first: a name that is no axis of the food is `undefined`, and a
value that is not a value of its axis is `axisValue` (TYP013); the result is then not compared
with the type. A result that does not match is `outputMismatch`:

<!-- file: gohan.ozen -->
```ozen
recipe gohan -> CookedRice {
  ingredients {
    rice: 300 g
  }
  let soaked = soak(rice)
}
```

<!-- run: ozen check gohan.ozen -->
```text
info SCH009 criticalPath gohan.ozen:1:8-1:13 args=["1800 s"]: The critical path is 1800 s
--> gohan.ozen:1
 | recipe gohan -> CookedRice {
 |        ^~~~~
error TYP019 outputMismatch gohan.ozen:1:17-1:27 args=["gohan", "Rice<surface has wet, hydration: soaked(1800 s)>"]: The output type of gohan differs from its result (Rice<surface has wet, hydration: soaked(1800 s)>)
--> gohan.ozen:1
 | recipe gohan -> CookedRice {
 |                 ^~~~~~~~~~
info ASM013 callForm gohan.ozen:5:16-5:26 args=["soak(rice)", "rice |> soak"]: soak(rice) is written in call form; write rice |> soak
--> gohan.ozen:5
 |   let soaked = soak(rice)
 |                ^~~~~~~~~~
error SAF001 undercooked gohan.ozen:5:16-5:26 args=["Rice", "raw"]: Rice is undercooked (raw)
--> gohan.ozen:5
 |   let soaked = soak(rice)
 |                ^~~~~~~~~~
result error errors=2 warnings=0 infos=2
```

The type of a mixture lists the ingredients in it, each with its state, as in
`Mixture<contains Onion<doneness: done, form: pieces(slice, 3 mm), skin: removed>, contains Water>`.
A result type can ask for some of them: `contains Onion<form: pieces>` holds when the
mixture has at least one onion and every onion in it is cut. The other ingredients are not
checked. Mixing mixtures gives one flat list, in which an ingredient in the same state is
listed once. A `contains` that does not hold is `containsMismatch`:

<!-- file: soup.ozen -->
```ozen
recipe onionSoup -> Mixture<contains Onion<form: pieces>> {
  ingredients {
    onion: 1 pcs
    water: 400 ml
  }
  let peeled = onion |> peel
  let soup = simmer([peeled, water], 10 min)
}
```

<!-- run: ozen check --estimates off soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:1:8-1:17 args=["720 s"]: The critical path is 720 s
--> soup.ozen:1
 | recipe onionSoup -> Mixture<contains Onion<form: pieces>> {
 |        ^~~~~~~~~
error TYP026 containsMismatch soup.ozen:1:29-1:57 args=["onionSoup", "contains Onion<form: pieces>", "Mixture<contains Onion<doneness: done, skin: removed, temp: hot>, contains Water<temp: hot>>"]: The result of onionSoup does not match contains Onion<form: pieces> (Mixture<contains Onion<doneness: done, skin: removed, temp: hot>, contains Water<temp: hot>>)
--> soup.ozen:1
 | recipe onionSoup -> Mixture<contains Onion<form: pieces>> {
 |                             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm soup.ozen:7:14-7:45 args=["simmer([peeled, water], 10 min)", "[peeled, water] |> simmer(10 min)"]: simmer([peeled, water], 10 min) is written in call form; write [peeled, water] |> simmer(10 min)
--> soup.ozen:7
 |   let soup = simmer([peeled, water], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=2
```

A recipe with several results declares them in parentheses, `-> (A, B)`, and its last step
gives them; `let (a, b) = make r` binds them in a menu:

<!-- file: rice.ozen -->
```ozen
recipe rice -> (CookedRice, CookedRice) {
  ingredients {
    rice: 450 g
  }
  let cooked = rice |> wash |> simmer(20 min)
  let (now, later) = split(cooked, 300 g)
}

menu dinner(people: 2) {
  let (now, later) = make rice
  store(later)
  serve main {
    plate perPerson on RiceBowl { now }
  }
}
```

<!-- run: ozen check rice.ozen -->
```text
info SCH009 criticalPath rice.ozen:1:8-1:12 args=["1380 s"]: The critical path is 1380 s
--> rice.ozen:1
 | recipe rice -> (CookedRice, CookedRice) {
 |        ^~~~
info EST016 heatingNotJudged rice.ozen:5:16-5:46 args=["simmer", "Rice", "done"]: simmer is not checked against the estimates for Rice at done, for which they have no heating data; check that it is cooked through
--> rice.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath rice.ozen:9:6-9:12 args=["1440 s"]: The critical path is 1440 s
--> rice.ozen:9
 | menu dinner(people: 2) {
 |      ^~~~~~
info ASM013 callForm rice.ozen:11:3-11:15 args=["store(later)", "later |> store"]: store(later) is written in call form; write later |> store
--> rice.ozen:11
 |   store(later)
 |   ^~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=4
```

A type written after `->` checks the one recipe that writes it. A dish that several recipes
make, or that has more to say than its type, is declared once with `dish`.

## Dishes

`dish NAME { ... }` declares what a dish is. A recipe names the dish after `->`, where a result
type goes, and any number of recipes may name one dish. Its fields:

| Field | Value |
| --- | --- |
| `food` | the type the result must have, written as a result type is ([Result types](#result-types)) |
| `liquid` | `true` for a dish served as a liquid |
| `concentration` | a section of `TYPE: RANGE`, the share of a food by mass |
| `serve` | `chilled` or `frozen`, how cold the dish is served |
| `meta` | free data; the checks do not read it |

and `check` lines. Each field may be left out, and a dish without fields holds for any result.
Another field is `unknownField` (NAM023).

A value of a dish is the result of a recipe that names it. Each recipe is judged by its own
result, each time it is made, with the arguments of that `make`, and as the entry with its own
servings. A fault is reported at the name after `->` of the recipe, and two `make`s that fail
it the same way give one line.

`dish` is a word only at the start of a declaration, so a recipe, a value or a parameter named
`dish` keeps working. A dish takes a name that no other definition of its module takes
(`duplicateDefinition`, NAM004), and it is visible as a type is: another module imports it by
name, and a `local dish` stays in its module. A dish name is a type only after `->` of a
recipe: as a parameter's type, an action's output, a requirement or the type of a `buy` it is
`declarationKind` (TYP029).

**`food`** is checked as a result type is: a result of another type is `outputMismatch`
(TYP019), and a `contains` that does not hold `containsMismatch` (TYP026).

**`liquid: true`** makes every value of the dish a liquid: plated on a vessel that is not
`HoldsLiquid`, it is `vesselLiquid` (TYP014), an error with the estimates on or off, and the
estimates do not judge it again. Without `liquid`, or with `liquid: false`, the estimates judge
whether a mixture is a liquid from the volumes of its ingredients (`EST002`,
[estimates.md](estimates.md)). The field never makes a food dry: a single food is a liquid when
it has the trait `Liquid`, unless its `form` is `foam` or its `temp` is `frozen`, so water and
boiled water are liquids in any dish, and whipped cream and a frozen liquid are not.

<!-- file: soup.ozen -->
```ozen
dish OnionSoup {
  food: Mixture<contains Onion<form: pieces, doneness: done>>
  liquid: true
}

recipe sliced -> OnionSoup {
  ingredients {
    onion: 1 pcs
    dashi: 400 ml
  }
  let soup = simmer([onion |> peel |> cut(slice), dashi], 10 min)
}

recipe whole -> OnionSoup {
  ingredients {
    onion: 1 pcs
    dashi: 400 ml
  }
  let soup = simmer([onion |> peel, dashi], 10 min)
}

menu dinner {
  let soup = make sliced
  serve main {
    plate perPerson on FlatPlate { soup }
  }
}
```

<!-- run: ozen check --estimates off soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:6:8-6:14 args=["900 s"]: The critical path is 900 s
--> soup.ozen:6
 | recipe sliced -> OnionSoup {
 |        ^~~~~~
info ASM013 callForm soup.ozen:11:14-11:66 args=["simmer([onion |> peel |> cut(slice), dashi], 10 min)", "[onion |> peel |> cut(slice), dashi] |> simmer(10 min)"]: simmer([onion |> peel |> cut(slice), dashi], 10 min) is written in call form; write [onion |> peel |> cut(slice), dashi] |> simmer(10 min)
--> soup.ozen:11
 |   let soup = simmer([onion |> peel |> cut(slice), dashi], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath soup.ozen:14:8-14:13 args=["720 s"]: The critical path is 720 s
--> soup.ozen:14
 | recipe whole -> OnionSoup {
 |        ^~~~~
error TYP026 containsMismatch soup.ozen:14:17-14:26 args=["whole", "contains Onion<form: pieces, doneness: done>", "Mixture<contains Onion<doneness: done, skin: removed, temp: hot>, contains Dashi<doneness: done, temp: hot>>"]: The result of whole does not match contains Onion<form: pieces, doneness: done> (Mixture<contains Onion<doneness: done, skin: removed, temp: hot>, contains Dashi<doneness: done, temp: hot>>)
--> soup.ozen:14
 | recipe whole -> OnionSoup {
 |                 ^~~~~~~~~
info ASM013 callForm soup.ozen:19:14-19:52 args=["simmer([onion |> peel, dashi], 10 min)", "[onion |> peel, dashi] |> simmer(10 min)"]: simmer([onion |> peel, dashi], 10 min) is written in call form; write [onion |> peel, dashi] |> simmer(10 min)
--> soup.ozen:19
 |   let soup = simmer([onion |> peel, dashi], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath soup.ozen:22:6-22:12 args=["960 s"]: The critical path is 960 s
--> soup.ozen:22
 | menu dinner {
 |      ^~~~~~
error TYP014 vesselLiquid soup.ozen:25:36-25:40 args=["soup", "FlatPlate"]: soup is a liquid and cannot be served on FlatPlate
--> soup.ozen:25
 |     plate perPerson on FlatPlate { soup }
 |                                    ^~~~
result error errors=2 warnings=0 infos=5
```

**`concentration { Salt: 0.6..1.2 % }`** gives, for each key, the share by mass of the foods the
key names in the result: an ingredient, an alias (the foods in its state, or each of its
candidates) or a trait (`Seasoning` counts salt and miso). The share is the mass of those foods
over the mass of the whole result, from the amounts of the steps: a food that a step drains
off, as the water of `boil`, is not in the result, a food that a step absorbs is, and what
evaporates is not seen ([Water, oil and absorbed foods](#water-oil-and-absorbed-foods)). The
lowest share takes the least of the key's foods against the most of the others, and the highest
the reverse. The share is judged in three values, as a value argument is
([Value arguments](#value-arguments)): outside the range, `concentrationMismatch` (TYP041), an
error at the recipe's `-> NAME` with the share and the last argument `definite`; partly inside,
an info of the same code with `possible`, whose message says the share may fall outside the
range, and which `--strict` raises to a warning; inside, nothing. A food whose mass is not known, such as one
counted in `pcs` without a `unitWeight`, is `massUnknown` (ASM012), and the key is not judged.
An undefined key is `undefined`, a key of another kind `declarationKind` (TYP029), a range in
another unit (`3 g`, `10 ml`) `dimension` (TYP001), and a number without `%` (`0.02..0.03`)
`type` (TYP015); such a key is not judged.

<!-- file: soup.ozen -->
```ozen
dish OnionSoup {
  concentration { Salt: 0.5..1.2 % }
}

recipe mild -> OnionSoup {
  ingredients {
    onion: 1 pcs
    water: 400 ml
    salt: 3 g
  }
  let soup = simmer([onion |> peel |> cut(slice), water, salt], 10 min)
}

recipe salty -> OnionSoup {
  ingredients {
    onion: 1 pcs
    water: 400 ml
    salt: 30 g
  }
  let soup = simmer([onion |> peel |> cut(slice), water, salt], 10 min)
}
```

<!-- run: ozen check --strict soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:5:8-5:12 args=["900 s"]: The critical path is 900 s
--> soup.ozen:5
 | recipe mild -> OnionSoup {
 |        ^~~~
warning TYP041 concentrationMismatch soup.ozen:5:16-5:25 args=["mild", "Salt", "0.5..1.2 %", "0.459..0.544 %", "possible"]: In mild, the share of Salt by mass is 0.459..0.544 %, which may fall outside the dish's 0.5..1.2 %; narrow the amounts, or widen the range
--> soup.ozen:5
 | recipe mild -> OnionSoup {
 |                ^~~~~~~~~
info ASM013 callForm soup.ozen:11:14-11:72 args=["simmer([onion |> peel |> cut(slice), water, salt], 10 min)", "[onion |> peel |> cut(slice), water, salt] |> simmer(10 min)"]: simmer([onion |> peel |> cut(slice), water, salt], 10 min) is written in call form; write [onion |> peel |> cut(slice), water, salt] |> simmer(10 min)
--> soup.ozen:11
 |   let soup = simmer([onion |> peel |> cut(slice), water, salt], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath soup.ozen:14:8-14:13 args=["900 s"]: The critical path is 900 s
--> soup.ozen:14
 | recipe salty -> OnionSoup {
 |        ^~~~~
error TYP041 concentrationMismatch soup.ozen:14:17-14:26 args=["salty", "Salt", "0.5..1.2 %", "4.412..5.188 %", "definite"]: In salty, the share of Salt by mass is 4.412..5.188 %, not within the dish's 0.5..1.2 %; change the amounts or the range
--> soup.ozen:14
 | recipe salty -> OnionSoup {
 |                 ^~~~~~~~~
info ASM013 callForm soup.ozen:20:14-20:72 args=["simmer([onion |> peel |> cut(slice), water, salt], 10 min)", "[onion |> peel |> cut(slice), water, salt] |> simmer(10 min)"]: simmer([onion |> peel |> cut(slice), water, salt], 10 min) is written in call form; write [onion |> peel |> cut(slice), water, salt] |> simmer(10 min)
--> soup.ozen:20
 |   let soup = simmer([onion |> peel |> cut(slice), water, salt], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=1 infos=4
```

An onion weighs a range, so the share of the mild soup is a range too, partly inside the
written one.

**`serve: chilled`** or **`serve: frozen`** says how cold the dish is served. At each plate of a
value of the dish, every food in it that has the axis `temp` and is not a `Seasoning` must be at
that temperature or colder; one above it is `serveTemperature` (TYP042), an error at the plated
value, with the temperature the food has and the last argument `food`. The temperature is the one the steps give: `chill` and
`freeze` make a food `chilled` and `frozen`, and a food starts at its `initial` value. Holding a
plate in a fridge does not chill its food: a jelly set in the fridge writes `chill` in its
steps. A food at room temperature mixed in after `chill`
makes the dish too warm until it is chilled again; a seasoning added after it, such as salt or a
dressing, does not. `serve` takes no warmer value, and another word is `axisValue` (TYP013):
`simmer`, `fry` and the other steps that cook a food do not change its `temp`, so the steps
cannot say that a dish is still hot.

<!-- file: salad.ozen -->
```ozen
dish ColdSalad {
  serve: chilled
}

recipe chilledSalad -> ColdSalad {
  ingredients {
    tomato: 1 pcs
    salt: 1 g
  }
  let cold = tomato |> wash |> cut(slice) |> chill(30 min)
  let salted = season(cold, with: salt)
}

recipe roomSalad -> ColdSalad {
  ingredients {
    tomato: 1 pcs
  }
  let sliced = tomato |> wash |> cut(slice)
}

menu lunch {
  let cold = make chilledSalad
  let room = make roomSalad
  serve main {
    plate perPerson on FlatPlate { cold }
    plate perPerson on FlatPlate { room } @chilled
  }
}
```

<!-- run: ozen check salad.ozen -->
```text
info SCH009 criticalPath salad.ozen:5:8-5:20 args=["2190 s"]: The critical path is 2190 s
--> salad.ozen:5
 | recipe chilledSalad -> ColdSalad {
 |        ^~~~~~~~~~~~
info ASM013 callForm salad.ozen:11:16-11:40 args=["season(cold, with: salt)", "cold |> season(with: salt)"]: season(cold, with: salt) is written in call form; write cold |> season(with: salt)
--> salad.ozen:11
 |   let salted = season(cold, with: salt)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath salad.ozen:14:8-14:17 args=["360 s"]: The critical path is 360 s
--> salad.ozen:14
 | recipe roomSalad -> ColdSalad {
 |        ^~~~~~~~~
info SCH009 criticalPath salad.ozen:21:6-21:11 args=["2250 s"]: The critical path is 2250 s
--> salad.ozen:21
 | menu lunch {
 |      ^~~~~
error TYP042 serveTemperature salad.ozen:26:36-26:40 args=["room", "chilled", "room", "food"]: room is to be served chilled by its dish, but a food in it is room; chill or freeze it before plating
--> salad.ozen:26
 |     plate perPerson on FlatPlate { room } @chilled
 |                                    ^~~~
result error errors=1 warnings=0 infos=4
```

A plated value of a dish with `serve:` waits for its serving in a fridge (`chilled`) or a
freezer (`frozen`), as `@chilled` and `@frozen` make it wait ([Annotations](#annotations)). An
annotation on its plate that asks for another hold (`@frozen` for a chilled dish, `@chilled` for
a frozen one, or `@keepWarm`) is `serveTemperature` at the annotation, with the hold the
annotation asks for and the last argument `annotation`, so the message says that the annotation,
not the food, disagrees with the dish; `@serveWithin` and the
properties made from it, such as `@piping`, are times and are not compared.

**`check CODE name: CONDITION else LEVEL`** in a dish runs on each value of the dish, after
`food` and `concentration`. It has the form and the rules of a type's check
([Definitions](#definitions)): the code is required, a code of your own is from 900 to 999, and
the name selects it in `allow`, `warn` and `deny`. Its condition compares numbers, quantities
and four names, each for one serving of the `make`: `servings`, `mass`, `volume` and
`mass(TYPE)`, the mass of the foods that `TYPE` names, as a key of `concentration` names them.
Another name, such as `cooks` or `kitchen.floor.capacity`, is `checkForm` (TYP037), and the
check does not run. A check that does not hold reports its own code and name at the recipe's
`-> NAME`. A food whose mass is not known is `massUnknown` (ASM012), one whose volume is not
known `volumeUnknown` (ASM011), and a recipe whose servings are not known `servingsUnknown`
(TYP020); the checks that read them do not run.

<!-- file: soup.ozen -->
```ozen
dish CabbageSoup {
  food: Mixture<contains Cabbage<doneness: done>>
  check OZN901 portion: mass <= 300 g else warn
  check OZN902 salted: mass(Salt) >= 1 g
}

recipe soup(servings: 2) -> CabbageSoup {
  ingredients {
    cabbage: 297 g
    water: 400 ml
    salt: 3 g
  }
  let leaves = cabbage |> wash |> cut(roughChop)
  let simmered = simmer([leaves, water, salt], 10 min)
}
```

<!-- run: ozen check soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:7:8-7:12 args=["960 s"]: The critical path is 960 s
--> soup.ozen:7
 | recipe soup(servings: 2) -> CabbageSoup {
 |        ^~~~
warning OZN901 portion soup.ozen:7:29-7:40: portion
--> soup.ozen:7
 | recipe soup(servings: 2) -> CabbageSoup {
 |                             ^~~~~~~~~~~
info ASM013 callForm soup.ozen:14:18-14:55 args=["simmer([leaves, water, salt], 10 min)", "[leaves, water, salt] |> simmer(10 min)"]: simmer([leaves, water, salt], 10 min) is written in call form; write [leaves, water, salt] |> simmer(10 min)
--> soup.ozen:14
 |   let simmered = simmer([leaves, water, salt], 10 min)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=1 infos=2
```

The soup weighs 700 g for two servings, 350 g a serving, with 1.5 g of salt a serving.

## Value arguments

A value of an axis can declare arguments, as `pieces(style: CutStyle, size: Length)` of `form`
and `soaked(time: Time)` of `hydration`. In a requirement or a result type they are written by
position (`pieces(dice, 20..40 mm)`) or by name (`pieces(size: 20..40 mm)`), and the ones left
out are not checked: `form: pieces` accepts any pieces and `form: pieces(dice)` dice of any
size. A written value says that the food's value lies in it, a range or a point. An argument
can also compare its name with a value by `<`, `<=`, `>` or `>=`, as
`hydration: soaked(time >= 30 min)` or `form: pieces(size <= 5 mm)`.

Each argument is judged in three values:

- the food's value lies inside the written one: it holds;
- the food's value lies outside it: it fails, with the default severity of `stateRequired`
  (TYP006) in a requirement and of `outputMismatch` (TYP019) in a result type;
- the food's value lies partly inside, or the food carries no known value: it may fail, an
  info of the same code, which `--strict` raises to a warning.

A requirement and a result type of the same text give the same verdict on the same food. A
name that the value does not declare is `undefined` (NAM001) at the name, and a value of
another dimension is `dimension` (TYP001) at the value. An argument past the declared ones
is `arity` (NAM012), and a slot written twice `duplicateArgument` (NAM014).

A slot of type `Food`, as `coated(with: Food)` of `surface`, holds the type of the food given
to it: `season(x, with: salt)` gives `surface has coated(Salt)`, and `coated(Salt)` in a
requirement holds for a food coated with salt, or with a food whose type has the trait it
names. A name in a slot of a quantity names a `property` whose value is a quantity, which is
checked for its dimension and compared as written; a name of another definition there, or a
quantity in a slot of a food, is `type` (TYP015). A comparison is written in a requirement or
a result type only: in an effect it is `effectForm` (TYP028), and on a slot of an enum that is
not `ordered` (`pieces(style >= dice)`) it is `axisValue` (TYP013).

<!-- file: dice.ozen -->
```ozen
action largeDice(x: Food<form: pieces(dice, 30..40 mm)>) -> x {
  takes 0 s
  waits: true
}

recipe stew {
  ingredients {
    a: Cucumber 1 pcs
    b: Cucumber 1 pcs
    c: Cucumber 1 pcs
  }
  let fits = a |> cut(dice, 32..38 mm) |> largeDice
  let partly = b |> cut(dice, 25..35 mm) |> largeDice
  let apart = c |> cut(dice, size: 10 mm) |> largeDice
  let bowl = mix([fits, partly, apart])
}
```

<!-- run: ozen check dice.ozen -->
```text
info SCH009 criticalPath dice.ozen:6:8-6:12 args=["300 s"]: The critical path is 300 s
--> dice.ozen:6
 | recipe stew {
 |        ^~~~
info TYP006 stateRequired dice.ozen:13:16-13:41 args=["largeDice", "x", "b |> cut(dice, 25..35 mm)"]: b |> cut(dice, 25..35 mm) is not in the state that largeDice needs for x
--> dice.ozen:13
 |   let partly = b |> cut(dice, 25..35 mm) |> largeDice
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~
error TYP006 stateRequired dice.ozen:14:15-14:42 args=["largeDice", "x", "c |> cut(dice, size: 10 mm)"]: c |> cut(dice, size: 10 mm) is not in the state that largeDice needs for x
--> dice.ozen:14
 |   let apart = c |> cut(dice, size: 10 mm) |> largeDice
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm dice.ozen:15:14-15:40 args=["mix([fits, partly, apart])", "[fits, partly, apart] |> mix"]: mix([fits, partly, apart]) is written in call form; write [fits, partly, apart] |> mix
--> dice.ozen:15
 |   let bowl = mix([fits, partly, apart])
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=3
```

<!-- run: ozen check --strict dice.ozen -->
```text
info SCH009 criticalPath dice.ozen:6:8-6:12 args=["300 s"]: The critical path is 300 s
--> dice.ozen:6
 | recipe stew {
 |        ^~~~
warning TYP006 stateRequired dice.ozen:13:16-13:41 args=["largeDice", "x", "b |> cut(dice, 25..35 mm)"]: b |> cut(dice, 25..35 mm) is not in the state that largeDice needs for x
--> dice.ozen:13
 |   let partly = b |> cut(dice, 25..35 mm) |> largeDice
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~
error TYP006 stateRequired dice.ozen:14:15-14:42 args=["largeDice", "x", "c |> cut(dice, size: 10 mm)"]: c |> cut(dice, size: 10 mm) is not in the state that largeDice needs for x
--> dice.ozen:14
 |   let apart = c |> cut(dice, size: 10 mm) |> largeDice
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm dice.ozen:15:14-15:40 args=["mix([fits, partly, apart])", "[fits, partly, apart] |> mix"]: mix([fits, partly, apart]) is written in call form; write [fits, partly, apart] |> mix
--> dice.ozen:15
 |   let bowl = mix([fits, partly, apart])
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=1 infos=2
```

## Water, oil and absorbed foods

A step can take a food that does not stay in its result. An action names such a parameter with
one of two fields ([Defining actions](#defining-actions)):

- `separates: water`: the step drains the food off and discards it, as the water of `boil`
  and the oil of `deepFry`. The food ends at the step, and its amount is not part of the
  result.
- `absorbs: water`: the subject takes the food in, as rice takes its water in `cookRice`. The
  food ends at the step; the result keeps the subject's type and states, and its amount is the
  two amounts summed by mass.

Each field may name several parameters (`absorbs: water, stock`), and each name is checked.

`boil` and `parboil` of `std` take `water: Water<temp: boiling>`, so the water is an
ingredient of the recipe and is brought to a boil first with `boilWater`. Water that has not
boiled is `stateRequired` (TYP006), whose fix is `boilWater`, and a call without water is
`arity` (NAM012). `boilFromCold` takes water at any temperature, for foods put in cold water.

<!-- file: potatoes.ozen -->
```ozen
recipe potatoes(servings: 2) {
  ingredients {
    potato: 1 pcs per serving
    water: Water 1 L
  }
  let boiled = potato |> peel |> boil(water, 15 min)
}
```

<!-- run: ozen check --fixes potatoes.ozen -->
```text
info SCH009 criticalPath potatoes.ozen:1:8-1:16 args=["1020 s"]: The critical path is 1020 s
--> potatoes.ozen:1
 | recipe potatoes(servings: 2) {
 |        ^~~~~~~~
info EST016 heatingNotJudged potatoes.ozen:6:16-6:53 args=["boil", "Potato", "done"]: boil is not checked against the estimates for Potato at done, for which they have no heating data; check that it is cooked through
--> potatoes.ozen:6
 |   let boiled = potato |> peel |> boil(water, 15 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP006 stateRequired potatoes.ozen:6:39-6:44 args=["boil", "water", "water"] fixes=["water |> boilWater"]: water is not in the state that boil needs for water
--> potatoes.ozen:6
 |   let boiled = potato |> peel |> boil(water, 15 min)
 |                                       ^~~~~
estimates version=0.6.0 sources=
result error errors=1 warnings=0 infos=2
```

<!-- file: potatoes.ozen -->
```ozen
recipe potatoes(servings: 2) {
  ingredients {
    potato: 1 pcs per serving
    water: Water 1 L
  }
  let boiled = potato |> peel |> boil(boilWater(water), 15 min)
}
```

<!-- run: ozen render --kind recipe --lang en potatoes.ozen -->
```text
# potatoes

## Ingredients
- potato, 2
- water, 1000 ml

## Steps
1. Peel potato.
2. Bring water to a boil.
3. Add potato to step 2. Boil it in water for 15 min.
```

The water stays in the ingredient list and the shopping list, and the boiled potatoes weigh
what the potatoes weighed. `cookRice` takes the water that the rice absorbs, and the cooked
rice weighs the rice and the water together:

<!-- file: gohan.ozen -->
```ozen
recipe gohan(servings: 2) {
  ingredients {
    rice: 150 g per serving
    riceWater: Water 200 ml per serving
  }
  let cooked = rice |> wash |> soak(30 min) |> cookRice(riceWater)
}
```

<!-- run: ozen debug ir gohan.ozen -->
```text
ir gohan
  %1 = in rice : Rice 300 g
  %2 = op wash %1 : Rice -> Rice<surface has wet> 300 g [hands, Washing; 60..180 s]
  %3 = op soak %2 time=1800 s : Rice<surface has wet> -> Rice<surface has wet, hydration: soaked(1800 s)> 300 g [Container; 1800 s; unattended]
  %4 = in riceWater : Water 400 ml
  %5 = choose cookRice %3, %4 : Rice<surface has wet, hydration: soaked(1800 s)>, Water -> Rice<doneness: done, surface has wet, hydration: soaked(1800 s), temp: hot> 698.26..699.988 g { cooker [RiceCooking; 2520..3240 s; unattended] | pot [hands, HeatSource<stovetop>, Pot; 1500..2100 s] | microwave [HeatSource<microwave>, Container; 900..1200 s; unattended] }
info SCH009 criticalPath gohan.ozen:1:8-1:13 args=["3180 s"]: The critical path is 3180 s
--> gohan.ozen:1
 | recipe gohan(servings: 2) {
 |        ^~~~~
info SCH003 variantChosen gohan.ozen:6:16-6:67 args=["cookRice", "microwave", "cooker", "earlier"]: cookRice uses microwave (it finishes earlier than cooker)
--> gohan.ozen:6
 |   let cooked = rice |> wash |> soak(30 min) |> cookRice(riceWater)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=2
```

The volume of an absorbing food is the two volumes summed, which a capacity compares
([Capacities](#capacities)). `simmer` keeps its liquid: the liquid is an item of its list, as
in `simmer([onion, dashi], 15 min)`, and stays in the result. `season` absorbs its seasoning,
so cabbage of 200 g seasoned with 3 g of salt weighs 203 g, and the salt counts in the
`concentration` of a dish ([Dishes](#dishes)). A food counted in `pcs` is summed through its
`unitWeight` (a tomato of 1 pcs seasoned with 3 g of salt weighs `153..203 g`); one without a
`unitWeight` is `densityMissing` (TYP002) when it is seasoned, and its amount written in grams,
or a `unitWeight` in its `props`, gives it a mass. The seasoning is summed the same way: salt
written as `1 tsp` (no `density`) or `1 pcs` (no `unitWeight`), or miso written in `ml`, is
`densityMissing` naming the seasoning, as a mixing step's food is; write it in grams. A food
parameter that is neither the subject nor
named by `separates` or `absorbs` is consumed by the step and adds nothing to the result's
amount. A food the subject absorbs or consumes stays
in it for safety as a leaf of its own, checked at its own doneness and with its own soil: it
keeps the doneness it had, and a step whose effect raises the result's doneness raises its own,
so raw chicken soaked into cooked rice is `undercooked` until the rice is cooked again, and
chicken cooked with the rice is not. A food converted from an unwashed carrot has its soil.

## Serving safely

A food is safe to serve when every ingredient in it is cooked enough. An ingredient writes the
lowest `doneness` at which it may be served as `minDoneness` in its `props`; a part may write
its own, which is read before the ingredient's. A leaf served below its `minDoneness` is
`undercooked` (SAF001), an error, at the plate and at the end of the recipe. A leaf whose
`minDoneness` is `surface` or `par`, served at or above it but below `done`, is `lightlyCooked`
(SAF006), a warning that names a light cooking, such as seared beef or a parboiled potato:

<!-- file: sides.ozen -->
```ozen
recipe sides(servings: 2) {
  ingredients {
    chicken: Chicken 100 g per serving
    potato: 1 pcs per serving
    water: Water 1 L
  }
  let sliced = chicken |> cut(slice, 5 mm)
  let blanched = potato |> peel |> cut(dice, 10 mm) |> parboil(boilWater(water), 3 min)
  let plateful = mix([sliced, blanched])
}
```

<!-- run: ozen check sides.ozen -->
```text
info SCH009 criticalPath sides.ozen:1:8-1:13 args=["900 s"]: The critical path is 900 s
--> sides.ozen:1
 | recipe sides(servings: 2) {
 |        ^~~~~
info EST016 heatingNotJudged sides.ozen:8:18-8:88 args=["parboil", "Potato", "par"]: parboil is not checked against the estimates for Potato at par, for which they have no heating data; check that it is cooked through
--> sides.ozen:8
 |   let blanched = potato |> peel |> cut(dice, 10 mm) |> parboil(boilWater(water), 3 min)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm sides.ozen:8:64-8:80 args=["boilWater(water)", "water |> boilWater"]: boilWater(water) is written in call form; write water |> boilWater
--> sides.ozen:8
 |   let blanched = potato |> peel |> cut(dice, 10 mm) |> parboil(boilWater(water), 3 min)
 |                                                                ^~~~~~~~~~~~~~~~
info ASM013 callForm sides.ozen:9:18-9:41 args=["mix([sliced, blanched])", "[sliced, blanched] |> mix"]: mix([sliced, blanched]) is written in call form; write [sliced, blanched] |> mix
--> sides.ozen:9
 |   let plateful = mix([sliced, blanched])
 |                  ^~~~~~~~~~~~~~~~~~~~~~~
error SAF001 undercooked sides.ozen:9:18-9:41 args=["Chicken", "raw"]: Chicken is undercooked (raw)
--> sides.ozen:9
 |   let plateful = mix([sliced, blanched])
 |                  ^~~~~~~~~~~~~~~~~~~~~~~
warning SAF006 lightlyCooked sides.ozen:9:18-9:41 args=["Potato"]: The Potato is lightly cooked: it may be served this way, but it is not cooked through; serve it so only if you mean to
--> sides.ozen:9
 |   let plateful = mix([sliced, blanched])
 |                  ^~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result error errors=1 warnings=1 infos=4
```

Every ingredient of `std` writes its `minDoneness`; [stdlib/README.md](../stdlib/README.md)
lists the values and the guideline behind each. An ingredient that writes none must be cooked
to `done` when it is `Hazard`, and may be served `raw` otherwise. A food without the axis
`doneness` takes `raw` only, so a `Hazard` ingredient without the axis and without
`minDoneness: raw` is `axisValue` (TYP013) at its name, as is one without the axis that
`contains:` an ingredient that must be cooked. `minDoneness` written twice in one `props` is
`duplicateArgument` (NAM014):

<!-- file: shellfish.ozen -->
```ozen
ingredient Scallop : Hazard {
  axes: doneness, form, surface, temp
  props {
    minDoneness: raw
  }
}
ingredient Clam : Hazard {
  axes: doneness, form, surface, temp
}
ingredient Oyster : Hazard {
  axes: form, surface, temp
}

recipe sashimi {
  ingredients {
    scallop: Scallop 4 pcs
    clam: Clam 4 pcs
  }
  let plateful = mix([scallop |> cut(slice, 5 mm), clam])
}
```

<!-- run: ozen check shellfish.ozen -->
```text
error TYP013 axisValue shellfish.ozen:10:12-10:18 args=["doneness", "done"]: doneness has no value done
--> shellfish.ozen:10
 | ingredient Oyster : Hazard {
 |            ^~~~~~
info SCH009 criticalPath shellfish.ozen:14:8-14:15 args=["300 s"]: The critical path is 300 s
--> shellfish.ozen:14
 | recipe sashimi {
 |        ^~~~~~~
info ASM013 callForm shellfish.ozen:19:18-19:58 args=["mix([scallop |> cut(slice, 5 mm), clam])", "[scallop |> cut(slice, 5 mm), clam] |> mix"]: mix([scallop |> cut(slice, 5 mm), clam]) is written in call form; write [scallop |> cut(slice, 5 mm), clam] |> mix
--> shellfish.ozen:19
 |   let plateful = mix([scallop |> cut(slice, 5 mm), clam])
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error SAF001 undercooked shellfish.ozen:19:18-19:58 args=["Clam", "raw"]: Clam is undercooked (raw)
--> shellfish.ozen:19
 |   let plateful = mix([scallop |> cut(slice, 5 mm), clam])
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=2
```

The raw scallop passes, the raw clam is `undercooked`, and the oyster could never reach its
`done`.

A mixture is checked leaf by leaf, each against its own `minDoneness`. A food that an action
makes from others (an output that names a new type) and an ingredient with `contains` take,
when they write none, the highest `minDoneness` of what went in. A food made by an action
without the axis `doneness` is `undercooked` when that value is above `raw`, as a paste ground
from raw chicken. `RawEdible` holds for a food whose
`minDoneness` is `raw`, and for a mixture when it holds for every leaf; a requirement
`Food<RawEdible>` and a rule `before RawEdible` read it. It is not written on an ingredient
([Removed syntax](#removed-syntax)).

**Soil.** An ingredient that `leaves: soil`, as `Carrot` and `Potato` of `std`, starts with
`surface has soil`. `wash` and `peel` remove it; heating does not. A leaf served with soil is
`soilServed` (SAF007), an error, where `undercooked` is checked. While its surface has soil, a
food leaves the dirt `soil` on what it touches. An ingredient that leaves soil without the axis
`surface` is `axisValue` (TYP013), since its soil could not be washed off.

<!-- file: sticks.ozen -->
```ozen
recipe sticks(servings: 2) {
  ingredients {
    carrot: 0.5 pcs per serving
    cucumber: 0.5 pcs per serving
  }
  let carrotSticks = carrot |> cut(julienne, 8 mm)
  let cucumberSticks = cucumber |> wash |> cut(julienne, 8 mm)
  let sticks = mix([carrotSticks, cucumberSticks])
}
```

<!-- run: ozen check sticks.ozen -->
```text
info SCH009 criticalPath sticks.ozen:1:8-1:14 args=["480 s"]: The critical path is 480 s
--> sticks.ozen:1
 | recipe sticks(servings: 2) {
 |        ^~~~~~
info ASM013 callForm sticks.ozen:8:16-8:51 args=["mix([carrotSticks, cucumberSticks])", "[carrotSticks, cucumberSticks] |> mix"]: mix([carrotSticks, cucumberSticks]) is written in call form; write [carrotSticks, cucumberSticks] |> mix
--> sticks.ozen:8
 |   let sticks = mix([carrotSticks, cucumberSticks])
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error SAF007 soilServed sticks.ozen:8:16-8:51 args=["Carrot"]: The Carrot still has soil on it; wash or peel it before serving
--> sticks.ozen:8
 |   let sticks = mix([carrotSticks, cucumberSticks])
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=2
```

A diagnostic of `SAF` keeps its severity ([Fixed diagnostics](#fixed-diagnostics)): `allow`,
`warn` and the options lower neither `undercooked` and `soilServed` nor hide the warning
`lightlyCooked`. So do the `axisValue`, `unknownArgument` and
`arity` of the argument of the std's `Allergen` (`Allergen<wheet>`), and the errors that would drop a diner's allergy: the
`axisValue` of a value of the std's `AllergenKind` (a diner's `allergies: [wheet]`, or a field of
a program's options type typed `[AllergenKind]`), the `type` (TYP015) of a value that is not a list
where `[AllergenKind]` is wanted (`allergies: milk`), the `unstatedPlace` (TYP024) of
`allergies: [unstated]` and the `type` of `allergies: [any amount]`, the `type` of an item of
`diners` that is not a record and of a diner written without the list, and the `unknownArgument`
of a field that `Diner` has not (`Diner { allergy: [milk] }`), also in a diner written as a record
without `Diner`. A dependency's is shown to the project, as its `SAF` errors are. A list of diners
with an item that is not a record keeps its other diners, and a diner written without the list is
read as one diner, so their allergies are still checked.

## Whole sizes

An ingredient may write `size` in its `props`: the longest dimension of the whole food, such as
a carrot's length. A step that gives a written size to a food whose `form` is not `pieces`
(a whole food, or one already blended) is compared with it in the three
values of [Value arguments](#value-arguments): a size above the whole size is `cutLarger`
(TYP040), a warning; one that only reaches above it is the same code as an info, a warning with
`--strict`. The default size of `cut` and a food without `size` are not compared. The produce
of `std` writes a provisional `size`.

<!-- file: stew.ozen -->
```ozen
recipe stew {
  ingredients {
    carrot: 1 pcs
    potato: 1 pcs
  }
  let carrotCut = carrot |> peel |> cut(rollCut, 250 mm)
  let potatoCut = potato |> peel |> cut(dice, 100..200 mm)
  let pot = simmer([carrotCut, potatoCut], 20 min)
}
```

<!-- run: ozen check --estimates off stew.ozen -->
```text
info SCH009 criticalPath stew.ozen:1:8-1:12 args=["1500 s"]: The critical path is 1500 s
--> stew.ozen:1
 | recipe stew {
 |        ^~~~
warning TYP040 cutLarger stew.ozen:6:19-6:57 args=["Carrot", "250 mm", "150..200 mm"]: The Carrot is cut to 250 mm, larger than the whole food (150..200 mm); check the size of the cut
--> stew.ozen:6
 |   let carrotCut = carrot |> peel |> cut(rollCut, 250 mm)
 |                   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info TYP040 cutLarger stew.ozen:7:19-7:59 args=["Potato", "100..200 mm", "70..120 mm"]: The Potato is cut to 100..200 mm, larger than the whole food (70..120 mm); check the size of the cut
--> stew.ozen:7
 |   let potatoCut = potato |> peel |> cut(dice, 100..200 mm)
 |                   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm stew.ozen:8:13-8:51 args=["simmer([carrotCut, potatoCut], 20 min)", "[carrotCut, potatoCut] |> simmer(20 min)"]: simmer([carrotCut, potatoCut], 20 min) is written in call form; write [carrotCut, potatoCut] |> simmer(20 min)
--> stew.ozen:8
 |   let pot = simmer([carrotCut, potatoCut], 20 min)
 |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=1 infos=3
```

## Menus and serving

A menu makes recipes and plates the results. `serve` names a course, and each `plate`
says how the dish is shared (`perPerson` or `shared`) and on which tableware:

<!-- file: lunch.ozen -->
```ozen
recipe soup(servings: 2) {
  ingredients {
    water: 200 ml per serving
    onion: 0.5 pcs per serving
  }
  let onionCut = onion |> peel |> cut(slice, 3 mm)
  let soup = simmer([water, onionCut], 15 min)
}

menu lunch(people: 2) {
  let soupPot = make soup
  serve main {
    plate perPerson on SoupBowl { soupPot }
  }
}
```

<!-- run: ozen debug ir --entry lunch lunch.ozen -->
```text
ir lunch
  %1 = in onion : Onion 1 pcs
  %2 = op peel %1 : Onion -> Onion<skin: removed> 1 pcs [hands, WorkSurface; 60..120 s]
  %3 = op cut %2 style=slice size=3 mm : Onion<skin: removed> -> Onion<form: pieces(slice, 3 mm), skin: removed> 1 pcs [hands, WorkSurface, CuttingSurface, Knife; 60..180 s]
  %4 = in water : Water 400 ml
  %5 = op combine %4, %3 : Water, Onion<form: pieces(slice, 3 mm), skin: removed> -> Mixture<contains Water, contains Onion<form: pieces(slice, 3 mm), skin: removed>> 548.26..649.988 g with RawEdible [0 s]
  %6 = op simmer %5 time=900 s heat=low lid=none : Mixture<contains Water, contains Onion<form: pieces(slice, 3 mm), skin: removed>> -> Mixture<contains Water<temp: hot>, contains Onion<doneness: done, form: pieces(slice, 3 mm), skin: removed, temp: hot>> 548.26..649.988 g with RawEdible [HeatSource<stovetop>, Pot; 900 s; unattended]
  wave 1
  %7 = plate perPerson %6 dish=soup on SoupBowl [hands, Vessel; 18..60 s]
info ASM007 provisionalValue lunch.ozen:6:18-6:51 args=["cut"]: The time to cut is a provisional value
--> lunch.ozen:6
 |   let onionCut = onion |> peel |> cut(slice, 3 mm)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue lunch.ozen:6:18-6:31 args=["peel"]: The time to peel is a provisional value
--> lunch.ozen:6
 |   let onionCut = onion |> peel |> cut(slice, 3 mm)
 |                  ^~~~~~~~~~~~~
info ASM013 callForm lunch.ozen:7:14-7:47 args=["simmer([water, onionCut], 15 min)", "[water, onionCut] |> simmer(15 min)"]: simmer([water, onionCut], 15 min) is written in call form; write [water, onionCut] |> simmer(15 min)
--> lunch.ozen:7
 |   let soup = simmer([water, onionCut], 15 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM004 unlimitedEquipment lunch.ozen:10:6-10:11: Without a kitchen, equipment and cooks were treated as unlimited
--> lunch.ozen:10
 | menu lunch(people: 2) {
 |      ^~~~~
info SCH009 criticalPath lunch.ozen:10:6-10:11 args=["1260 s"]: The critical path is 1260 s
--> lunch.ozen:10
 | menu lunch(people: 2) {
 |      ^~~~~
info ASM007 provisionalValue lunch.ozen:13:5-13:44 args=["plate"]: The time to plate is a provisional value
--> lunch.ozen:13
 |     plate perPerson on SoupBowl { soupPot }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=6
```

The info `unlimitedEquipment` says that no kitchen was given, so the check assumed enough
equipment.

The menu's `people` is the number of people. `make soup` without `servings:` makes the
recipe for that number; `make soup(servings: 4)` makes 4 servings. `plate perPerson` needs
one vessel for each person.

The result of `make soup` carries the label `soup`. The label is not part of the type: the
plate shows it (`dish=soup` above, and the key `dish` of the plated input in the result
JSON). It stays on the value through an action that returns its parameter, and a value made
by `combine`, by `assemble` or by an action that gives another ingredient has no label.

The result of `make` carries the allergens of every food in it, so a plate checks its diners
against all of them ([Options and diners](#options-and-diners)). `plate perPerson on A or B`
plates on `A` and, when the kitchen has fewer `A` than people, on `B` for the rest: the info
`vesselSubstituted` (KIT004) says how many; when all of them together are fewer than the
people, it is `vesselShortage` (KIT003). `assemble { a, b, c }` layers its items in the order
written into one `Assembly<contains ...>`, a step with hands and a vessel.

`property NAME = vesselOrder(V1, V2, ...)` names vessels in the order preferred, and
`plate ... on NAME` plates on them as `on V1 or V2 or ...` does. With `dryOnly: true` the order
takes no liquid: a liquid plated on it is `vesselLiquid` (TYP014), whichever vessel the kitchen
gives. `std` declares four orders:

| Property | Vessels in order |
| --- | --- |
| `deepPlate` | `DeepPlate`, `Donburi`, `Bowl` |
| `riceBowl` | `RiceBowl`, `Donburi` |
| `flatPlate` | `FlatPlate`, `Platter` |
| `smallBowl` | `SmallBowl`, `SmallPlate`, with `dryOnly: true` |

<!-- file: lunch.ozen -->
```ozen
recipe rice(servings: 2) {
  ingredients {
    rice: 150 g per serving
  }
  let cooked = rice |> wash |> simmer(20 min)
}

recipe soup(servings: 2) {
  ingredients {
    dashi: 150 ml per serving
  }
  let hot = simmer(dashi, 5 min)
}

menu lunch(people: 2) {
  let r = make rice
  let s = make soup
  serve main {
    plate perPerson on riceBowl { r }
    plate perPerson on smallBowl { s }
  }
}

kitchen home {
  places {
    stove: IHStove { burners: 2 }
  }
  tools {
    pot: Pot { count: 2 }
  }
  tableware {
    bowl: RiceBowl
    donburi: Donburi
    small: SmallBowl { count: 2 }
  }
}
```

<!-- run: ozen check --entry lunch -k home lunch.ozen -->
```text
info ASM007 provisionalValue lunch.ozen:5:16-5:28 args=["wash"]: The time to wash is a provisional value
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~
info EST016 heatingNotJudged lunch.ozen:5:16-5:46 args=["simmer", "Rice", "done"]: simmer is not checked against the estimates for Rice at done, for which they have no heating data; check that it is cooked through
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm lunch.ozen:12:13-12:33 args=["simmer(dashi, 5 min)", "dashi |> simmer(5 min)"]: simmer(dashi, 5 min) is written in call form; write dashi |> simmer(5 min)
--> lunch.ozen:12
 |   let hot = simmer(dashi, 5 min)
 |             ^~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged lunch.ozen:12:13-12:33 args=["simmer", "Dashi", "done"]: simmer is not checked against the estimates for Dashi at done, for which they have no heating data; check that it is cooked through
--> lunch.ozen:12
 |   let hot = simmer(dashi, 5 min)
 |             ^~~~~~~~~~~~~~~~~~~~
info KIT004 vesselSubstituted lunch.ozen:19:5-19:38 args=["Donburi", "1"]: 1 of Donburi are replaced by other vessels
--> lunch.ozen:19
 |     plate perPerson on riceBowl { r }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue lunch.ozen:20:5-20:39 args=["plate"]: The time to plate is a provisional value
--> lunch.ozen:20
 |     plate perPerson on smallBowl { s }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP014 vesselLiquid lunch.ozen:20:36-20:37 args=["s", "smallBowl"]: s is a liquid and cannot be served on smallBowl
--> lunch.ozen:20
 |     plate perPerson on smallBowl { s }
 |                                    ^
estimates version=0.6.0 sources=
result error errors=1 warnings=0 infos=6
```

The kitchen has one rice bowl, so the second person's rice goes in the donburi. The soup is a
liquid, and `smallBowl` is for dry food even though a `SmallBowl` holds liquid.

`buy NAME AMOUNT` is a food bought ready: a value of the type `NAME`, written wherever a value
can be, in a `let`, as an argument of a step, as an item of `plate` or `assemble`, or as an
alternative of `choose`. It takes the place of a `make` whose result has the same type.

A menu serves its courses in waves. `serve NAME after EARLIER + TIME { ... }` serves a course
at least `TIME` after `EARLIER`, a `serve` written before it in the same menu; an `EARLIER`
written later is `undefined` (NAM001). The time between is the meal: the cook's hands are at
the table, and only the steps that need no cook run then:

<!-- file: dinner.ozen -->
```ozen
recipe salad {
  ingredients {
    lettuce: 100 g
  }
  let torn = tear(lettuce)
}

recipe sweet {
  ingredients {
    cream: 200 ml
  }
  let chilled = chill(cream, 20 min)
  let whipped = whip(chilled)
}

menu dinner(people: 2) {
  let saladPlate = make salad
  let sweetPlate = make sweet
  serve main {
    plate perPerson on FlatPlate { saladPlate }
  }
  serve dessert after main + 30 min {
    plate perPerson on Glass { sweetPlate }
  }
}
```

<!-- run: ozen debug schedule --entry dinner -c 1 dinner.ozen -->
```text
schedule dinner level=1 cooks=1
  0..120 (30) %2 tear by cook1
  0..1200 (1200) %4 chill unattended
  120..180 (138) %6 plate perPerson by cook1
  1980..2340 (2160) %5 whip by cook1
  2340..2400 (2358) %7 plate perPerson by cook1
  serve main at 180
  serve dessert at 2400
  total 2400
info ASM007 provisionalValue dinner.ozen:5:14-5:27 args=["tear"]: The time to tear is a provisional value
--> dinner.ozen:5
 |   let torn = tear(lettuce)
 |              ^~~~~~~~~~~~~
info ASM013 callForm dinner.ozen:5:14-5:27 args=["tear(lettuce)", "lettuce |> tear"]: tear(lettuce) is written in call form; write lettuce |> tear
--> dinner.ozen:5
 |   let torn = tear(lettuce)
 |              ^~~~~~~~~~~~~
info ASM013 callForm dinner.ozen:12:17-12:37 args=["chill(cream, 20 min)", "cream |> chill(20 min)"]: chill(cream, 20 min) is written in call form; write cream |> chill(20 min)
--> dinner.ozen:12
 |   let chilled = chill(cream, 20 min)
 |                 ^~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue dinner.ozen:13:17-13:30 args=["whip"]: The time to whip is a provisional value
--> dinner.ozen:13
 |   let whipped = whip(chilled)
 |                 ^~~~~~~~~~~~~
info ASM013 callForm dinner.ozen:13:17-13:30 args=["whip(chilled)", "chilled |> whip"]: whip(chilled) is written in call form; write chilled |> whip
--> dinner.ozen:13
 |   let whipped = whip(chilled)
 |                 ^~~~~~~~~~~~~
info ASM004 unlimitedEquipment dinner.ozen:16:6-16:12: Without a kitchen, equipment and cooks were treated as unlimited
--> dinner.ozen:16
 | menu dinner(people: 2) {
 |      ^~~~~~
info ASM007 provisionalValue dinner.ozen:20:5-20:48 args=["plate"]: The time to plate is a provisional value
--> dinner.ozen:20
 |     plate perPerson on FlatPlate { saladPlate }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=7
```

A `serve` without `after` is served no earlier than the `serve` before it, with no meal in
between. Here the ice cream is bought, plated first and served with the stew:

<!-- file: dinner.ozen -->
```ozen
recipe stew {
  ingredients {
    pork: 300 g
    water: 600 ml
  }
  let stewed = simmer([pork, water], 40 min)
}

menu dinner(people: 2) {
  let stewPlate = make stew
  let ice = buy VanillaIce 200 g
  serve main {
    plate perPerson on DeepPlate { stewPlate }
  }
  serve dessert {
    plate perPerson on Glass { ice }
  }
}
```

<!-- run: ozen debug schedule --entry dinner -c 1 dinner.ozen -->
```text
schedule dinner level=1 cooks=1
  0..0 (0) %3 combine unattended
  0..2400 (2400) %4 simmer unattended
  0..60 (18) %7 plate perPerson by cook1
  2400..2460 (2418) %6 plate perPerson by cook1
  serve main at 2460
  serve dessert at 2460
  total 2460
info ASM013 callForm dinner.ozen:6:16-6:45 args=["simmer([pork, water], 40 min)", "[pork, water] |> simmer(40 min)"]: simmer([pork, water], 40 min) is written in call form; write [pork, water] |> simmer(40 min)
--> dinner.ozen:6
 |   let stewed = simmer([pork, water], 40 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM004 unlimitedEquipment dinner.ozen:9:6-9:12: Without a kitchen, equipment and cooks were treated as unlimited
--> dinner.ozen:9
 | menu dinner(people: 2) {
 |      ^~~~~~
info ASM007 provisionalValue dinner.ozen:16:5-16:37 args=["plate"]: The time to plate is a provisional value
--> dinner.ozen:16
 |     plate perPerson on Glass { ice }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=3
```

A recipe that is the entry is scheduled up to its last step, and plated only when it writes a
`serve` or has `@vessel` ([Annotations](#annotations)): without either it is `noPlating`
(ASM002), an info, as is a menu without `serve`. A food parameter of a recipe that is the entry
is taken as made elsewhere (`externalIngredient`, ASM003).

## Kitchens and schedules

A kitchen lists the equipment. With a kitchen, `ozen` checks that the equipment is enough
and plans the steps for each cook; [cli/README.md](../cli/README.md) shows a full schedule.

<!-- file: home.ozen -->
```ozen
recipe greenTea(servings: 2) {
  ingredients {
    water: 150 ml per serving
  }
  let hot = water |> boilWater
}

kitchen home {
  places {
    stove: IHStove { burners: 2 }
  }
  tools {
    pot: Pot
    kettle: Pot { capacity: 1 L }
  }
  tableware {
    glass: Glass { count: 4 }
  }
  calibration { stovetop: 1.2 }
}
```

<!-- run: ozen debug schedule -k home home.ozen -->
```text
schedule greenTea level=2 cooks=1
  0..720 (360) %2 boilWater unattended [stove#1, pot#1]
  total 720
result ok errors=0 warnings=0 infos=0
```

A kitchen has four sections and a field:

| Section or field | What it holds |
| --- | --- |
| `places` | places to work: a stove, a counter, a sink |
| `tools` | tools: pots, pans, knives, boards |
| `tableware` | vessels to plate on |
| `calibration` | a factor for each mode of `HeatSource` (`stovetop`, `oven`, `microwave`, `toaster`) that multiplies the times of the steps that use it; here the 5..10 min of `boilWater` take 360..720 s |
| `smallTools` | the tools the kitchen is taken to have when it does not list them, a list of tools as `type Kitchen` writes it (`smallTools: [Peeler, Whisk]`), where a name that is not a tool is `type` (TYP015); by default `type Kitchen` names `Peeler`, `MixingBowl`, `Colander`, `CookingChopsticks`, `Ladle`, `Whisk` and `MeasuringSpoon`, and a kitchen that writes the field names its own |

An entry is `name: Kind` or `name: Kind { fields }`. An entry of `places` or `tools` names a
`kind`, an entry of `tableware` a `vessel`. The fields come from the type of the kind's
entry, such as `count`, `burners` and `capacity`; every entry has `soakTime`, the soak before a wash, and a
tableware entry `washTime`, the wash of one piece, each with a default that the entry may override.
Another section, or another field written directly in the kitchen, is `unknownField`. A field's
value is checked against the type of the field, as a field of an options block is
([Options and diners](#options-and-diners)): `capacity: 500`, a number without a unit, is
`dimension` (TYP001), and `count: -1` is `rangeViolation` (TYP012).

`-k NAME` names a kitchen declared where the command reads: in the file when the target is a
`FILE`, and in every module of the package, `local` kitchens included, when the target is a
module path or there is none. `-k FILE` reads one from a file. A name that no declaration has,
or that two have, is an error of the command line: `ozen` prints it and exits 2 with no check.
A kitchen is used only when `-k` names it. A schedule with a kitchen is level 2; one without a
kitchen is level 0 or 1, and assumes enough equipment.

`kitchen NAME : Kitchen` is the same as `kitchen NAME`, and another type is `type` (TYP015). A
vessel under `tools` is `declarationKind` (TYP029), and two entries of one name, in one section
or in two, are `duplicateArgument` (NAM014, [Writing twice](#writing-twice)).

### Planning the schedule

An entry gives `count` units, 1 by default, and a stove `count` times `burners`; the schedule
numbers them `name#1`, `name#2`. A unit takes one step at a time, also a unit whose kind has
two capabilities, such as `OvenRange`. A kitchen has one counter and one sink (`counter#1`,
`sink#1`) unless its `places` name its own. The schedule counts units only: a counter's
`workSpots` and the floor's `capacity` do not limit it (the floor's `capacity` is read by the
check of `cooks` in `type Options`).

A count of things takes a whole number: an entry's `count` and `burners`, the options' `cooks`
and the number of people (`people`, `servings`), whether written or a type's default. A value
such as `count: 1.5` is `wholeCount` (TYP045) at the value, and the count is not read. A count
has a bound: an entry of a tool or a place gives at most 99 units (`count` times `burners`), an
entry of `tableware` at most 9,999 plates, the options at most 99 cooks, and an entry at most
9,999 people. Past it the count is `internalLimit` (MAC005) and is not read either: such an
entry gives no unit or plate, so a step that needs it is `requiresUnmet` (KIT002), the cooks
are 1, and the number of people is unknown, so no plate is counted for it and a choice is not
split.

A step whose `uses` names equipment that no entry of the kitchen gives, or that only an entry
with `count: 0` gives, is `requiresUnmet` (KIT002), and the step stays in the schedule without
that unit. A step that needs more units of one kind at once than the kitchen has is
`capacityShortage` (SCH005), and takes the units there are. Here the double boiler needs two
pots and the kitchen has one, and its frying pan has `count: 0`:

<!-- file: sides.ozen -->
```ozen
action doubleBoil(x: Food) -> x<doneness: done> {
  uses HeatSource<stovetop>, Pot, Pot
  takes 10 min @unattended
}

recipe sides(servings: 2) {
  ingredients {
    milk: 200 ml
    potato: 2 pcs
  }
  let warm = doubleBoil(milk)
  let fried = potato |> wash |> peel |> fry(5 min)
  serve main {
    plate shared on Bowl { warm }
    plate shared on FlatPlate { fried }
  }
}

kitchen home {
  places {
    stove: IHStove { burners: 2 }
  }
  tools {
    pot: Pot
    pan: FryingPan { count: 0 }
  }
  tableware {
    bowl: Bowl
    flat: FlatPlate
  }
}
```

<!-- run: ozen debug schedule -k home sides.ozen -->
```text
schedule sides level=2 cooks=1
  0..600 (600) %2 doubleBoil unattended [stove#1, pot#1]
  0..180 (60) %4 wash by cook1 [sink#1]
  180..300 (240) %5 peel by cook1 [counter#1]
  300..600 (600) %6 fry by cook1 [stove#2]
  600..660 (618) %7 plate shared by cook1 [bowl#1]
  660..720 (678) %8 plate shared by cook1 [flat#1]
  serve main at 720
  total 720
info ASM013 callForm sides.ozen:11:14-11:30 args=["doubleBoil(milk)", "milk |> doubleBoil"]: doubleBoil(milk) is written in call form; write milk |> doubleBoil
--> sides.ozen:11
 |   let warm = doubleBoil(milk)
 |              ^~~~~~~~~~~~~~~~
error SCH005 capacityShortage sides.ozen:11:14-11:30 args=["Pot", "2", "1"]: Not enough Pot (needs 2, has 1)
--> sides.ozen:11
 |   let warm = doubleBoil(milk)
 |              ^~~~~~~~~~~~~~~~
info EST016 heatingNotJudged sides.ozen:12:15-12:51 args=["fry", "Potato", "done"]: fry is not checked against the estimates for Potato at done, for which they have no heating data; check that it is cooked through
--> sides.ozen:12
 |   let fried = potato |> wash |> peel |> fry(5 min)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error KIT002 requiresUnmet sides.ozen:12:15-12:51 args=["FryingPan<heated: heat>"]: The kitchen has no FryingPan<heated: heat>
--> sides.ozen:12
 |   let fried = potato |> wash |> peel |> fry(5 min)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result error errors=2 warnings=0 infos=2
```

A step needs a cook for its whole time when its `uses` names `hands` and it is not
`@unattended`; the cook free earliest takes it, the lowest number on a tie. A step written with
`until:` needs a cook for its whole time too, even when its `uses` has no `hands`. Any other
step runs without a cook and shows `unattended`:

<!-- file: watch.ozen -->
```ozen
recipe soups {
  ingredients {
    a: Onion 1 pcs
    b: Onion 1 pcs
    wa: Water 400 ml
    wb: Water 400 ml
  }
  let watched = simmer([a |> peel |> cut(slice, 3 mm), wa], 10 min, until: doneness >= done)
  let left = simmer([b |> peel |> cut(slice, 3 mm), wb], 10 min)
  let both = mix([watched, left])
}
```

<!-- run: ozen debug schedule -c 1 watch.ozen -->
```text
schedule soups level=1 cooks=1
  0..120 (60) %2 peel by cook1
  120..240 (180) %8 peel by cook1
  240..420 (300) %3 cut by cook1
  420..420 (420) %5 combine unattended
  420..600 (480) %9 cut by cook1
  600..1200 (1200) %6 simmer by cook1
  600..600 (600) %11 combine unattended
  600..1200 (1200) %12 simmer unattended
  1200..1200 (1200) %13 combine unattended
  1200..1320 (1230) %14 mix by cook1
  total 1320
info ASM013 callForm watch.ozen:8:17-8:93 args=["simmer([a |> peel |> cut(slice, 3 mm), wa], 10 min, until: doneness >= done)", "[a |> peel |> cut(slice, 3 mm), wa] |> simmer(10 min, until: doneness >= done)"]: simmer([a |> peel |> cut(slice, 3 mm), wa], 10 min, until: doneness >= done) is written in call form; write [a |> peel |> cut(slice, 3 mm), wa] |> simmer(10 min, until: doneness >= done)
--> watch.ozen:8
 |   let watched = simmer([a |> peel |> cut(slice, 3 mm), wa], 10 min, until: doneness >= done)
 |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm watch.ozen:9:14-9:65 args=["simmer([b |> peel |> cut(slice, 3 mm), wb], 10 min)", "[b |> peel |> cut(slice, 3 mm), wb] |> simmer(10 min)"]: simmer([b |> peel |> cut(slice, 3 mm), wb], 10 min) is written in call form; write [b |> peel |> cut(slice, 3 mm), wb] |> simmer(10 min)
--> watch.ozen:9
 |   let left = simmer([b |> peel |> cut(slice, 3 mm), wb], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm watch.ozen:10:14-10:34 args=["mix([watched, left])", "[watched, left] |> mix"]: mix([watched, left]) is written in call form; write [watched, left] |> mix
--> watch.ozen:10
 |   let both = mix([watched, left])
 |              ^~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=3
```

A step can start when the steps whose values it takes have ended and its cook and units are
free. Of the steps that can start, the one with the longest path to the end of the schedule
goes first, the path counted with the upper end of each time and the first variant of each
action. Steps whose paths are equally long go in the order of their `%` numbers, the order in
which the statements first use their foods. Here the potato is written after the cucumber, but
its peel goes first, since 30 minutes of simmering follow it:

<!-- file: lunch.ozen -->
```ozen
recipe lunch(servings: 2) {
  ingredients {
    cucumber: 1 pcs
    potato: 2 pcs
    water: 1 L
  }
  let salad = cucumber |> wash |> cut(slice)
  let stew = simmer([potato |> peel, water], 30 min)
  serve main {
    plate shared on Bowl { stew }
    plate shared on Platter { salad }
  }
}

kitchen home {
  places {
    stove: IHStove
  }
  tools {
    board: CuttingBoard
    knife: Knife
    pot: Pot
    mixing: MixingBowl
  }
  tableware {
    bowl: Bowl
    platter: Platter
  }
}
```

<!-- run: ozen debug schedule -k home lunch.ozen -->
```text
schedule lunch level=2 cooks=1
  0..120 (60) %5 peel by cook1 [counter#1]
  120..300 (180) %2 wash by cook1 [sink#1]
  120..120 (120) %7 combine unattended
  120..1920 (1920) %8 simmer unattended [stove#1, pot#1]
  300..480 (360) %3 cut by cook1 [counter#1, board#1, knife#1]
  480..540 (498) %10 plate shared by cook1 [platter#1]
  1920..1980 (1938) %9 plate shared by cook1 [bowl#1]
  serve main at 1980
  total 1980
info ASM013 callForm lunch.ozen:8:14-8:53 args=["simmer([potato |> peel, water], 30 min)", "[potato |> peel, water] |> simmer(30 min)"]: simmer([potato |> peel, water], 30 min) is written in call form; write [potato |> peel, water] |> simmer(30 min)
--> lunch.ozen:8
 |   let stew = simmer([potato |> peel, water], 30 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=1
```

The scheduler also plans the ties in the reverse order, plans that reuse the units already
used, and a plan packed again from its end, and keeps the one that meets `@serveWithin` and
`@useWithin`, then the one that ends earliest, then the best by `prefer` in its order
([Options and diners](#options-and-diners)), and on a full tie the first it planned. Without
`serveAt` the schedule starts at 0 and ends as early as it can; with `serveAt` it is planned
back from that time, and each step starts as late as it can.

When the dirt that earlier steps left on a unit must be cleaned before the next step, by the
`rule` declarations of its dirt ([Definitions](#definitions)), the schedule inserts the
cleaning just before that step: a wash or a rinse takes the sink and a cook for the unit's
`washTime`, and a soak runs unattended for its `soakTime` first. The line names the unit and
the dirt, and the step reports `washInserted` (SCH006). The washing is not in the IR. Of the
units free at the same time, one that needs no cleaning goes first, then the order the kitchen
lists them. Here the raw chicken leaves `rawMeat` on the board and the knife, which must be
washed before they cut the cabbage, eaten raw:

<!-- file: dinner.ozen -->
```ozen
recipe dinner(servings: 2) {
  ingredients {
    chicken: 300 g
    cabbage: 0.25 pcs
    water: 600 ml
  }
  let salad = cabbage |> wash |> cut(julienne, 2 mm)
  let stew = simmer([chicken |> cut(dice, 20 mm), water], 30 min)
  serve main {
    plate shared on Bowl { stew }
    plate shared on Platter { salad }
  }
}

kitchen home {
  places {
    stove: IHStove
  }
  tools {
    board: CuttingBoard
    knife: Knife
    pot: Pot
    mixing: MixingBowl
  }
  tableware {
    bowl: Bowl
    platter: Platter
  }
}
```

<!-- run: ozen debug schedule -k home dinner.ozen -->
```text
schedule dinner level=2 cooks=1
  0..180 (60) %5 cut by cook1 [counter#1, board#1, knife#1]
  180..360 (240) %2 wash by cook1 [sink#1]
  180..180 (180) %7 combine unattended
  180..1980 (1980) %8 simmer unattended [stove#1, pot#1]
  360..480 (420) wash board#1 after rawMeat by cook1 [sink#1, board#1]
  480..540 (510) wash knife#1 after rawMeat by cook1 [sink#1, knife#1]
  540..720 (600) %3 cut by cook1 [counter#1, board#1, knife#1]
  720..780 (738) %10 plate shared by cook1 [platter#1]
  1980..2040 (1998) %9 plate shared by cook1 [bowl#1]
  serve main at 2040
  total 2040
info SCH006 washInserted dinner.ozen:7:15-7:53 args=["board#1", "rawMeat"]: A wash of board#1 was inserted (dirt: rawMeat)
--> dinner.ozen:7
 |   let salad = cabbage |> wash |> cut(julienne, 2 mm)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH006 washInserted dinner.ozen:7:15-7:53 args=["knife#1", "rawMeat"]: A wash of knife#1 was inserted (dirt: rawMeat)
--> dinner.ozen:7
 |   let salad = cabbage |> wash |> cut(julienne, 2 mm)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm dinner.ozen:8:14-8:66 args=["simmer([chicken |> cut(dice, 20 mm), water], 30 min)", "[chicken |> cut(dice, 20 mm), water] |> simmer(30 min)"]: simmer([chicken |> cut(dice, 20 mm), water], 30 min) is written in call form; write [chicken |> cut(dice, 20 mm), water] |> simmer(30 min)
--> dinner.ozen:8
 |   let stew = simmer([chicken |> cut(dice, 20 mm), water], 30 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=3
```

A food with allergen kinds, whether from `Allergen<k>` among its parents, a trait's parents, a
part or what it contains, leaves the std's dirt `allergen` once for each kind (`allergen(wheat)`)
wherever an action's `leaves: x on T` names it; its `leaves:` does not write it. The std's rule
`afterAllergen` (`@fixed`) washes the unit before a step of the food of a diner allergic to that
kind. `Naan` carries wheat and milk, and the second diner is allergic to wheat, so the board and
the knife are washed before the slaw is cut:

<!-- file: naan.ozen -->
```ozen
recipe naanStrips {
  ingredients {
    naan: 1 pcs
  }
  let crisp = naan |> cut(slice, 20 mm) |> fry(5 min)
}

recipe slaw {
  ingredients {
    cabbage: 0.25 pcs
  }
  let shredded = cabbage |> wash |> cut(julienne, 2 mm)
}

menu lunch(people: 2) {
  let side = choose perPerson from { make naanStrips, make slaw }
}

options wheatFree {
  diners: [
    Diner { picks: [naanStrips] },
    Diner { picks: [slaw], allergies: [wheat] }
  ]
}

kitchen home {
  places {
    stove: IHStove
  }
  tools {
    board: CuttingBoard
    knife: Knife
    pan: FryingPan
  }
}
```

<!-- run: ozen debug schedule --entry lunch -k home --options wheatFree naan.ozen -->
```text
schedule lunch level=2 cooks=1
  0..180 (60) %2 cut by cook1 [counter#1, board#1, knife#1]
  180..360 (240) %5 wash by cook1 [sink#1]
  180..360 (240) preheat pan#1 to medium unattended [pan#1, stove#1]
  360..660 (660) %3 fry by cook1 [stove#1, pan#1]
  660..780 (720) wash board#1 after allergen(wheat) by cook1 [sink#1, board#1]
  780..840 (810) wash knife#1 after allergen(wheat) by cook1 [sink#1, knife#1]
  840..1020 (900) %6 cut by cook1 [counter#1, board#1, knife#1]
  total 1020
info ASM007 provisionalValue naan.ozen:5:15-5:40 args=["cut"]: The time to cut is a provisional value
--> naan.ozen:5
 |   let crisp = naan |> cut(slice, 20 mm) |> fry(5 min)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue naan.ozen:12:18-12:33 args=["wash"]: The time to wash is a provisional value
--> naan.ozen:12
 |   let shredded = cabbage |> wash |> cut(julienne, 2 mm)
 |                  ^~~~~~~~~~~~~~~
info SCH006 washInserted naan.ozen:12:18-12:56 args=["board#1", "allergen(wheat)"]: A wash of board#1 was inserted (dirt: allergen(wheat))
--> naan.ozen:12
 |   let shredded = cabbage |> wash |> cut(julienne, 2 mm)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH006 washInserted naan.ozen:12:18-12:56 args=["knife#1", "allergen(wheat)"]: A wash of knife#1 was inserted (dirt: allergen(wheat))
--> naan.ozen:12
 |   let shredded = cabbage |> wash |> cut(julienne, 2 mm)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM002 noPlating naan.ozen:15:6-15:11 args=["lunch"]: lunch has no plating, so it is scheduled only up to cooking
--> naan.ozen:15
 | menu lunch(people: 2) {
 |      ^~~~~
result ok errors=0 warnings=0 infos=5
```

Of two steps with equally long paths that share a unit, the one whose dirt would make the
other wait for a cleaning goes second. The onion is written first, but its cut leaves `odor`,
which needs a rinse before a food eaten raw, so the carrot is cut first and nothing is washed:

<!-- file: raw.ozen -->
```ozen
recipe salad(servings: 2) {
  ingredients {
    onion: 1 pcs
    carrot: 1 pcs
  }
  let salad = mix([onion |> peel |> cut(slice), carrot |> peel |> cut(julienne, 2 mm)])
}

kitchen home {
  places {
    stove: IHStove
  }
  tools {
    board: CuttingBoard
    knife: Knife
    pot: Pot
    mixing: MixingBowl
  }
  tableware {
    bowl: Bowl
    platter: Platter
  }
}
```

<!-- run: ozen debug schedule -k home raw.ozen -->
```text
schedule salad level=2 cooks=1
  0..120 (60) %2 peel by cook1 [counter#1]
  120..240 (180) %5 peel by cook1 [counter#1]
  240..420 (300) %6 cut by cook1 [counter#1, board#1, knife#1]
  420..600 (480) %3 cut by cook1 [counter#1, board#1, knife#1]
  600..600 (600) %7 combine unattended
  600..720 (630) %8 mix by cook1 [mixing#1]
  total 720
info ASM013 callForm raw.ozen:6:15-6:88 args=["mix([onion |> peel |> cut(slice), carrot |> peel |> cut(julienne, 2 mm)])", "[onion |> peel |> cut(slice), carrot |> peel |> cut(julienne, 2 mm)] |> mix"]: mix([onion |> peel |> cut(slice), carrot |> peel |> cut(julienne, 2 mm)]) is written in call form; write [onion |> peel |> cut(slice), carrot |> peel |> cut(julienne, 2 mm)] |> mix
--> raw.ozen:6
 |   let salad = mix([onion |> peel |> cut(slice), carrot |> peel |> cut(julienne, 2 mm)])
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=1
```

A `uses` of `K<heated: T>` preheats the unit: an unattended `preheat` line, as long as the
kind's `preheatTime`, ends when the step starts, and from then on the unit, and the burner
under a pan or a pot, are kept for the step. A unit heated to `T` or above already is not
preheated again. For a `FryingPan`, `T` is a `Heat`; a unit whose `maxTemp` is below `T` is
`requiresUnmet` (KIT002). Like the washing, the preheating is not in the IR.

The result of a step that uses a holding tool (`Pot`, `FryingPan`, `MixingBowl`, `Blender`)
stays in that unit, also through a step that uses no such tool, such as `season`. The next step
that uses the same kind of tool continues there, with no washing, no preheating and no other
step in between; `@newVessel` and `@sameVessel` change this ([Annotations](#annotations)).
A step that takes a list continues in the unit that holds the first food of the list. Here
the carrots come first in the list of the stew, so the stew goes on in `pot#2`, where they
simmered:

<!-- file: stew.ozen -->
```ozen
recipe stew(servings: 2) {
  ingredients {
    potato: 2 pcs
    carrot: 1 pcs
    water: 500 ml
    dashi: 300 ml
  }
  let potatoes = simmer([water, potato |> peel], 20 min)
  let carrots = simmer([dashi, carrot |> peel], 10 min)
  let stew = simmer([carrots, potatoes], 5 min)
}

kitchen home {
  places {
    stove: IHStove { burners: 2 }
  }
  tools {
    pot: Pot { count: 2 }
  }
}
```

<!-- run: ozen debug schedule -k home --estimates off stew.ozen -->
```text
schedule stew level=2 cooks=1
  0..120 (60) %2 peel by cook1 [counter#1]
  120..120 (120) %4 combine unattended
  120..1320 (1320) %5 simmer unattended [stove#1, pot#1]
  120..240 (180) %7 peel by cook1 [counter#1]
  240..240 (240) %9 combine unattended
  240..840 (840) %10 simmer unattended [stove#2, pot#2]
  1320..1320 (1320) %11 combine unattended
  1320..1620 (1620) %12 simmer unattended [stove#1, pot#2]
  total 1620
info ASM013 callForm stew.ozen:8:18-8:57 args=["simmer([water, potato |> peel], 20 min)", "[water, potato |> peel] |> simmer(20 min)"]: simmer([water, potato |> peel], 20 min) is written in call form; write [water, potato |> peel] |> simmer(20 min)
--> stew.ozen:8
 |   let potatoes = simmer([water, potato |> peel], 20 min)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm stew.ozen:9:17-9:56 args=["simmer([dashi, carrot |> peel], 10 min)", "[dashi, carrot |> peel] |> simmer(10 min)"]: simmer([dashi, carrot |> peel], 10 min) is written in call form; write [dashi, carrot |> peel] |> simmer(10 min)
--> stew.ozen:9
 |   let carrots = simmer([dashi, carrot |> peel], 10 min)
 |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm stew.ozen:10:14-10:48 args=["simmer([carrots, potatoes], 5 min)", "[carrots, potatoes] |> simmer(5 min)"]: simmer([carrots, potatoes], 5 min) is written in call form; write [carrots, potatoes] |> simmer(5 min)
--> stew.ozen:10
 |   let stew = simmer([carrots, potatoes], 5 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=3
```

Two cuts of one ingredient in the same style and size, made straight from the ingredient
list, are one step of the schedule (`%2+%5`).

The kitchen and the cooks change only the schedule: the IR is the same with or without them,
but where a recipe reads `kitchen` ([Conditions and repeats](#conditions-and-repeats)).

### Capacities

A `capacity` written on an entry is compared with the food it holds. The volume of a food is
the sum of the volumes of its leaves, each from its amount (a count through `unitWeight`) and
its `density`; the volume of a food that absorbed another is the two volumes summed, and
`volume(x)` of [Built-in functions](#built-in-functions) reads the same sum.

- A tableware entry holds one serving: the check divides the food plated `perPerson` on it by
  the recipe's servings, or in a menu by its `people`, and compares a `shared` plate whole; a
  serving above the `capacity` is `vesselOverflow` (SCH001), a warning. With `on A or B`, each
  vessel the plate is given is compared.
- A pot, a container, a frying pan and a rice cooker hold the whole food of the step that uses
  them, so their verdict follows the servings. A frying pan's `capacity` is a mass, and a rice
  cooker's compares the rice alone, not its water. Among the units that can take a step, the
  schedule prefers one whose `capacity` holds the food; when the unit chosen does not hold it,
  the step is `equipmentOverflow` (SCH013), a warning.
- An entry that writes no `capacity` is not compared.

<!-- file: soup.ozen -->
```ozen
recipe soup(servings: 4) {
  ingredients {
    dashi: 400 ml per serving
  }
  let soup = simmer(dashi, 10 min)
  serve main {
    plate perPerson on SoupBowl { soup }
  }
}

kitchen home {
  places {
    stove: IHStove { burners: 2 }
  }
  tools {
    pot: Pot { capacity: 1 L }
  }
  tableware {
    bowl: SoupBowl { count: 4, capacity: 300 ml }
  }
}
```

<!-- run: ozen check -k home soup.ozen -->
```text
info ASM013 callForm soup.ozen:5:14-5:35 args=["simmer(dashi, 10 min)", "dashi |> simmer(10 min)"]: simmer(dashi, 10 min) is written in call form; write dashi |> simmer(10 min)
--> soup.ozen:5
 |   let soup = simmer(dashi, 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged soup.ozen:5:14-5:35 args=["simmer", "Dashi", "done"]: simmer is not checked against the estimates for Dashi at done, for which they have no heating data; check that it is cooked through
--> soup.ozen:5
 |   let soup = simmer(dashi, 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~
warning SCH013 equipmentOverflow soup.ozen:5:14-5:35 args=["Pot", "1600 ml", "1000 ml"]: The food does not fit in the Pot (1600 ml for 1000 ml); use a larger one or cook it in batches
--> soup.ozen:5
 |   let soup = simmer(dashi, 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~
warning SCH001 vesselOverflow soup.ozen:7:35-7:39 args=["SoupBowl", "400 ml", "300 ml"]: It does not fit in SoupBowl (400 ml for 300 ml)
--> soup.ozen:7
 |     plate perPerson on SoupBowl { soup }
 |                                   ^~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=2 infos=2
```

<!-- run: ozen check -k home -s 2 soup.ozen -->
```text
info ASM013 callForm soup.ozen:5:14-5:35 args=["simmer(dashi, 10 min)", "dashi |> simmer(10 min)"]: simmer(dashi, 10 min) is written in call form; write dashi |> simmer(10 min)
--> soup.ozen:5
 |   let soup = simmer(dashi, 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged soup.ozen:5:14-5:35 args=["simmer", "Dashi", "done"]: simmer is not checked against the estimates for Dashi at done, for which they have no heating data; check that it is cooked through
--> soup.ozen:5
 |   let soup = simmer(dashi, 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~
warning SCH001 vesselOverflow soup.ozen:7:35-7:39 args=["SoupBowl", "400 ml", "300 ml"]: It does not fit in SoupBowl (400 ml for 300 ml)
--> soup.ozen:7
 |     plate perPerson on SoupBowl { soup }
 |                                   ^~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=1 infos=2
```

Two servings fit the pot, and one serving is still too much for the bowl. A leaf whose volume
is unknown, such as tofu, which has no `density` in `std`, is `volumeUnknown` (ASM011), an info
that names the leaf and the entry. The sum of the other leaves is then the least the food can
be: above the `capacity` the overflow is certain, at its warning; not above it the overflow is
possible, an info that `--strict` raises to a warning. A condition on `volume(x)` in `uses` is
judged the same way, and one the known sum cannot decide is `requiresUnmet` (KIT002) as an
info, a warning with `--strict`.

## Options and diners

An `options` block gives today's conditions. `--options NAME` selects one block, `local` or
not, found as `-k NAME` finds a kitchen ([Kitchens and schedules](#kitchens-and-schedules));
another block changes nothing.

<!-- file: tea.ozen -->
```ozen
recipe greenTea(servings: 2) {
  ingredients {
    water: 150 ml per serving
  }
  let hot = water |> boilWater
}

options today {
  servings: 4
  cooks: 2
  serveAt: 3600 s
  deny: [unended]
}
```

<!-- run: ozen debug schedule --options today tea.ozen -->
```text
schedule greenTea level=1 cooks=2
  3000..3600 (3300) %2 boilWater unattended
  total 3600
result ok errors=0 warnings=0 infos=0
```

Its fields are the fields of `type Options` in `std`:

| Field | Meaning | Flag that replaces it |
| --- | --- | --- |
| `servings` | the number of people, in place of the entry's `servings` or `people` | `-s` |
| `cooks` | the number of cooks | `-c` |
| `cleanup` | when to wash up: `none`, `beforeMeal`, `afterMeal` (needs a kitchen) | `--cleanup` |
| `serveAt` | the time to serve; the schedule ends there | `-t` |
| `prefer` | what the schedule favours: `fewerWashes`, `lessWaiting`, `fewerTools`, `steadyPace` | `--prefer` |
| `diners` | the list of diners, each a `Diner { picks, allergies }` | |
| `strict` | `on` does two things: it turns the diagnostic group `strict` (vague amounts) into errors, and it raises a `possible` info, a check that may fail, to a warning | `--strict` |
| `estimates` | `off` turns the estimates off: no `EST` diagnostic and no `ASM010`, and a step whose time only they give has none ([estimates.md](estimates.md#turning-them-off)) | `--estimates` |
| `allow`, `warn`, `deny` | lists of diagnostic names whose severity to change, written as names: `allow: [vagueAmount]` | `--allow`, `--warn`, `--deny` |
| `longWait` | the time a finished food may wait for its plate before the schedule reports `SCH008`; `30 min` by default | |

`options NAME : TYPE { ... }` is a block of one's own type, which must be `Options` or extend
it (`type`, TYP015, otherwise): its fields are those of `TYPE`, and the checks of `TYPE` run on
it ([Definitions](#definitions), `type`). `options NAME { ... }` is of the type `Options`.
Only `diners` is read for the diners' allergies, so a field of a type that extends `Options`
whose type holds a diner (`Diner`, a list or an optional of it, a type that extends `Diner`, or
a type with such a field) and whose name is not `diners`, such as a misspelt
`diner: [Diner] = [...]`, is `dinersUnread` (SAF009), a fixed error at the field, wherever an
options block uses the type or not.

`serveAt` is a time from the start, such as `60 min`, and the schedule is planned back from it
([Planning the schedule](#planning-the-schedule)). `prefer` chooses only among plans that end at
the same time, its values in the order given: `fewerWashes` counts the washes, rinses and soaks
inserted, `lessWaiting` the time a cook is idle between their first and last step, `fewerTools`
the tool units used, and `steadyPace` the time two or more steps run at once. `cleanup: none`
inserts only the washing the steps need; `beforeMeal` also washes the tools and wipes the
places used before a serving, which waits for them, and leaves the tableware; `afterMeal`
cleans everything after the last serving, the tableware included. A field the type does not
have is `unknownArgument` (NAM013), and a name in two of `allow`, `warn` and `deny` is
`duplicateArgument` (NAM014). A value is checked against the type of its field, as the fields
of a kitchen are: a value of another dimension is `dimension` (TYP001), one outside the field's
range `rangeViolation` (TYP012), and a name its enum does not have `axisValue` (TYP013):

<!-- file: home.ozen -->
```ozen
recipe tea(servings: 2) {
  ingredients {
    water: 150 ml per serving
  }
  let hot = water |> boilWater
}

kitchen home {
  places {
    stove: IHStove
  }
  tools {
    pot: Pot
    cooker: RiceCooker { capacity: 500 }
  }
  tableware {
    glass: Glass { count: -1 }
  }
}

options today {
  cooks: 0
  cleanup: afterDinner
  serveAt: 2 kg
}
```

<!-- run: ozen check -k home --options today home.ozen -->
```text
error TYP001 dimension home.ozen:14:36-14:39 args=["Dimensionless", "Volume"]: The dimensions differ (Dimensionless and Volume)
--> home.ozen:14
 |     cooker: RiceCooker { capacity: 500 }
 |                                    ^~~
error TYP012 rangeViolation home.ozen:17:27-17:29 args=["count", "-1", "0.."]: The value -1 of count is outside 0..
--> home.ozen:17
 |     glass: Glass { count: -1 }
 |                           ^~
error TYP012 rangeViolation home.ozen:22:10-22:11 args=["cooks", "0", "1.."]: The value 0 of cooks is outside 1..
--> home.ozen:22
 |   cooks: 0
 |          ^
error TYP013 axisValue home.ozen:23:12-23:23 args=["Cleanup", "afterDinner"]: Cleanup has no value afterDinner
--> home.ozen:23
 |   cleanup: afterDinner
 |            ^~~~~~~~~~~
error TYP001 dimension home.ozen:24:12-24:16 args=["Mass", "Time"]: The dimensions differ (Mass and Time)
--> home.ozen:24
 |   serveAt: 2 kg
 |            ^~~~
result error errors=5 warnings=0 infos=0
```

A field of the block does not set a recipe parameter of the same name. The one link is
`servings`, which replaces the number of people. Here `cooks: 1` leaves the recipe's `cooks` at
3, so the potatoes are fried twice, and `servings: 4` makes 4 of them:

<!-- file: fries.ozen -->
```ozen
recipe fries(servings: 2, cooks: 3) {
  ingredients {
    potato: 1 pcs per serving
  }
  let fried = potato |> wash |> peel |> fry(5 min)
  if cooks > 2 {
    let crisp = fry(fried, 5 min)
  } else {
    discard(fried)
  }
}

options today {
  servings: 4
  cooks: 1
}
```

<!-- run: ozen debug ir --options today fries.ozen -->
```text
ir fries
  %1 = in potato : Potato<surface has soil> 4 pcs
  %2 = op wash %1 : Potato<surface has soil> -> Potato<surface has wet> 4 pcs [hands, Washing; 60..180 s]
  %3 = op peel %2 : Potato<surface has wet> -> Potato<skin: removed, surface has wet> 4 pcs [hands, WorkSurface; 60..120 s]
  %4 = op fry %3 time=300 s heat=medium : Potato<skin: removed, surface has wet> -> Potato<doneness: done, browning: light, skin: removed, surface has wet, temp: hot> 4 pcs [hands, HeatSource<stovetop>, FryingPan<heated: heat>; 300 s]
  %5 = op fry %4 time=300 s heat=medium : Potato<doneness: done, browning: light, skin: removed, surface has wet, temp: hot> -> Potato<doneness: done, browning: light, skin: removed, surface has wet, temp: hot> 4 pcs [hands, HeatSource<stovetop>, FryingPan<heated: heat>; 300 s]
info EST016 heatingNotJudged fries.ozen:5:15-5:51 args=["fry", "Potato", "done"]: fry is not checked against the estimates for Potato at done, for which they have no heating data; check that it is cooked through
--> fries.ozen:5
 |   let fried = potato |> wash |> peel |> fry(5 min)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm fries.ozen:7:17-7:34 args=["fry(fried, 5 min)", "fried |> fry(5 min)"]: fry(fried, 5 min) is written in call form; write fried |> fry(5 min)
--> fries.ozen:7
 |     let crisp = fry(fried, 5 min)
 |                 ^~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=2
```

A flag replaces the same field of the block. A severity is decided in this order, later
wins: its default, the block, the flags, the innermost annotation in the code. A name in
`allow`, `warn` or `deny` that is no diagnostic, category or group, a retired name
([diagnostics.md](diagnostics.md#retired-codes)) included, is `unknownDiagnostic` (NAM017) at the name, also
in a block that `--options` does not select. An options
block or a condition flag makes the level 1 when there is no kitchen.

`--strict` is not the same as `--deny strict`. `deny: [strict]`, `--deny strict` and
`@deny(strict)` name the group, so they only turn `vagueAmount` (TYP003) into an error; a
`possible` info stays an info. Here the salt of `mild` may fall outside its range, and
`pickle` has a vague amount:

<!-- file: soup.ozen -->
```ozen
dish OnionSoup {
  concentration { Salt: 0.5..1.2 % }
}

recipe mild -> OnionSoup {
  ingredients {
    onion: 1 pcs
    water: 400 ml
    salt: 3 g
  }
  let soup = simmer([onion |> peel |> cut(slice), water, salt], 10 min)
}

recipe pickle {
  ingredients {
    cucumber: 1 pcs
    salt: [any amount]
  }
  let salted = mix([cucumber |> wash |> cut(slice), salt])
}
```

<!-- run: ozen check --deny strict soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:5:8-5:12 args=["900 s"]: The critical path is 900 s
--> soup.ozen:5
 | recipe mild -> OnionSoup {
 |        ^~~~
info TYP041 concentrationMismatch soup.ozen:5:16-5:25 args=["mild", "Salt", "0.5..1.2 %", "0.459..0.544 %", "possible"]: In mild, the share of Salt by mass is 0.459..0.544 %, which may fall outside the dish's 0.5..1.2 %; narrow the amounts, or widen the range
--> soup.ozen:5
 | recipe mild -> OnionSoup {
 |                ^~~~~~~~~
info ASM013 callForm soup.ozen:11:14-11:72 args=["simmer([onion |> peel |> cut(slice), water, salt], 10 min)", "[onion |> peel |> cut(slice), water, salt] |> simmer(10 min)"]: simmer([onion |> peel |> cut(slice), water, salt], 10 min) is written in call form; write [onion |> peel |> cut(slice), water, salt] |> simmer(10 min)
--> soup.ozen:11
 |   let soup = simmer([onion |> peel |> cut(slice), water, salt], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath soup.ozen:14:8-14:14 args=["480 s"]: The critical path is 480 s
--> soup.ozen:14
 | recipe pickle {
 |        ^~~~~~
error TYP003 vagueAmount soup.ozen:17:11-17:23 args=["salt"]: The amount of salt is vague
--> soup.ozen:17
 |     salt: [any amount]
 |           ^~~~~~~~~~~~
info ASM013 callForm soup.ozen:19:16-19:59 args=["mix([cucumber |> wash |> cut(slice), salt])", "[cucumber |> wash |> cut(slice), salt] |> mix"]: mix([cucumber |> wash |> cut(slice), salt]) is written in call form; write [cucumber |> wash |> cut(slice), salt] |> mix
--> soup.ozen:19
 |   let salted = mix([cucumber |> wash |> cut(slice), salt])
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=5
```

`--strict` (or `strict: on`) also raises the `possible` `TYP041` to a warning:

<!-- run: ozen check --strict soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:5:8-5:12 args=["900 s"]: The critical path is 900 s
--> soup.ozen:5
 | recipe mild -> OnionSoup {
 |        ^~~~
warning TYP041 concentrationMismatch soup.ozen:5:16-5:25 args=["mild", "Salt", "0.5..1.2 %", "0.459..0.544 %", "possible"]: In mild, the share of Salt by mass is 0.459..0.544 %, which may fall outside the dish's 0.5..1.2 %; narrow the amounts, or widen the range
--> soup.ozen:5
 | recipe mild -> OnionSoup {
 |                ^~~~~~~~~
info ASM013 callForm soup.ozen:11:14-11:72 args=["simmer([onion |> peel |> cut(slice), water, salt], 10 min)", "[onion |> peel |> cut(slice), water, salt] |> simmer(10 min)"]: simmer([onion |> peel |> cut(slice), water, salt], 10 min) is written in call form; write [onion |> peel |> cut(slice), water, salt] |> simmer(10 min)
--> soup.ozen:11
 |   let soup = simmer([onion |> peel |> cut(slice), water, salt], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath soup.ozen:14:8-14:14 args=["480 s"]: The critical path is 480 s
--> soup.ozen:14
 | recipe pickle {
 |        ^~~~~~
error TYP003 vagueAmount soup.ozen:17:11-17:23 args=["salt"]: The amount of salt is vague
--> soup.ozen:17
 |     salt: [any amount]
 |           ^~~~~~~~~~~~
info ASM013 callForm soup.ozen:19:16-19:59 args=["mix([cucumber |> wash |> cut(slice), salt])", "[cucumber |> wash |> cut(slice), salt] |> mix"]: mix([cucumber |> wash |> cut(slice), salt]) is written in call form; write [cucumber |> wash |> cut(slice), salt] |> mix
--> soup.ozen:19
 |   let salted = mix([cucumber |> wash |> cut(slice), salt])
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=1 infos=4
```

`diners` lists the people at the table. Its length must be the number of people
(`peopleCount` otherwise). Each `Diner` has `picks`, the names it chooses, and `allergies`,
the allergens it must not get. Every `plate` is checked against the allergies of the diners
who get it. A pick names a recipe or a bought food (an ingredient or an alias); a name of
another kind, such as a menu, a vessel, a trait or a dish, is `axisValue` (TYP013), and an
undefined name `undefined`.

`choose perPerson from { ... }` offers alternatives: `make r` is named by the recipe `r`,
and `buy X amount` by the type `X`. Each diner's `picks` must name exactly one alternative
of each `choose` (`pickUnmatched` otherwise). A `make` alternative is made for the diners
who picked it, and a `plate perPerson` plates each diner's own alternative. Without
`diners`, the people are split evenly and the info `evenChoice` says so.

<!-- file: lunch.ozen -->
```ozen
recipe plainRice(servings: 1) {
  ingredients {
    rice: 150 g per serving
  }
  let cooked = rice |> wash |> simmer(20 min)
}

menu lunch(people: 3) {
  let staple = choose perPerson from { make plainRice, buy Naan 2 pcs }
  serve main {
    plate perPerson on FlatPlate { staple }
  }
}

options today {
  diners: [
    Diner { picks: [Naan] },
    Diner { picks: [plainRice], allergies: [wheat] },
    Diner { picks: [Naan], allergies: [milk] }
  ]
}
```

<!-- run: ozen check --entry lunch --options today lunch.ozen -->
```text
info ASM007 provisionalValue lunch.ozen:5:16-5:28 args=["wash"]: The time to wash is a provisional value
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~
info EST016 heatingNotJudged lunch.ozen:5:16-5:46 args=["simmer", "Rice", "done"]: simmer is not checked against the estimates for Rice at done, for which they have no heating data; check that it is cooked through
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM004 unlimitedEquipment lunch.ozen:8:6-8:11: Without a kitchen, equipment and cooks were treated as unlimited
--> lunch.ozen:8
 | menu lunch(people: 3) {
 |      ^~~~~
error SAF004 allergen lunch.ozen:9:16-9:72 args=["milk", "buy Naan 2 pcs"]: milk may get mixed in
--> lunch.ozen:9
 |   let staple = choose perPerson from { make plainRice, buy Naan 2 pcs }
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue lunch.ozen:11:5-11:44 args=["plate"]: The time to plate is a provisional value
--> lunch.ozen:11
 |     plate perPerson on FlatPlate { staple }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result error errors=1 warnings=0 infos=4
```

Naan has milk in it. When the third diner picks the rice instead, the rice is made for two
and the plate holds each diner's choice:

<!-- file: lunch.ozen -->
```ozen
recipe plainRice(servings: 1) {
  ingredients {
    rice: 150 g per serving
  }
  let cooked = rice |> wash |> simmer(20 min)
}

menu lunch(people: 3) {
  let staple = choose perPerson from { make plainRice, buy Naan 2 pcs }
  serve main {
    plate perPerson on FlatPlate { staple }
  }
}

options today {
  diners: [
    Diner { picks: [Naan] },
    Diner { picks: [plainRice], allergies: [wheat] },
    Diner { picks: [plainRice], allergies: [milk] }
  ]
}
```

<!-- run: ozen debug ir --entry lunch --options today lunch.ozen -->
```text
ir lunch
  %1 = in rice : Rice 300 g
  %2 = op wash %1 : Rice -> Rice<surface has wet> 300 g [hands, Washing; 60..180 s]
  %3 = op simmer %2 time=1200 s heat=low lid=none : Rice<surface has wet> -> Rice<doneness: done, surface has wet, temp: hot> 300 g [HeatSource<stovetop>, Pot; 1200 s; unattended]
  %4 = buy Naan : Naan 2 pcs
  wave 1
  %5 = plate perPerson choice { %3 dish=plainRice: 2, %4: 1 } on FlatPlate [hands, Vessel; 18..60 s]
info ASM007 provisionalValue lunch.ozen:5:16-5:28 args=["wash"]: The time to wash is a provisional value
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~
info EST016 heatingNotJudged lunch.ozen:5:16-5:46 args=["simmer", "Rice", "done"]: simmer is not checked against the estimates for Rice at done, for which they have no heating data; check that it is cooked through
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM004 unlimitedEquipment lunch.ozen:8:6-8:11: Without a kitchen, equipment and cooks were treated as unlimited
--> lunch.ozen:8
 | menu lunch(people: 3) {
 |      ^~~~~
info ASM007 provisionalValue lunch.ozen:11:5-11:44 args=["plate"]: The time to plate is a provisional value
--> lunch.ozen:11
 |     plate perPerson on FlatPlate { staple }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=4
```

A `make r(servings: k)` alternative must have `k` equal to the number of diners who picked
it (`peopleCount` otherwise). A choice can only be plated with `plate perPerson`: given to a
step, to `assemble` or to `plate shared`, it is `type` (TYP015).

An alternative that no diner picks is not made and is not in the IR, but its recipe is still
checked. Here both diners pick the rice, and the vague salt of the salad is still reported:

<!-- file: lunch.ozen -->
```ozen
recipe plainRice(servings: 1) {
  ingredients {
    rice: 150 g per serving
  }
  let cooked = rice |> wash |> simmer(20 min)
}

recipe greenSalad(servings: 1) {
  ingredients {
    lettuce: 50 g per serving
    salt: [any amount]
  }
  let dressed = mix([lettuce |> tear, salt])
}

menu lunch(people: 2) {
  let side = choose perPerson from { make plainRice, make greenSalad }
  serve main {
    plate perPerson on FlatPlate { side }
  }
}

options today {
  diners: [
    Diner { picks: [plainRice] },
    Diner { picks: [plainRice] }
  ]
}
```

<!-- run: ozen debug ir --entry lunch --options today lunch.ozen -->
```text
ir lunch
  %1 = in rice : Rice 300 g
  %2 = op wash %1 : Rice -> Rice<surface has wet> 300 g [hands, Washing; 60..180 s]
  %3 = op simmer %2 time=1200 s heat=low lid=none : Rice<surface has wet> -> Rice<doneness: done, surface has wet, temp: hot> 300 g [HeatSource<stovetop>, Pot; 1200 s; unattended]
  wave 1
  %4 = plate perPerson choice { %3 dish=plainRice: 2 } on FlatPlate [hands, Vessel; 18..60 s]
info ASM007 provisionalValue lunch.ozen:5:16-5:28 args=["wash"]: The time to wash is a provisional value
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~
info EST016 heatingNotJudged lunch.ozen:5:16-5:46 args=["simmer", "Rice", "done"]: simmer is not checked against the estimates for Rice at done, for which they have no heating data; check that it is cooked through
--> lunch.ozen:5
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
warning TYP003 vagueAmount lunch.ozen:11:11-11:23 args=["salt"]: The amount of salt is vague
--> lunch.ozen:11
 |     salt: [any amount]
 |           ^~~~~~~~~~~~
info ASM013 callForm lunch.ozen:13:17-13:45 args=["mix([lettuce |> tear, salt])", "[lettuce |> tear, salt] |> mix"]: mix([lettuce |> tear, salt]) is written in call form; write [lettuce |> tear, salt] |> mix
--> lunch.ozen:13
 |   let dressed = mix([lettuce |> tear, salt])
 |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM004 unlimitedEquipment lunch.ozen:16:6-16:11: Without a kitchen, equipment and cooks were treated as unlimited
--> lunch.ozen:16
 | menu lunch(people: 2) {
 |      ^~~~~
info ASM007 provisionalValue lunch.ozen:19:5-19:42 args=["plate"]: The time to plate is a provisional value
--> lunch.ozen:19
 |     plate perPerson on FlatPlate { side }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=1 infos=5
```

## Defining actions

An action is a step that recipes call. Its definition says what each parameter must be,
what the step changes, what it uses and how long it takes:

<!-- file: blanch.ozen -->
```ozen
action blanch(x: Food<Vegetable, shell != intact>, time: Time in 0 s<.. = 1 min) -> x<doneness: par> {
  uses HeatSource<stovetop>, Pot
  takes time @unattended
  leaves: x on Pot
  meta {
    tip: "cool in cold water"
  }
}

recipe greens(servings: 2) {
  ingredients {
    carrot: 1 pcs per serving
  }
  let pieces = carrot |> peel |> cut(rollCut)
  let soft = blanch(pieces, 2 min)
}
```

<!-- run: ozen debug ir blanch.ozen -->
```text
ir greens
  %1 = in carrot : Carrot<surface has soil> 2 pcs
  %2 = op peel %1 : Carrot<surface has soil> -> Carrot<skin: removed> 2 pcs [hands, WorkSurface; 60..120 s]
  %3 = op cut %2 style=rollCut size=3 mm : Carrot<skin: removed> -> Carrot<form: pieces(rollCut, 3 mm), skin: removed> 2 pcs [hands, WorkSurface, CuttingSurface, Knife; 60..180 s]
  %4 = op blanch %3 time=120 s : Carrot<form: pieces(rollCut, 3 mm), skin: removed> -> Carrot<doneness: par, form: pieces(rollCut, 3 mm), skin: removed> 2 pcs [HeatSource<stovetop>, Pot; 120 s; unattended]
info SCH009 criticalPath blanch.ozen:10:8-10:14 args=["420 s"]: The critical path is 420 s
--> blanch.ozen:10
 | recipe greens(servings: 2) {
 |        ^~~~~~
info ASM013 callForm blanch.ozen:15:14-15:35 args=["blanch(pieces, 2 min)", "pieces |> blanch(2 min)"]: blanch(pieces, 2 min) is written in call form; write pieces |> blanch(2 min)
--> blanch.ozen:15
 |   let soft = blanch(pieces, 2 min)
 |              ^~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged blanch.ozen:15:14-15:35 args=["blanch", "Carrot", "par"]: blanch is not checked against the estimates for Carrot at par, for which they have no heating data; check that it is cooked through
--> blanch.ozen:15
 |   let soft = blanch(pieces, 2 min)
 |              ^~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=3
```

**Parameters.** A parameter's type gives its sort:

- A food: `x: Food<...>` takes any ingredient, `x: Rice<...>` that ingredient or an alias
  of it, `x: Food?` a food that may be left out, and `xs: [Food]` a list, which only an
  action with `combine: true` takes (`effectForm` otherwise, since the step would drop the
  foods). Inside `<...>` are the states and traits the value must have: `axis: value`,
  `axis != value`, `axis >= value`, `axis has item`, `axis lacks item`, values with
  arguments ([Value arguments](#value-arguments)), alternatives joined with `|`, and trait
  names such as `Vegetable`. A mixture is checked ingredient by ingredient
  ([Steps and states](#steps-and-states)).
- A quantity: `time: Time`, with an optional range (`in 0 s<..`) and a default (`= 1 min`).
- A value of an enum: `heat: Heat = medium`.
- A piece of equipment: a trait or a kind alone, such as `t: Tool`.

The name of a parameter has no meaning of its own: `time` is a duration only because
`takes time` says so. A default is checked where it is written, as an argument is:
`heat: Heat = hgih` is `axisValue` (TYP013) and `wait: Time = 3 g` is `dimension` (TYP001).

**Output.** `-> x<effects>` names a food parameter: the result of the call is the value
passed for `x` with the effects applied. An effect is `axis: value`, `axis has item`,
`axis lacks item` or the name of a part, and its arguments may name parameters
(`form: pieces(style, size)`). How an effect changes an axis depends on the kind of the axis
([Steps and states](#steps-and-states)); a time argument does not change it, so
`fry(x, 10 s)` and `fry(x, 10 min)` give the same state. `-> x` returns the value with no
state changed. `-> (x<flesh>, x<skin>)` splits the value into its parts. An action without
`->`, such as `plate` or `discard`, gives no value. Alternatives joined with `|`, `contains` and
a trait are not effects, and each is `effectForm` (TYP028) in an output.

An output that names another type makes a new food in its initial state. Only an action with
`combine: true` or `structural: true` (`combine(xs: [Food]) -> Mixture`) or with two or more
food parameters (`mixBatter(x: Egg, y: Milk) -> Batter`) writes one; the new food keeps the
allergens of what went in, and is a hazard when something that went in was one. One food
does not become another: a cooked food is a state of it, written as an effect, and an alias
names that state (`cookRice` gives `x<doneness: done>`, which the alias
`CookedRice = Rice<doneness: done>` names). An action of one food whose output names another
type is `removedSyntax` ([Removed syntax](#removed-syntax)), and `<...>` after the new type
(`-> Mixture<form: blended>`) is `effectForm` (TYP028).

**Effects.** Every action declares an effect, of one or more of four kinds, which is read
from its declaration alone:

| Kind | Declared by |
| --- | --- |
| state | an output that changes an axis: `-> x<axis: value>`, `has`, `lacks` |
| in and out | `combine: true`, `joins: true`, an output of parts, or two or more food parameters |
| place | no output, or a `Vessel` in `uses`, as `plate` and `layer` |
| wait | `waits: true`: time passes and nothing else changes, as `rest` |

An action with none of them is `effectMissing` (TYP038) at its name; an action with `steps`
shows its effects through its steps. Two actions visible in one scope (`std`, the packages,
the imported modules and the file) that declare the same parameters (names, types and order),
output, `uses`, `leaves`, marks (`waits`, `joins`, `combine`, `structural`), `separates`, `absorbs` and variants are
`duplicateAction` (TYP039) at the later one, which names the earlier and gives its position
as a related span; two actions that no one module sees together, as the `local` actions of
two modules, are not compared. `takes` is not
compared: a time is data, so the action that differs only in its time takes it as a
parameter. An action that takes the name of another overrides it, which is `NAM006` and not a
duplicate. Whether an action changes a state also decides which ingredients of a mixture
its requirement checks ([Steps and states](#steps-and-states)).

<!-- file: stir.ozen -->
```ozen
action stir(x: Food<shell != intact>) -> x {
  uses hands, MixingBowl
  takes 1 min
  leaves: x on MixingBowl
}

action fold(x: Food<shell != intact>) -> x {
  uses hands, MixingBowl
  takes 1 min
  leaves: x on MixingBowl
  joins: true
}

action settle(x: Food) -> x {
  uses hands
  takes 5 min
  waits: true
}

recipe salad {
  ingredients {
    lettuce: 100 g
    tomato: 1 pcs
  }
  let bowl = fold([lettuce |> tear, tomato |> cut(dice)]) |> stir |> settle
}
```

<!-- run: ozen check stir.ozen -->
```text
error TYP038 effectMissing stir.ozen:1:8-1:12 args=["stir"]: stir declares no effect: its output changes no axis, it takes no two foods and joins none, it puts the food in no place, and it does not wait; write the state that its output changes, or waits: true
--> stir.ozen:1
 | action stir(x: Food<shell != intact>) -> x {
 |        ^~~~
error TYP039 duplicateAction stir.ozen:7:8-7:12 args=["fold", "mix"] via std/prelude.ozen:870:8-870:11: fold declares what mix declares: the same parameters, output, uses, leaves, marks and variants; call mix, or take the time as a parameter
--> stir.ozen:7
 | action fold(x: Food<shell != intact>) -> x {
 |        ^~~~
info SCH009 criticalPath stir.ozen:20:8-20:13 args=["600 s"]: The critical path is 600 s
--> stir.ozen:20
 | recipe salad {
 |        ^~~~~
info ASM013 callForm stir.ozen:25:14-25:58 args=["fold([lettuce |> tear, tomato |> cut(dice)])", "[lettuce |> tear, tomato |> cut(dice)] |> fold"]: fold([lettuce |> tear, tomato |> cut(dice)]) is written in call form; write [lettuce |> tear, tomato |> cut(dice)] |> fold
--> stir.ozen:25
 |   let bowl = fold([lettuce |> tear, tomato |> cut(dice)]) |> stir |> settle
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=2
```

`stir` changes nothing, and `fold` declares what `mix` of `std` declares; calling `mix` in
place of both fixes them.

**Body.** The fields of an action:

| Field | Meaning |
| --- | --- |
| `uses` | the equipment and hands the step needs: traits and kinds such as `hands`, `Pot`, `HeatSource<stovetop>` (a mode), `FryingPan<heated: heat>` (preheated); `K<...>` takes a mode that `K` declares (`undefined`, NAM001, otherwise) and no named argument but `heated` (`unknownArgument`, NAM013) |
| `takes` | the duration: a time, a range, a parameter, or an expression such as `time / 2`; it is evaluated for each call, and a quantity of another dimension is `dimension` (TYP001) |
| `leaves` | dirt left on equipment: `leaves: oil on FryingPan`, or `leaves: x on Pot` for the dirt that the ingredient itself leaves |
| `variant` | one way to do the step, with its own `uses`, `takes` and `leaves`; the scheduler picks one that the kitchen can do |
| `steps` | a body of steps on the parameters, which the action stands for |
| `combine` | `true` for an action that combines a list into one value, such as `combine`; a parameter `xs: [Food]` needs it |
| `structural` | `true` for an action that only regroups values and is not a step of its own |
| `waits` | `true` for an action whose effect is that time passes and nothing else changes, such as `rest` |
| `joins` | `true` for an action that is the step where the foods given to it become one, such as `mix`; in an action whose output names a food parameter, each other parameter of type `Food` or `Food?` (given) that `separates` and `absorbs` do not name is joined: the result is the mixture of the joined foods, in the order of the parameters, and then the subject after its effect, as `dissolve` puts the dissolved food into the food it dissolves into (the example below the table); an action with `steps`, `combine: true` or an output of parts joins nothing |
| `separates` | the food parameters whose foods the step drains off and discards, such as the water a food is boiled in: that food ends at the step and its amount is not part of the output; it names a food parameter other than the first (`effectForm`, TYP028, otherwise) |
| `absorbs` | the food parameters whose foods the subject takes in, such as the water of cooked rice: that food ends at the step, and the output keeps the subject's type and states with the two amounts summed by mass (`densityMissing`, TYP002, where their dimensions differ and a mass is unknown) and the two volumes summed; it names a food parameter other than the first (`effectForm`, TYP028, otherwise) |
| `meta` | free data; it must parse, and nothing in it is read |

A food that an action with `joins: true` joins keeps its states: the effect of the output, the written time,
`until:` and the wait read the subject alone, and the joined food is put in last. A joined food is used, as an argument is (`doubleUse` if it is
used again), and its hazards and allergens reach the result. `dissolve` takes the food that dissolves as its
subject and refuses a cut one, so writing the soup as the subject is `stateRequired` (TYP006):

<!-- file: soup.ozen -->
```ozen
dish Soup {
  food: Mixture<contains Tofu<doneness: done, form: pieces(dice, 15 mm)>, contains Miso<form: dissolved>>
}

recipe misoSoup -> Soup {
  ingredients {
    tofu: Tofu 150 g
    water: 600 ml
    miso: Miso 50 g
  }
  let simmered = simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)
  let soup = miso |> dissolve(into: simmered)
}

recipe reversed {
  ingredients {
    tofu: Tofu 150 g
    water: 600 ml
    miso: Miso 50 g
  }
  let simmered = simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)
  let soup = simmered |> dissolve(into: miso)
}
```

<!-- run: ozen check soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:5:8-5:16 args=["960 s"]: The critical path is 960 s
--> soup.ozen:5
 | recipe misoSoup -> Soup {
 |        ^~~~~~~~
info ASM013 callForm soup.ozen:11:18-11:79 args=["simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)", "[water |> boilWater, tofu |> cut(dice, 15 mm)] |> simmer(3 min)"]: simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min) is written in call form; write [water |> boilWater, tofu |> cut(dice, 15 mm)] |> simmer(3 min)
--> soup.ozen:11
 |   let simmered = simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged soup.ozen:11:18-11:79 args=["simmer", "Tofu", "done"]: simmer is not checked against the estimates for Tofu at done, for which they have no heating data; check that it is cooked through
--> soup.ozen:11
 |   let simmered = simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath soup.ozen:15:8-15:16 args=["960 s"]: The critical path is 960 s
--> soup.ozen:15
 | recipe reversed {
 |        ^~~~~~~~
info ASM013 callForm soup.ozen:21:18-21:79 args=["simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)", "[water |> boilWater, tofu |> cut(dice, 15 mm)] |> simmer(3 min)"]: simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min) is written in call form; write [water |> boilWater, tofu |> cut(dice, 15 mm)] |> simmer(3 min)
--> soup.ozen:21
 |   let simmered = simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged soup.ozen:21:18-21:79 args=["simmer", "Tofu", "done"]: simmer is not checked against the estimates for Tofu at done, for which they have no heating data; check that it is cooked through
--> soup.ozen:21
 |   let simmered = simmer([water |> boilWater, tofu |> cut(dice, 15 mm)], 3 min)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP006 stateRequired soup.ozen:22:14-22:22 args=["dissolve", "x", "simmered"]: simmered is not in the state that dissolve needs for x
--> soup.ozen:22
 |   let soup = simmered |> dissolve(into: miso)
 |              ^~~~~~~~
estimates version=0.6.0 sources=
result error errors=1 warnings=0 infos=6
```

The soup of `misoSoup` is `Mixture<contains Water<temp: boiling>, contains Tofu<doneness: done, form: pieces(dice,
15 mm)>, contains Miso<form: dissolved>>`: the tofu keeps its cut, so the dish's type holds it.

An action needs a `takes`, in itself or in each variant, unless it has `steps` or
`combine: true` (`durationMissing` otherwise); `clean` and `wipe` of `std` take their time
from the equipment. `@unattended` on the `takes` line, on a
variant or on the action says that the step needs no attention while it runs. `@source(NAME)`
on the `takes` line names where the duration comes from.

<!-- file: knead.ozen -->
```ozen
action knead(x: Food, minutes: Time) -> x<form: clumped> {
  uses hands, WorkSurface
}
```

<!-- run: ozen check knead.ozen -->
```text
error TYP032 durationMissing knead.ozen:1:8-1:13 args=["knead"]: knead has no duration; write it with takes (takes 5 min, or takes and the name of a parameter)
--> knead.ozen:1
 | action knead(x: Food, minutes: Time) -> x<form: clumped> {
 |        ^~~~~
result error errors=1 warnings=0 infos=0
```

The defaults, the output, `uses` and `takes` are checked where the action is written, also when
no recipe calls it:

<!-- file: ladle.ozen -->
```ozen
action ladle(x: Food, heat: Heat = hgih, wait: Time = 3 g) -> x<temp: hot> {
  uses hands, SoupBowl
  takes 1 min
}

action grill(x: Food) -> x<doneness: done | doneness: par> {
  uses HeatSource<grill>, Pot<size: 3>
  takes 1 min + 3 g
}

action glaze(x: Food) -> x<contains Sugar> { uses hands; takes 1 min }
action label(x: Food) -> x<Vegetable> { uses hands; takes 1 min }
action whisk(x: Egg, y: Milk) -> Mixture<form: blended> { uses hands; takes 1 min }
```

<!-- run: ozen check ladle.ozen -->
```text
error TYP013 axisValue ladle.ozen:1:36-1:40 args=["Heat", "hgih"]: Heat has no value hgih
--> ladle.ozen:1
 | action ladle(x: Food, heat: Heat = hgih, wait: Time = 3 g) -> x<temp: hot> {
 |                                    ^~~~
error TYP001 dimension ladle.ozen:1:55-1:58 args=["Mass", "Time"]: The dimensions differ (Mass and Time)
--> ladle.ozen:1
 | action ladle(x: Food, heat: Heat = hgih, wait: Time = 3 g) -> x<temp: hot> {
 |                                                       ^~~
error TYP029 declarationKind ladle.ozen:2:15-2:23 args=["SoupBowl", "trait, kind, hands", "vessel"]: SoupBowl (vessel) cannot be written here; this position takes: trait, kind, hands
--> ladle.ozen:2
 |   uses hands, SoupBowl
 |               ^~~~~~~~
info NAM006 localOverride ladle.ozen:6:1-9:2 args=["grill", "std.prelude"]: grill overrides the definition from std.prelude
--> ladle.ozen:6
 | action grill(x: Food) -> x<doneness: done | doneness: par> {
 | ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP028 effectForm ladle.ozen:6:27-6:59 args=["grill", "<doneness: done | doneness: par>"]: <doneness: done | doneness: par> cannot be written in grill; an output names a food parameter with effects (axis: value, axis has item, or a part), or an ingredient without arguments, a list of foods is a parameter of an action with combine: true, and separates and absorbs name a food parameter other than the first
--> ladle.ozen:6
 | action grill(x: Food) -> x<doneness: done | doneness: par> {
 |                           ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error NAM001 undefined ladle.ozen:7:19-7:24 args=["grill", "chill"]: grill is not defined; did you mean chill?
--> ladle.ozen:7
 |   uses HeatSource<grill>, Pot<size: 3>
 |                   ^~~~~
error NAM013 unknownArgument ladle.ozen:7:31-7:38 args=["Pot", "size"]: Pot has no argument named size
--> ladle.ozen:7
 |   uses HeatSource<grill>, Pot<size: 3>
 |                               ^~~~~~~
error TYP001 dimension ladle.ozen:8:17-8:20 args=["Time", "Mass"]: The dimensions differ (Time and Mass)
--> ladle.ozen:8
 |   takes 1 min + 3 g
 |                 ^~~
error TYP028 effectForm ladle.ozen:11:28-11:42 args=["glaze", "contains Sugar"]: contains Sugar cannot be written in glaze; an output names a food parameter with effects (axis: value, axis has item, or a part), or an ingredient without arguments, a list of foods is a parameter of an action with combine: true, and separates and absorbs name a food parameter other than the first
--> ladle.ozen:11
 | action glaze(x: Food) -> x<contains Sugar> { uses hands; takes 1 min }
 |                            ^~~~~~~~~~~~~~
error TYP028 effectForm ladle.ozen:12:28-12:37 args=["label", "Vegetable"]: Vegetable cannot be written in label; an output names a food parameter with effects (axis: value, axis has item, or a part), or an ingredient without arguments, a list of foods is a parameter of an action with combine: true, and separates and absorbs name a food parameter other than the first
--> ladle.ozen:12
 | action label(x: Food) -> x<Vegetable> { uses hands; takes 1 min }
 |                            ^~~~~~~~~
error TYP028 effectForm ladle.ozen:13:41-13:56 args=["whisk", "<form: blended>"]: <form: blended> cannot be written in whisk; an output names a food parameter with effects (axis: value, axis has item, or a part), or an ingredient without arguments, a list of foods is a parameter of an action with combine: true, and separates and absorbs name a food parameter other than the first
--> ladle.ozen:13
 | action whisk(x: Egg, y: Milk) -> Mixture<form: blended> { uses hands; takes 1 min }
 |                                         ^~~~~~~~~~~~~~~
result error errors=10 warnings=0 infos=1
```

`SoupBowl` is a vessel, which `uses` does not take ([Definitions](#definitions)).

Variants and steps:

<!-- file: steam.ozen -->
```ozen
action steam(x: Food, time: Time in 0 s<..) -> x<doneness: done> {
  variant pot {
    uses HeatSource<stovetop>, Pot
    takes time
  }
  variant microwave {
    uses HeatSource<microwave>, Container
    takes time / 2 @unattended
  }
}

action steamAndCool(x: Food<Vegetable>) -> x<doneness: done> {
  steps {
    x |> steam(10 min) |> chill(15 min)
  }
}

recipe potatoes(servings: 2) {
  ingredients {
    potato: 1 pcs per serving
  }
  let cooled = potato |> wash |> steamAndCool
}
```

<!-- run: ozen debug ir steam.ozen -->
```text
ir potatoes
  %1 = in potato : Potato<surface has soil> 2 pcs
  %2 = op wash %1 : Potato<surface has soil> -> Potato<surface has wet> 2 pcs [hands, Washing; 60..180 s]
  %3 = choose steam %2 time=600 s : Potato<surface has wet> -> Potato<doneness: done, surface has wet> 2 pcs { pot [HeatSource<stovetop>, Pot; 600 s] | microwave [HeatSource<microwave>, Container; 300 s; unattended] }
  %4 = op chill %3 time=900 s : Potato<doneness: done, surface has wet> -> Potato<doneness: done, surface has wet, temp: chilled> 2 pcs [Chilling; 900 s; unattended]
info NAM006 localOverride steam.ozen:1:1-10:2 args=["steam", "std.prelude"]: steam overrides the definition from std.prelude
--> steam.ozen:1
 | action steam(x: Food, time: Time in 0 s<..) -> x<doneness: done> {
 | ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged steam.ozen:14:5-14:23 args=["steam", "Potato", "done"]: steam is not checked against the estimates for Potato at done, for which they have no heating data; check that it is cooked through
--> steam.ozen:14
 |     x |> steam(10 min) |> chill(15 min)
 |     ^~~~~~~~~~~~~~~~~~
info SCH003 variantChosen steam.ozen:14:5-14:23 args=["steam", "microwave", "pot", "earlier"]: steam uses microwave (it finishes earlier than pot)
--> steam.ozen:14
 |     x |> steam(10 min) |> chill(15 min)
 |     ^~~~~~~~~~~~~~~~~~
info SCH009 criticalPath steam.ozen:18:8-18:16 args=["1380 s"]: The critical path is 1380 s
--> steam.ozen:18
 | recipe potatoes(servings: 2) {
 |        ^~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=4
```

The steps of an action are checked once, where they are written, against the types of its
parameters, so a diagnostic inside them names no call. A name bound inside the steps is not
visible to the caller, which sees only the output: when the result of the steps is not the
declared output, each call is `outputMismatch` (TYP019).

<!-- file: prep.ozen -->
```ozen
action prepOnion(x: Food<Peelable, form: whole>) -> x<form: pieces(dice, 3 mm)> {
  steps {
    let peeled = peel(x)
    let cubed = cut(peeled, dice)
  }
}

action prepSlices(x: Food<Peelable, form: whole>) -> x<form: pieces(slice)> {
  steps {
    x |> peel |> cut(dice)
  }
}

action prepAny(x: Food) -> x<form: pieces> {
  steps {
    x |> cut(dice)
  }
}

recipe onions {
  ingredients {
    a: Onion 1 pcs
    b: Onion 1 pcs
    c: Onion 1 pcs
    d: Onion 1 pcs
  }
  let diced = a |> prepOnion
  let sliced = b |> prepSlices
  let more = c |> prepSlices
  let any = d |> prepAny
  let bowl = mix([diced, sliced, more, any, peeled])
}
```

<!-- run: ozen check prep.ozen -->
```text
info ASM013 callForm prep.ozen:3:18-3:25 args=["peel(x)", "x |> peel"]: peel(x) is written in call form; write x |> peel
--> prep.ozen:3
 |     let peeled = peel(x)
 |                  ^~~~~~~
info ASM013 callForm prep.ozen:4:17-4:34 args=["cut(peeled, dice)", "peeled |> cut(dice)"]: cut(peeled, dice) is written in call form; write peeled |> cut(dice)
--> prep.ozen:4
 |     let cubed = cut(peeled, dice)
 |                 ^~~~~~~~~~~~~~~~~
error TYP006 stateRequired prep.ozen:16:5-16:6 args=["cut", "x", "x"]: x is not in the state that cut needs for x
--> prep.ozen:16
 |     x |> cut(dice)
 |     ^
info SCH009 criticalPath prep.ozen:20:8-20:14 args=["300 s"]: The critical path is 300 s
--> prep.ozen:20
 | recipe onions {
 |        ^~~~~~
error TYP019 outputMismatch prep.ozen:28:16-28:31 args=["prepSlices", "Onion<form: pieces(dice, 3 mm), skin: removed>"]: The output type of prepSlices differs from its result (Onion<form: pieces(dice, 3 mm), skin: removed>)
--> prep.ozen:28
 |   let sliced = b |> prepSlices
 |                ^~~~~~~~~~~~~~~
error TYP019 outputMismatch prep.ozen:29:14-29:29 args=["prepSlices", "Onion<form: pieces(dice, 3 mm), skin: removed>"]: The output type of prepSlices differs from its result (Onion<form: pieces(dice, 3 mm), skin: removed>)
--> prep.ozen:29
 |   let more = c |> prepSlices
 |              ^~~~~~~~~~~~~~~
info ASM013 callForm prep.ozen:31:14-31:53 args=["mix([diced, sliced, more, any, peeled])", "[diced, sliced, more, any, peeled] |> mix"]: mix([diced, sliced, more, any, peeled]) is written in call form; write [diced, sliced, more, any, peeled] |> mix
--> prep.ozen:31
 |   let bowl = mix([diced, sliced, more, any, peeled])
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error NAM001 undefined prep.ozen:31:45-31:51 args=["peeled", "Peeler"]: peeled is not defined; did you mean Peeler?
--> prep.ozen:31
 |   let bowl = mix([diced, sliced, more, any, peeled])
 |                                             ^~~~~~
result error errors=4 warnings=0 infos=4
```

`prepAny` cuts a food that may still have its skin, which is reported once in its steps and
not at its call.

`extend action NAME { variant ... }` adds variants to an action of another module, after the
action's own, in the order of the names of the modules that add them. Of the variants the
kitchen can do, the schedule takes the one that ends earliest at that point, and the one written
first on a tie; `variantChosen` (SCH003) names it and why. Without a kitchen, every variant
counts as one the kitchen can do. When the kitchen can do no variant of an action, the call is
`noVariant` (KIT001), which lists the variants in their order. Here the module `oven` adds its
variant before the module `steamer`, though `main` imports `steamer` first:

<!-- file: package.ozen -->
```ozen
package leftovers {
  version: "0.1.0"
}
```

<!-- file: steamer.ozen -->
```ozen
extend action warm {
  variant steamer {
    uses HeatSource<stovetop>, Pot
    takes 4 min
  }
}
```

<!-- file: oven.ozen -->
```ozen
extend action warm {
  variant oven {
    uses HeatSource<oven>
    takes 5 min @unattended
  }
}
```

<!-- file: main.ozen -->
```ozen
import steamer
import oven

recipe reheat {
  ingredients {
    rice: CookedRice 150 g
  }
  let hot = rice |> warm
}

kitchen bare {
  tools {
    pot: Pot
  }
}
```

<!-- run: ozen check -k bare -->
```text
error KIT001 noVariant main.ozen:8:13-8:25 args=["warm", "microwave, toaster, pan, oven, steamer"]: No way to do warm fits the kitchen (candidates: microwave, toaster, pan, oven, steamer)
--> main.ozen:8
 |   let hot = rice |> warm
 |             ^~~~~~~~~~~~
result error errors=1 warnings=0 infos=0
```

## Definitions

A library declares what recipes use: `dimension`, `unit`, `axis`, `enum`, `trait`,
`ingredient`, `kind`, `vessel`, `dirt`, `alias`, `rule`, `property`, `source`, `action`,
`type`, and `dish` ([Dishes](#dishes)). Each kind of declaration has a fixed list of fields;
another field, or a bare word in the body, is `unknownField`. `ozen debug fields` prints the
list with the type of each field. Every name in a definition must resolve, also in a definition that nothing uses,
and must name a declaration of a kind that its place takes: a vessel in `uses` is
`declarationKind` (TYP029).

A name has one definition in a module: a second one, also with other parameter types, is
`duplicateDefinition` (NAM004). There is no overloading; actions that apply to several foods
take a trait. A definition that takes the name of a definition of another module overrides it,
with the info `localOverride` (NAM006), but for the names that `reservedName` keeps (below).

<!-- file: taro.ozen -->
```ozen
ingredient Taro : Vegetable, Peelable {
  axes: doneness, form, surface, temp
  initial: { temp: room }
  leaves: soil
  props {
    unitWeight: 40..60 g/pcs
  }
  estimates {
    thickness: 30..50 mm
  }
  parts {
    flesh {
      traits: SkinEdible
      props { yield: 80..90 % }
    }
    skin {
      discard: true
      props { yield: 10..20 % }
    }
  }
  meta {
    season { from: 9, to: 12 }
  }
}

action pare(x: Taro) -> (x<flesh>, x<skin>) {
  uses hands, WorkSurface
  takes 1..2 min
  leaves: soil on WorkSurface
}

recipe nimono(servings: 2) {
  ingredients {
    taro: Taro 3 pcs per serving
  }
  let (flesh, skinPart) = taro |> wash |> pare
  let cooked = flesh |> cut(roughChop, 30 mm) |> simmer(40 min, until: doneness >= done)
}
```

<!-- run: ozen debug ir taro.ozen -->
```text
ir nimono
  %1 = in taro : Taro<surface has soil> 6 pcs
  %2 = op wash %1 : Taro<surface has soil> -> Taro<surface has wet> 6 pcs [hands, Washing; 60..180 s]
  %3 = op pare %2 : Taro<surface has wet> -> (Taro<flesh, surface has wet> 4.8..5.4 pcs, Taro<skin, surface has wet> 0.6..1.2 pcs) [hands, WorkSurface; 60..120 s]
  %4 = op cut %3.1 style=roughChop size=30 mm : Taro<flesh, surface has wet> -> Taro<flesh, form: pieces(roughChop, 30 mm), surface has wet> 4.8..5.4 pcs [hands, WorkSurface, CuttingSurface, Knife; 60..180 s]
  %5 = op simmer %4 time=2400 s heat=low lid=none until=doneness >= done : Taro<flesh, form: pieces(roughChop, 30 mm), surface has wet> -> Taro<flesh, doneness: done, form: pieces(roughChop, 30 mm), surface has wet, temp: hot> 4.8..5.4 pcs [HeatSource<stovetop>, Pot; 2400 s]
info SCH009 criticalPath taro.ozen:32:8-32:14 args=["2880 s"]: The critical path is 2880 s
--> taro.ozen:32
 | recipe nimono(servings: 2) {
 |        ^~~~~~
info EST016 heatingNotJudged taro.ozen:37:16-37:89 args=["simmer", "Taro", "done"]: simmer is not checked against the estimates for Taro at done, for which they have no heating data; check that it is cooked through
--> taro.ozen:37
 |   let cooked = flesh |> cut(roughChop, 30 mm) |> simmer(40 min, until: doneness >= done)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=2
```

The names after `:` are the parents: traits for an `ingredient`, a `trait` and a `dirt`,
traits and kinds for a `kind`, traits and vessels for a `vessel`.

**`ingredient`**

| Field | Meaning |
| --- | --- |
| `axes` | the axes whose state is tracked, such as `doneness, form, surface, temp` |
| `initial` | the values at the start that are not the first value of their axis, such as `{ temp: chilled }` |
| `leaves` | the dirt it leaves on what it touches |
| `contains` | the share of each ingredient it is made of, which may be a range (`0..100 %`); a property it lacks is computed from them, and it carries every allergen of them and is a hazard when one of them is |
| `structural` | `true` for an ingredient that only holds others, such as `Mixture` and `Assembly` |
| `props` | the properties below |
| `estimates` | the data of the estimates, below |
| `parts` | its parts, below |
| `meta` | free data |

The fields of `props`: `density` (mass per volume), `unitWeight` (mass per piece),
`minDoneness` (the lowest `doneness` at which it may be served; `raw` only for a food without the
axis `doneness`; [Serving safely](#serving-safely)), `refuse` (the share thrown away) and `size`
(a `Length`: the longest dimension of the whole food; [Whole sizes](#whole-sizes)).

The section `estimates` holds the data of the estimates. The language checks its syntax and the
annotations written inside it, but not its fields: the estimates check them, and
[estimates.md](estimates.md) lists them and describes what the estimates do with them. The
package `estimates`, which comes with the compiler beside `std`, holds this data for the
ingredients of `std`. `extend ingredient NAME { estimates { ... } }` gives the data for an ingredient of
another module; it may hold nothing but `estimates`, and the data of the user's own project
replaces that of the package. The estimates report the override (`EST007`) and two sections
for one ingredient (`EST006`) ([estimates.md](estimates.md)).

**A part** (in `parts` of an ingredient or a trait) is a name, with optional fields:
`extends` (another part whose properties it shares), `traits` (traits the part adds),
`discard` (`true` for a part that is thrown away) and `props` with `yield` (its share of the
whole), `refuse`, `density`, `unitWeight` and `minDoneness` (read before the ingredient's).
A bare name in `<...>`, with no `:` and no comparison, names a part (`Pork<belly>`) or a
trait; a part the ingredient does not have is `partless` (TYP009), and a part and a trait may
not share a name (`partTraitClash`, NAM015).

**`trait`**: `parts` (parts that every ingredient with the trait has, as `RoundFish` gives a
fish its cuts), `modes` (the modes of a capability, such as `stovetop` and `oven` of
`HeatSource`) and `meta`. A trait may declare parameters in angle brackets,
`trait Allergen<kind: AllergenKind>`, and a parent gives them the same way:
`ingredient Udon : Noodle, Allergen<wheat>`, and `Allergen<wheat>, Allergen<milk>` for two.
Arguments given to a trait that declares no parameters are `traitArgumentIgnored` (TYP035).
A parent gives one argument per parameter, bare or named by the parameter
(`Allergen<kind: wheat>`). An argument whose parameter's type is an enum and that is not one
value of that enum is `axisValue` (TYP013), with the enum and the argument as written, and the
food carries no allergen from it; an argument beyond the parameters, or named by none, is
`unknownArgument` (NAM013); a parameter that no argument gives (a parent `Allergen`, or a
part's `traits: Allergen`) is `arity` (NAM012) at the trait, and the food carries no allergen
from it. The enum is the one the trait's module sees, and a program cannot declare its own
`AllergenKind` (`reservedName`), so the std's is not widened. These three diagnostics of the std's `Allergen` keep their severity
as a diagnostic of `SAF` does ([Fixed diagnostics](#fixed-diagnostics)); those of a program's own trait do
not. An argument whose parameter's type is not an enum is not checked, and a trait written in a
requirement (a dish's `food: Allergen<egg>`) is not read. The allergen of a trait's parent
reaches every food of the trait: with `trait Gluten : Allergen<wheat>`, a food `: Grain, Gluten`
carries `wheat`, as it would carry `Hazard`:

<!-- file: bars.ozen -->
```ozen
ingredient Bar : Grain, Allergen<wheet> {
  axes: doneness, form, surface, temp
}
ingredient Wafer : Grain, Allergen<wheat, milk> {
  axes: doneness, form, surface, temp
}
ingredient Roll : Grain, Allergen {
  axes: doneness, form, surface, temp
}
```

<!-- run: ozen check bars.ozen -->
```text
error TYP013 axisValue bars.ozen:1:34-1:39 args=["AllergenKind", "wheet"]: AllergenKind has no value wheet
--> bars.ozen:1
 | ingredient Bar : Grain, Allergen<wheet> {
 |                                  ^~~~~
error NAM013 unknownArgument bars.ozen:4:43-4:47 args=["Allergen", "milk"]: Allergen has no argument named milk
--> bars.ozen:4
 | ingredient Wafer : Grain, Allergen<wheat, milk> {
 |                                           ^~~~
error NAM012 arity bars.ozen:7:26-7:34 args=["Allergen", "kind"]: Allergen is missing the argument kind
--> bars.ozen:7
 | ingredient Roll : Grain, Allergen {
 |                          ^~~~~~~~
result error errors=3 warnings=0 infos=0
```

**`axis`**: `axis NAME : { values }` declares an axis whose food has one value at a time, and
the word `ordered`, `level` or `set` before `{` gives the other kinds
([Steps and states](#steps-and-states)): `axis temp : level { frozen, chilled, room, warm,
hot, boiling }`. A value may declare arguments with their types, as
`pieces(style: CutStyle, size: Length)` ([Value arguments](#value-arguments)). A program's
own axis may take any name the program does not already use, `shape` and `prep` included. It is
checked where it is defined: a value after the first that no `initial` and no effect sets is
`axisDefinition` (TYP008, `unreachable`), and an action that asks `>= v` of an `ordered` axis
and sets a lower value is `axisDefinition` (`contradiction`); the example at the end of this
section shows both.

**`alias`**: `alias NAME = TYPE` names one food in a state or a part
(`alias CookedRice = Rice<doneness: done>`, `alias PorkBelly = Pork<belly>`), or candidates
joined with `|` (`alias Meats = Pork | Beef`). The states written are checked as in a result
type: a name that is no axis of the food is `undefined`, and a value that is not a value of its
axis `axisValue` (TYP013). A parameter `x: Rice<...>` takes an alias of `Rice`, and a key of
`concentration` counts the foods of an alias. An alias of a mixture or an assembly
(`alias OnionSoup = Mixture<contains Onion>`) is `removedSyntax`: a dish names it, with the type
as its `food` ([Dishes](#dishes)).

A food of an alias with candidates is one of them, not known which. It meets a requirement only
when every candidate meets it, and otherwise is `aliasCandidates` (TYP011), which names the
first candidate that does not. It is a hazard when one candidate is, a property such as
`unitWeight` takes the widest range over the candidates, and the diagnostics and the steps call
it by the alias's name. A food made of several, such as minced meat of two kinds, is an
`ingredient` with `contains`:

<!-- file: cuts.ozen -->
```ozen
trait Marbled

ingredient Lean : Meat, Hazard {
  axes: doneness, browning, form, surface, temp
  props { unitWeight: 100 g/pcs }
}
ingredient Rich : Meat, Marbled {
  axes: doneness, browning, form, surface, temp
  props { minDoneness: raw; unitWeight: 200..250 g/pcs }
}
ingredient Minced : Meat {
  axes: doneness, browning, form, surface, temp
  contains: { Rich: 0..100 %, Egg: 0..5 % }
}

alias Cut = Lean | Rich

action render(x: Food<Marbled>) -> x<doneness: done> {
  uses hands, HeatSource<stovetop>, FryingPan
  takes 5 min
}

recipe platter {
  ingredients {
    a: Cut 1 pcs
    b: Cut 1 pcs
    minced: Minced 200 g
    salt: 1 g
  }
  let dish = season([a |> render, b |> cut(slice, 2 mm), minced], with: salt)
}
```

<!-- run: ozen debug steps cuts.ozen -->
```text
recipe platter
  a : Cut 1 pcs
  b : Cut 1 pcs
  minced : Minced 200 g with Allergen<egg>, Hazard
  salt : Salt 1 g
  %1 = render(a) : Cut<doneness: done> 1 pcs
  %2 = cut(b, slice, 2 mm) : Cut<form: pieces(slice, 2 mm)> 1 pcs
  %3 = combine([%1, %2, minced]) : Mixture<contains Cut<doneness: done>, contains Cut<form: pieces(slice, 2 mm)>, contains Minced> 400..700 g with Allergen<egg>, Hazard
  %4 = season(%3, with: salt) : Mixture<contains Cut<doneness: done, surface has coated(Salt)>, contains Cut<form: pieces(slice, 2 mm), surface has coated(Salt)>, contains Minced<surface has coated(Salt)>> 401..701 g with Allergen<egg>, Hazard
info SCH009 criticalPath cuts.ozen:23:8-23:15 args=["330 s"]: The critical path is 330 s
--> cuts.ozen:23
 | recipe platter {
 |        ^~~~~~~
info ASM013 callForm cuts.ozen:30:14-30:78 args=["season([a |> render, b |> cut(slice, 2 mm), minced], with: salt)", "[a |> render, b |> cut(slice, 2 mm), minced] |> season(with: salt)"]: season([a |> render, b |> cut(slice, 2 mm), minced], with: salt) is written in call form; write [a |> render, b |> cut(slice, 2 mm), minced] |> season(with: salt)
--> cuts.ozen:30
 |   let dish = season([a |> render, b |> cut(slice, 2 mm), minced], with: salt)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error SAF001 undercooked cuts.ozen:30:14-30:78 args=["Cut", "raw"]: Cut is undercooked (raw)
--> cuts.ozen:30
 |   let dish = season([a |> render, b |> cut(slice, 2 mm), minced], with: salt)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error SAF001 undercooked cuts.ozen:30:14-30:78 args=["Minced", "raw"]: Minced is undercooked (raw)
--> cuts.ozen:30
 |   let dish = season([a |> render, b |> cut(slice, 2 mm), minced], with: salt)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP011 aliasCandidates cuts.ozen:30:22-30:23 args=["render", "x", "a", "Lean"]: The candidate Lean of a does not fit x of render
--> cuts.ozen:30
 |   let dish = season([a |> render, b |> cut(slice, 2 mm), minced], with: salt)
 |                      ^
result error errors=3 warnings=0 infos=2
```

`Lean` is not `Marbled`, so `render` refuses a `Cut`. The raw `Cut` is undercooked because
`Lean` is a hazard, and the two pieces weigh 100 to 250 g each. `Minced` carries the egg's
allergen and hazard.

**`dimension`** and **`unit`**: `dimension Energy` declares a dimension, `dimension Energy, Power`
two, and `unit kcal : Energy = base` its base unit. `unit min : Time = 60 s` declares a unit of
a dimension, and `unit spoon = 12 ml` takes the dimension of its value. The value may be a range
(`unit pinch : Mass = 0.3..0.5 g`): an amount in such a unit, as the std's `pinch` and `dash`,
is not `vagueAmount`, so `--deny strict` passes it. Units defined
through each other are `unitCycle` (TYP004), and a second base unit of a dimension is
`baseUnitChanged` (TYP005). A unit is looked up only after a number (`5 min`), so a recipe, a
value or a parameter named like a unit does not hide it:

<!-- file: units.ozen -->
```ozen
import std.units.jp

dimension Energy
unit kcal : Energy = base
unit spoonful : Volume = 10..15 ml
unit aa : Mass = 2 bb
unit bb : Mass = 3 aa

recipe soup {
  ingredients {
    water: 1 jp.cup 1/2 tbsp
    cabbage: 1/4 pcs
    stock: Dashi 1 spoonful
  }
  let pot = simmer([water, cabbage |> wash |> cut(roughChop), stock], 1 h 30 min)
}
```

<!-- run: ozen debug steps units.ozen -->
```text
recipe soup
  water : Water 207.5 ml
  cabbage : Cabbage 0.25 pcs
  stock : Dashi 10..15 ml
  %1 = wash(cabbage) : Cabbage<surface has wet> 0.25 pcs
  %2 = cut(%1, roughChop) : Cabbage<form: pieces(roughChop, 3 mm), surface has wet> 0.25 pcs
  %3 = combine([water, %2, stock]) : Mixture<contains Water, contains Cabbage<form: pieces(roughChop, 3 mm), surface has wet>, contains Dashi> 466.597375..547.643775 g with RawEdible
  %4 = simmer(%3, 5400 s) : Mixture<contains Water<temp: hot>, contains Cabbage<doneness: done, form: pieces(roughChop, 3 mm), surface has wet, temp: hot>, contains Dashi<doneness: done, temp: hot>> 466.597375..547.643775 g with RawEdible
error TYP004 unitCycle units.ozen:6:1-6:22 args=["aa", "bb", "aa"]: The unit definitions form a cycle (aa → bb → aa)
--> units.ozen:6
 | unit aa : Mass = 2 bb
 | ^~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath units.ozen:9:8-9:12 args=["5760 s"]: The critical path is 5760 s
--> units.ozen:9
 | recipe soup {
 |        ^~~~
info ASM013 callForm units.ozen:15:13-15:82 args=["simmer([water, cabbage |> wash |> cut(roughChop), stock], 1 h 30 min)", "[water, cabbage |> wash |> cut(roughChop), stock] |> simmer(1 h 30 min)"]: simmer([water, cabbage |> wash |> cut(roughChop), stock], 1 h 30 min) is written in call form; write [water, cabbage |> wash |> cut(roughChop), stock] |> simmer(1 h 30 min)
--> units.ozen:15
 |   let pot = simmer([water, cabbage |> wash |> cut(roughChop), stock], 1 h 30 min)
 |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged units.ozen:15:13-15:82 args=["simmer", "Dashi", "done"]: simmer is not checked against the estimates for Dashi at done, for which they have no heating data; check that it is cooked through
--> units.ozen:15
 |   let pot = simmer([water, cabbage |> wash |> cut(roughChop), stock], 1 h 30 min)
 |             ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result error errors=1 warnings=0 infos=3
```

**`property`**: `property NAME = VALUE` names a group of diagnostics or a serving annotation
([Annotations](#annotations)), or an order of vessels (`vesselOrder`). A program's own
`property strict = diagnostics(...)` adds its diagnostics to the std's group `strict`, so
`--deny strict` turns them into errors with `vagueAmount`. Here the vague pepper and the long
cut are errors, and the pinch and the dash are not reported:

<!-- file: pickle.ozen -->
```ozen
dimension Energy, Power
unit kcal : Energy = base
unit spoon = 12 ml
property strict = diagnostics(cutLarger)

recipe pickle {
  ingredients {
    carrot: 1 pcs
    salt: Salt 2 pinch
    sugar: Sugar 1 dash
    water: 1 spoon
    pepper: Pepper [any amount]
  }
  let sticks = carrot |> peel |> cut(rollCut, 250 mm)
  let pickled = mix([sticks, salt, sugar, water, pepper])
}
```

<!-- run: ozen check --deny strict pickle.ozen -->
```text
info SCH009 criticalPath pickle.ozen:6:8-6:14 args=["420 s"]: The critical path is 420 s
--> pickle.ozen:6
 | recipe pickle {
 |        ^~~~~~
error TYP003 vagueAmount pickle.ozen:12:20-12:32 args=["pepper"]: The amount of pepper is vague
--> pickle.ozen:12
 |     pepper: Pepper [any amount]
 |                    ^~~~~~~~~~~~
error TYP040 cutLarger pickle.ozen:14:16-14:54 args=["Carrot", "250 mm", "150..200 mm"]: The Carrot is cut to 250 mm, larger than the whole food (150..200 mm); check the size of the cut
--> pickle.ozen:14
 |   let sticks = carrot |> peel |> cut(rollCut, 250 mm)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm pickle.ozen:15:17-15:58 args=["mix([sticks, salt, sugar, water, pepper])", "[sticks, salt, sugar, water, pepper] |> mix"]: mix([sticks, salt, sugar, water, pepper]) is written in call form; write [sticks, salt, sugar, water, pepper] |> mix
--> pickle.ozen:15
 |   let pickled = mix([sticks, salt, sugar, water, pepper])
 |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=2
```

**`enum`**: `enum NAME { a, b, c }` declares the values of a parameter or of a value argument,
and `enum NAME : ordered { ... }` orders them. A line `finer a -> b, c` in its body says that
`b` and `c` are finer than `a`: an effect that replaces such an argument with one that is not
finer is `cutCoarser` (TYP007), so food cut in dice is not cut in slices, nor in larger dice:

<!-- file: grind.ozen -->
```ozen
enum Grind {
  coarse, medium, fine
  finer coarse -> medium, fine
  finer medium -> fine
}
axis grind : { whole, ground(size: Grind) }
ingredient Bean : Vegetable {
  axes: grind, temp
}
action mill(x: Food<grind: whole | grind: ground>, size: Grind) -> x<grind: ground(size)> {
  uses hands
  takes 2 min
}
recipe coffee {
  ingredients {
    bean: Bean 20 g
  }
  let fine = bean |> mill(fine)
  let back = fine |> mill(coarse)
}
```

<!-- run: ozen check grind.ozen -->
```text
info SCH009 criticalPath grind.ozen:14:8-14:14 args=["240 s"]: The critical path is 240 s
--> grind.ozen:14
 | recipe coffee {
 |        ^~~~~~
error TYP007 cutCoarser grind.ozen:19:14-19:34 args=["fine", "coarse"]: Something cut into fine cannot be cut coarser into coarse
--> grind.ozen:19
 |   let back = fine |> mill(coarse)
 |              ^~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=1
```

**`rule`**: `rule NAME after TRAIT: LEVEL, LEVEL before TARGET` says how a unit is cleaned after
a dirt with the trait `TRAIT`: the first level always, the second before the target. The
target is a trait of the next food (`RawEdible`), `sameFoodSameState`, `sameTool` (the next
step leaves the same dirt) or `allergicPerson`. A level is a value of the std's
`axis cleaning`: `none`, `rinse`, `wash`, `soakThenWash`. The std writes
`rule afterSmelly after Smelly: none, rinse before RawEdible`
([Planning the schedule](#planning-the-schedule)).

**A range** of a field or a parameter is `a..b`, `a..` or `..b`, its ends included, and
`a<..` or `a<..b` leaves `a` out. A value outside it is `rangeViolation` (TYP012).

**`kind`**: a kind of equipment. `abstract` is `true` for a kind that only groups others
(`Stove`), which tools do not offer as equipment. `props` holds the times the schedule adds:
`washTime` (to wash a tool), `wipeTime` (to wipe a place), `runTime` (a dishwasher's run)
and `preheatTime`. `meta` is free data.

**`vessel`**: tableware to plate on, with `meta` only.

**`dirt`**: what an ingredient or an action leaves on equipment. It has no fields; its
parents say how it is cleaned, by the `rule` declarations.

**`source`**: where values come from (see [Records](#records)): `kind`, `title`,
`publisher`, `url`, `retrieved`, `location` and `quote`.

**`type`**: a record of fields, each `name: Type` with an optional range (`in 1..`) and
default (`= 1`), as `type Options` in `std`. A type can extend another
(`type HomeOptions : Options`) and inherits its fields and checks. A line
`check CODE name: CONDITION else warn` adds a check.

A check runs on the options block that `--options` selects, when the block's type is the type
of the check or extends it. An options block of your own type is written
`options NAME : TYPE { ... }`. A check with a code in a type that is not `Options` and does not
extend it would never run, and is `checkForm` (TYP037); a dish has checks of its own
([Dishes](#dishes)). The condition compares two values with `<`, `<=`, `>` or `>=`; a
value is a number, a quantity, a field of the block such as `cooks` (its default when the block
leaves it out), or `kitchen.ENTRY.FIELD`. A check that reads `kitchen` runs only with a kitchen.
When the condition does not hold, the check reports a diagnostic with its own code and name at
the name of the block, one for each check that does not hold: `else warn` makes it a warning,
`else info` an info, and without `else` (or with `else error`) it is an error. A condition of
another form, such as `==`, `and` or `kitchen.has(Oven)`, another word after `else`, or a value
that cannot be found or compared (`cooks <= 2 kg`, `kitchen.nosuch.capacity`), is `checkForm`
(TYP037), and the check does not run. The name selects it in `allow`, `warn` and `deny`. The `type Options` of `std`
has one check, `SCH101 tooManyCooks`.

The code is required: a check without one is `checkCode` (TYP036) and does not run. In your
own types the code is three capital letters and three digits from 900 to 999, such as
`TYP901`; another code is `checkCodeRange` (PKG013). A code of the registry, or one that
another check already uses, is `checkCodeDuplicate` (PKG014). A check in `std` uses a code of
the registry.

<!-- file: crew.ozen -->
```ozen
type HomeOptions : Options {
  check TYP901 bigCrew: cooks <= 2 else warn
}

options today : HomeOptions {
  cooks: 3
}
```

<!-- run: ozen check --options today crew.ozen -->
```text
warning TYP901 bigCrew crew.ozen:5:9-5:14: big crew
--> crew.ozen:5
 | options today : HomeOptions {
 |         ^~~~~
result ok errors=0 warnings=1 infos=0
```

<!-- file: crew.ozen -->
```ozen
type HomeOptions : Options {
  check bigCrew: cooks <= 2 else warn
}

options today : HomeOptions {
  cooks: 3
}
```

<!-- run: ozen check --options today crew.ozen -->
```text
error TYP036 checkCode crew.ozen:2:3-2:38 args=["HomeOptions", "none"]: The check in HomeOptions names no diagnostic (none); a check needs a name, which --allow, --warn, --deny and @allow select, and a code: one of 900 to 999 in your own types, or a code of the registry in the std
--> crew.ozen:2
 |   check bigCrew: cooks <= 2 else warn
 |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=0
```

`meta { ... }` is allowed in an `ingredient`, a `trait`, a `kind`, a `vessel` and an
`action`. Its content must parse, and changing it changes neither the checks nor the
schedule.

A definition outside `std` must not take a name that the compiler knows, such as `Mixture`,
`Food`, `Hazard` or the dirt `allergen`, nor the name of an ingredient of `std`, such as `Carrot`,
whatever kind of declaration it is (`reservedName`, NAM024, a fixed error), since it hides what
`std` gives the name: with a `dish Onion`, `onion: 1 pcs` names the dish. An
`extend ingredient` adds to the ingredient it names and takes no name. The rule holds for
definitions only: a `let`, a parameter or an entry of a kitchen may take the name. The axis
`proof` below also shows the checks of an axis:

<!-- file: proof.ozen -->
```ozen
trait Hazard

axis proof : ordered { flat, risen, overproofed }

action punch(x: Food<proof >= risen>) -> x<proof: flat> {
  uses hands
  takes 1 min
}

action dip(x: Food, doneness: Time) -> x<temp: warm> {
  uses hands
  takes doneness
}

recipe onion {
  ingredients {
    onion: 1 pcs
  }
  let hands = onion |> peel |> dip(1 min)
}

kitchen home {
  tools {
    Mixture: Pot
  }
}
```

<!-- run: ozen check proof.ozen -->
```text
error NAM024 reservedName proof.ozen:1:1-1:13 args=["Hazard"]: Hazard is a name that the compiler knows, so a definition outside std cannot take it; choose another name
--> proof.ozen:1
 | trait Hazard
 | ^~~~~~~~~~~~
error TYP008 axisDefinition proof.ozen:3:30-3:35 args=["unreachable", "proof", "risen"]: The axis proof is not consistent (unreachable: risen)
--> proof.ozen:3
 | axis proof : ordered { flat, risen, overproofed }
 |                              ^~~~~
error TYP008 axisDefinition proof.ozen:3:37-3:48 args=["unreachable", "proof", "overproofed"]: The axis proof is not consistent (unreachable: overproofed)
--> proof.ozen:3
 | axis proof : ordered { flat, risen, overproofed }
 |                                     ^~~~~~~~~~~
error TYP008 axisDefinition proof.ozen:5:1-8:2 args=["contradiction", "proof", "flat"]: The axis proof is not consistent (contradiction: flat)
--> proof.ozen:5
 | action punch(x: Food<proof >= risen>) -> x<proof: flat> {
 | ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH009 criticalPath proof.ozen:15:8-15:13 args=["180 s"]: The critical path is 180 s
--> proof.ozen:15
 | recipe onion {
 |        ^~~~~
result error errors=4 warnings=0 infos=1
```

## Records

A record is a recipe written down from a source (a book, a note, a person) so that every value
can be traced. The option `--record`, or the package field `record: on` (`record: off` turns it
off), turns on the record checks for the recipes of the entry package. They are errors of the
category `REC`, and they ask that every place of the recipe says where it comes from. The
annotations `@source`, `@lines`, `@supplied`, `@notRecorded` and `@cue` carry this information;
`debug annotations` lists the annotation names the core reads.

- **Values the source does not state**: `[unstated]` stands for an ingredient amount, a
  quantity argument of an action written in a recipe, or the servings
  (`servings: [unstated]`). `[any amount]` is a value the source states vaguely ("to taste",
  "a little"). A step whose time is `[unstated]` has no known time, so its dish gets no
  schedule (`SCH012`); with the record checks on, a vague time and `until:` without a time do
  the same.
- **Sources and positions**: `@source(NAME, location: "page 12")` on the recipe header names
  the default source, a `source` declaration. `@lines(heading: 1, ingredient: 3, step: 4,
  note: 1)` declares how many lines each part of the source has; the parts are `heading`,
  `ingredient`, `step` and `note`. `@source(step: 3..4)` on an ingredient line or a statement
  gives its positions; a first name (`@source(otherNotes, step: 2)`) uses another source.
- **Supplied values**: `@supplied(KIND, reason: "...")` marks what the writer added: `ingredient`,
  `amount` and `split` on an ingredient line, `servings` on the header, `impliedStep` on a
  statement, and `other` on any of them. A supplied place needs no position.
- **Lines not recorded**: `@notRecorded(note: 1, kind: advice, reason: "...")` on the header
  declares a source line that the record leaves out. The kinds are `toolPreparation`,
  `pictureCaption`, `purpose`, `advice`, `alternative`, `crossReference`, `parallelAction` and
  `other` (which needs a reason).
- **End conditions**: an `enum` marked `@cue` adds its values as cues for `until:`.
- A line that starts with `@` continues the annotations of the item before it.

A mark with a problem is `TYP025` (`recordMark`), whose second argument names the problem: `kind`,
`reason`, `target`, `amount`, `split`, `part`, `number`, `range` or `value`; a mark written twice is
`duplicateArgument` ([Writing twice](#writing-twice)). An
annotation that is neither built in nor a `property` that names a built-in annotation is `NAM022`.

`debug record` (`ozen debug record FILE`) prints, for each recipe, the source, the declared lines, one line per
slot and one line per source line. The slots are `servings`, `ingredient`, `amount`, `step`,
`argument` and `duration`; each has an origin: `stated`, `statedVague`, `unstated`, `supplied`
or `definition` (`null` when nothing gives it). An argument left out whose parameter is of an optional type
with the default `none` has no slot and, with the record checks on, no `REC002`, since nothing gives it a value;
the parameter that gives a step its time keeps both. Quantities of intermediate values, such as the
amount of a mixture or a converted amount, are not slots: they come from the definitions. A source line is `referred`, `notRecorded` or
`uncovered`. The value `record` of `--emit` (`ozen check --format json --emit record`) adds the same content as the top-level
array `record` of the result JSON. In the `ir` of the result JSON, a node may have the keys
`unstated` and `vague` (the names of such arguments) and `timeUnknown`, and its `time` may be
`null`.

<!-- file: sweetOmelet.ozen -->
```ozen
source homeNotes {
  kind: "notebook"
  title: "Example notebook"
}

recipe sweetOmelet(servings: [unstated])
  @source(homeNotes, location: "page 12", heading: 1)
  @lines(heading: 1, ingredient: 3, step: 4, note: 1)
  @notRecorded(note: 1, kind: advice, reason: "serving suggestion") {
  ingredients {
    egg: Egg 3 pcs                 @source(ingredient: 1)
    sugar: Sugar 2 tbsp 1 tsp      @source(ingredient: 2)
    salt: Salt [any amount]        @source(ingredient: 3)
    oil: Oil [unstated]            @supplied(ingredient, reason: "step 3 oils the pan; the list has no oil")
  }
  let cracked = egg |> crack       @supplied(impliedStep, reason: "the source beats the eggs without cracking them")
  let beaten = cracked |> beat     @source(step: 1)
  let mixed = mix([beaten, sugar, salt])  @source(step: 2)
  let fried = fry(season(mixed, with: oil), [unstated], heat: [any amount], until: doneness >= done)
    @source(step: 3..4)
}
```

<!-- run: ozen check --record sweetOmelet.ozen -->
```text
info ASM013 callForm sweetOmelet.ozen:18:15-18:41 args=["mix([beaten, sugar, salt])", "[beaten, sugar, salt] |> mix"]: mix([beaten, sugar, salt]) is written in call form; write [beaten, sugar, salt] |> mix
--> sweetOmelet.ozen:18
 |   let mixed = mix([beaten, sugar, salt])  @source(step: 2)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm sweetOmelet.ozen:19:15-19:101 args=["fry(season(mixed, with: oil), [unstated], heat: [any amount], until: doneness >= done)", "season(mixed, with: oil) |> fry([unstated], heat: [any amount], until: doneness >= done)"]: fry(season(mixed, with: oil), [unstated], heat: [any amount], until: doneness >= done) is written in call form; write season(mixed, with: oil) |> fry([unstated], heat: [any amount], until: doneness >= done)
--> sweetOmelet.ozen:19
 |   let fried = fry(season(mixed, with: oil), [unstated], heat: [any amount], until: doneness >= done)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
warning SCH012 durationUnknown sweetOmelet.ozen:19:15-19:101 args=["fry"]: the time of fry is not known, so the schedule counts it as no time
--> sweetOmelet.ozen:19
 |   let fried = fry(season(mixed, with: oil), [unstated], heat: [any amount], until: doneness >= done)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm sweetOmelet.ozen:19:19-19:43 args=["season(mixed, with: oil)", "mixed |> season(with: oil)"]: season(mixed, with: oil) is written in call form; write mixed |> season(with: oil)
--> sweetOmelet.ozen:19
 |   let fried = fry(season(mixed, with: oil), [unstated], heat: [any amount], until: doneness >= done)
 |                   ^~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=1 infos=3
```

## Built-in functions

Seven functions are built in. They are called like actions, but only `split` is a step of
its own and only `split` uses up its food.

| Function | Arguments | Result |
| --- | --- | --- |
| `ceil(q)` | a quantity | `q` rounded up to a whole number of the base unit of its dimension (`ceil(2.5 min)` is `150 s`); each end of a range is rounded |
| `floor(q)` | a quantity | the same, rounded down |
| `min(a, b)` | two quantities of one dimension | the smaller, end by end for ranges |
| `max(a, b)` | two quantities of one dimension | the larger, end by end for ranges (`max(1..3 min, 2 min)` is `120..180 s`) |
| `len(xs)` | a list | the number of its items |
| `volume(x)` | a food | its volume: its amount when that is a volume, or its mass divided by its `density`; `x` stays unused |
| `split(x, amount)` | a food and an amount | two values: the portion of that amount and the rest; `x` is used up |

They can be used wherever an expression can: in a step, in `repeat`
(`repeat ceil(servings / 4) { ... }`), in `takes` (`takes max(wait, 2 min)`) and in a condition of
`uses` (`Container<capacity >= volume(x) * 1.2>`).

`split` takes the amount in the dimension of the food's amount, or a mass when the amount
converts to one through `unitWeight` or `density` (`split(onion, 50 g)` for an onion counted in
pieces). Its result is bound as `let (portion, rest) = split(x, amount)`. An amount over what
there is is `insufficient`; a rest that no step uses is `unended`, as any value that nothing
ends is.

A missing or extra argument is `arity` (NAM012), a named argument `unknownArgument` (NAM013), an
argument of another sort `type` (TYP015, as in `len(5 min)`), and `min` or `max` of two
dimensions `dimension` (TYP001). A built-in in `takes` is checked as a call is, where the
action is written: `takes ceil(wait, wait)` is `arity` at the second `wait`, and `takes
len(wait)` is `type` at `wait`. Such a fault leaves the duration unknown, so no `dimension` of
the `takes` follows it.

<!-- file: gohan.ozen -->
```ozen
action stand(x: Food, wait: Time) -> x {
  uses hands
  takes max(wait, 2 min); waits: true
}

recipe gohan {
  ingredients {
    rice: 450 g
  }
  let (cooking, spare) = split(rice, 300 g)
  let rested = cooking |> wash |> stand(1 min)
}
```

<!-- run: ozen debug ir gohan.ozen -->
```text
ir gohan
  %1 = in rice : Rice 450 g
  %2 = op split %1 amount=300 g : Rice -> (Rice 300 g, Rice 150 g) [0 s]
  %3 = op wash %2.1 : Rice -> Rice<surface has wet> 300 g [hands, Washing; 60..180 s]
  %4 = op stand %3 wait=60 s : Rice<surface has wet> -> Rice<surface has wet> 300 g [hands; 120 s]
info SCH009 criticalPath gohan.ozen:6:8-6:13 args=["300 s"]: The critical path is 300 s
--> gohan.ozen:6
 | recipe gohan {
 |        ^~~~~
error LIN006 unended gohan.ozen:10:17-10:22 args=["spare", "Rice"]: spare (Rice) never ends: serve it, give it to a step, store it or discard it
--> gohan.ozen:10
 |   let (cooking, spare) = split(rice, 300 g)
 |                 ^~~~~
error SAF001 undercooked gohan.ozen:11:16-11:47 args=["Rice", "raw"]: Rice is undercooked (raw)
--> gohan.ozen:11
 |   let rested = cooking |> wash |> stand(1 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=1
```

## Conditions and repeats

`if CONDITION { ... } else { ... }` and `repeat COUNT { ... }` are evaluated when the recipe is
evaluated, with its arguments. The condition is a boolean known then, and the count a whole
number of zero or more; another value is `type` (TYP015). Every branch is checked for its names
and arguments, and the checks of states and amounts run on the branch taken. An expression may
read `servings` and the kitchen: `kitchen.ENTRY.FIELD` and `kitchen.has(KIND)`. Without a
kitchen, a statement that reads it is not evaluated (`kitchenDependent`, SCH002, an info), and
`cooks` is not a value in a recipe. A run with `--entry` also reports the statement as
`notEvaluated` (ASM009), an info over the whole statement. An expression may compute with the
amount of an ingredient, as `ceil(pork / kitchen.pan.capacity)` and `fry(pork / batches, 8 min)`
do, but a comparison of a food, such as `if pork > 200 g`, is `foodArithmetic` (TYP043), a fixed
error ([Fixed diagnostics](#fixed-diagnostics)):

<!-- file: batches.ozen -->
```ozen
recipe porkBatches {
  ingredients {
    pork: 600 g
  }
  let batches = ceil(pork / kitchen.pan.capacity)
  repeat batches {
    let fried = fry(pork / batches, 8 min)
  }
  if pork > 200 g {
    let x = 1 g
  }
}
```

<!-- run: ozen check --entry porkBatches batches.ozen -->
```text
info ASM002 noPlating batches.ozen:1:8-1:19 args=["porkBatches"]: porkBatches has no plating, so it is scheduled only up to cooking
--> batches.ozen:1
 | recipe porkBatches {
 |        ^~~~~~~~~~~
info ASM004 unlimitedEquipment batches.ozen:1:8-1:19: Without a kitchen, equipment and cooks were treated as unlimited
--> batches.ozen:1
 | recipe porkBatches {
 |        ^~~~~~~~~~~
info SCH009 criticalPath batches.ozen:1:8-1:19 args=["0 s"]: The critical path is 0 s
--> batches.ozen:1
 | recipe porkBatches {
 |        ^~~~~~~~~~~
info ASM009 notEvaluated batches.ozen:5:3-5:50 args=["kitchen.pan.capacity"]: Without a kitchen, kitchen.pan.capacity has no value, so this statement was not evaluated
--> batches.ozen:5
 |   let batches = ceil(pork / kitchen.pan.capacity)
 |   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info SCH002 kitchenDependent batches.ozen:5:29-5:49 args=["kitchen.pan.capacity"]: kitchen.pan.capacity depends on the kitchen
--> batches.ozen:5
 |   let batches = ceil(pork / kitchen.pan.capacity)
 |                             ^~~~~~~~~~~~~~~~~~~~
error TYP043 foodArithmetic batches.ozen:9:6-9:18 args=[">", "Food"]: > does not combine foods; use mix([a, b]) or another action
--> batches.ozen:9
 |   if pork > 200 g {
 |      ^~~~~~~~~~~~
result error errors=1 warnings=0 infos=5
```

<!-- file: pork.ozen -->
```ozen
recipe porkGinger(servings: 2) {
  ingredients {
    pork: 150 g per serving
  }
  if servings > 4 {
    let batches = ceil(servings / 4)
    repeat batches {
      let fried = fry(pork / batches, 8 min)
    }
    let late = fry(beef, 1 min)
  } else {
    let fried = fry(pork, 8 min)
  }
  if 5 min {
    let x = 1 g
  }
}
```

<!-- run: ozen check pork.ozen -->
```text
info SCH009 criticalPath pork.ozen:1:8-1:18 args=["480 s"]: The critical path is 480 s
--> pork.ozen:1
 | recipe porkGinger(servings: 2) {
 |        ^~~~~~~~~~
error NAM001 undefined pork.ozen:10:20-10:24 args=["beef", "Beef"]: beef is not defined; did you mean Beef?
--> pork.ozen:10
 |     let late = fry(beef, 1 min)
 |                    ^~~~
info ASM013 callForm pork.ozen:12:17-12:33 args=["fry(pork, 8 min)", "pork |> fry(8 min)"]: fry(pork, 8 min) is written in call form; write pork |> fry(8 min)
--> pork.ozen:12
 |     let fried = fry(pork, 8 min)
 |                 ^~~~~~~~~~~~~~~~
error TYP015 type pork.ozen:14:6-14:11 args=["Bool", "Quantity"]: The types differ (Bool and Quantity)
--> pork.ozen:14
 |   if 5 min {
 |      ^~~~~
result error errors=2 warnings=0 infos=2
```

The `else` branch is taken, and the first branch is still checked: `beef` is `undefined`, and
a quantity is no condition.

## Annotations

An annotation is `@NAME` or `@NAME(ARGUMENTS)` after the item it describes.
`ozen debug annotations` lists the built-in annotations with the places each can be attached
to. A statement is a `let` or an expression statement; an item is a dish inside `plate { ... }`
or `assemble { ... }`. An annotation in another place is `annotationTarget` (TYP017); a missing
or extra argument is `arity`, an unknown named argument `unknownArgument`, and a name that is
neither built in nor a `property` that names a serving annotation is `unknownAnnotation`
(NAM022).

| Annotation | Attached to | Meaning |
| --- | --- | --- |
| `@allow(NAME, ...)` | a declaration other than `package` and `import`, a statement, an item | hides the diagnostics it names inside the item |
| `@warn(NAME, ...)` | a declaration other than `package` and `import`, a statement, an item | makes them warnings |
| `@deny(NAME, ...)` | a declaration other than `package` and `import`, a statement, an item | makes them errors |
| `@expect(NAME, ...)` | a declaration other than `package` and `import`, a statement, an item | hides them, and is `expectUnfulfilled` (NAM018) when none of them occurs |
| `@unattended` | action, variant, `takes` line | the step needs no attention while it runs ([Defining actions](#defining-actions)) |
| `@source(...)` | `takes` line, field of `props` or `estimates`, `property`, action, variant, recipe, ingredient line, statement, plate | where a value comes from ([Defining actions](#defining-actions), [Records](#records)) |
| `@deprecated` | unit | using the unit is `deprecated` (PKG012) |
| `@needs(kitchen)` | field of a type | setting the field in an options block without a kitchen is `optionLevel` (TYP018), as `cleanup` of `Options` |
| `@group(NAME)` | `let` | the steps of the statement are shown under the heading `NAME` in the recipe; the checks do not change |
| `@useWithin(TIME)` | `let`, expression statement | each step that takes the value starts within `TIME` after the step that makes it ends; the schedule keeps to it, or reports `useWithinMissed` (SCH011) |
| `@sameVessel` | `let` | the step continues in the vessel that holds its input; a step that cannot is `annotationTarget` |
| `@newVessel` | `let` | the step takes another vessel, or the same one washed, instead of the one that holds its input |
| `@serveWithin(TIME)` | recipe, plate, item | the dish is served within `TIME` after it is done; the wait runs from when the dish is done to when serving finishes, and includes the plating time, or `serveWithinMissed` (SCH010) |
| `@keepWarm(on: KIND, max: TIME)` | recipe, plate, item | the dish is held on `KIND` (such as `Stove`) from when it is done until it is served, for at most `TIME`; `max` is optional |
| `@chilled` | recipe, plate, item | the dish is held in a `Fridge` until it is served |
| `@frozen` | recipe, plate, item | the dish is held in a `Freezer` until it is served |
| `@vessel(V or W)` | recipe | the vessel of the dish when a plate names none with `on`, and when the recipe is the entry |
| `@fixed` | rule | another rule after the same trait cannot replace it (`unwashedHazard` or `allergen`) |
| `@supplied(...)`, `@lines(...)`, `@notRecorded(...)` | see [Records](#records) | the marks of a record |
| `@cue` | enum | its values become cues for `until:` ([Records](#records)) |

`NAME` in `allow`, `warn`, `deny` and `expect` is a diagnostic name, a category (`LIN`), or a group:
`strict`, or a `property` made with `diagnostics(...)`. A code such as `LIN003` is
`unknownDiagnostic` (NAM017). The innermost annotation wins over the options and the flags
([Options and diners](#options-and-diners)), and the fixed diagnostics keep their severity
([Fixed diagnostics](#fixed-diagnostics)).

`property NAME = diagnostics(NAME, ...)` declares a group of diagnostics that `allow`, `warn`
and `deny` select by its name: `property loose = diagnostics(unended)` and `@allow(loose)`
hide `unended`. The std declares `strict` as `diagnostics(vagueAmount)`.

`@serveWithin`, `@keepWarm`, `@chilled` and `@frozen` are the serving annotations; each place
takes one of them, and a second is `duplicateArgument` ([Writing twice](#writing-twice)). On a recipe they apply where its dish is plated, and one on a plate or an
item replaces the recipe's. The wait of `@serveWithin` runs from when the dish is done to
when serving finishes, and the plating time is part of that wait. `@chilled` and `@frozen`
hold a food cold and do not chill it; a dish that must be served cold says so with `serve:`
([Dishes](#dishes)). A `property` whose value is a
serving annotation can be written as one: `std` has `@whileWarm`, `@piping` and
`@justBeforeServe`. With a kitchen, a held dish occupies its equipment in the schedule
(`hold` lines).

<!-- file: cream.ozen -->
```ozen
recipe layeredCream {
  ingredients {
    cream: 200 ml
  }
  let whipped = whip(cream) @useWithin(10 min)
  let rested = rest(whipped / 2, 20 min)
  let layered = mix([rested, whipped / 2])
}
```

<!-- run: ozen debug schedule -c 1 cream.ozen -->
```text
schedule layeredCream level=1 cooks=1
  0..360 (180) %2 whip by cook1
  360..1560 (1560) %3 rest unattended
  1560..1560 (1560) %4 combine unattended
  1560..1680 (1590) %5 mix by cook1
  total 1680
info ASM013 callForm cream.ozen:5:17-5:28 args=["whip(cream)", "cream |> whip"]: whip(cream) is written in call form; write cream |> whip
--> cream.ozen:5
 |   let whipped = whip(cream) @useWithin(10 min)
 |                 ^~~~~~~~~~~
warning SCH011 useWithinMissed cream.ozen:5:29-5:47 args=["whipped", "1200 s", "600 s"]: whipped waits 1200 s before it is used, over its limit of 600 s
--> cream.ozen:5
 |   let whipped = whip(cream) @useWithin(10 min)
 |                             ^~~~~~~~~~~~~~~~~~
info ASM013 callForm cream.ozen:6:16-6:41 args=["rest(whipped / 2, 20 min)", "whipped / 2 |> rest(20 min)"]: rest(whipped / 2, 20 min) is written in call form; write whipped / 2 |> rest(20 min)
--> cream.ozen:6
 |   let rested = rest(whipped / 2, 20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm cream.ozen:7:17-7:43 args=["mix([rested, whipped / 2])", "[rested, whipped / 2] |> mix"]: mix([rested, whipped / 2]) is written in call form; write [rested, whipped / 2] |> mix
--> cream.ozen:7
 |   let layered = mix([rested, whipped / 2])
 |                 ^~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=1 infos=3
```

The time of `@useWithin` runs from the end of the step that makes the value to the start of
each step that takes it, and the schedule delays the making step to keep it. A value that no
step takes has no limit. `@useWithin` does not change the IR. Here the mix waits for the cold
milk, so the whipping is put off to end 5 minutes before the mix starts; and the glass waits
in the freezer, as the plate's `@frozen` replaces the recipe's `@chilled`:

<!-- file: float.ozen -->
```ozen
recipe milkFloat @chilled {
  ingredients {
    milk: 300 ml
    cream: 100 ml
  }
  let cold = chill(milk, 40 min)
  let whipped = whip(cream) @useWithin(5 min)
  let topped = mix([cold, whipped])
}

menu tea(people: 1) {
  let float = make milkFloat
  serve main {
    plate perPerson on Glass { float } @frozen
  }
}

kitchen home {
  places {
    fridge: Fridge
    freezer: Freezer
  }
  tools {
    bowl: MixingBowl { count: 2 }
    whisk: Whisk
  }
  tableware {
    glass: Glass
  }
}
```

<!-- run: ozen debug schedule --entry tea -k home float.ozen -->
```text
schedule tea level=2 cooks=1
  0..2400 (2400) %2 chill unattended [fridge#1]
  1740..2100 (1920) %4 whip by cook1 [whisk#1, bowl#1]
  2400..2400 (2400) %5 combine unattended
  2400..2520 (2430) %6 mix by cook1 [bowl#1]
  2520..2580 (2538) %7 plate perPerson by cook1 [glass#1]
  2520..2580 hold float [freezer#1]
  serve main at 2580
  total 2580
info ASM013 callForm float.ozen:6:14-6:33 args=["chill(milk, 40 min)", "milk |> chill(40 min)"]: chill(milk, 40 min) is written in call form; write milk |> chill(40 min)
--> float.ozen:6
 |   let cold = chill(milk, 40 min)
 |              ^~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue float.ozen:7:17-7:28 args=["whip"]: The time to whip is a provisional value
--> float.ozen:7
 |   let whipped = whip(cream) @useWithin(5 min)
 |                 ^~~~~~~~~~~
info ASM013 callForm float.ozen:7:17-7:28 args=["whip(cream)", "cream |> whip"]: whip(cream) is written in call form; write cream |> whip
--> float.ozen:7
 |   let whipped = whip(cream) @useWithin(5 min)
 |                 ^~~~~~~~~~~
info ASM007 provisionalValue float.ozen:8:16-8:36 args=["mix"]: The time to mix is a provisional value
--> float.ozen:8
 |   let topped = mix([cold, whipped])
 |                ^~~~~~~~~~~~~~~~~~~~
info ASM013 callForm float.ozen:8:16-8:36 args=["mix([cold, whipped])", "[cold, whipped] |> mix"]: mix([cold, whipped]) is written in call form; write [cold, whipped] |> mix
--> float.ozen:8
 |   let topped = mix([cold, whipped])
 |                ^~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue float.ozen:14:5-14:47 args=["plate"]: The time to plate is a provisional value
--> float.ozen:14
 |     plate perPerson on Glass { float } @frozen
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=6
```

## Reserved words

These words cannot be names. A name spelled like one of them, such as a `let` named `quote`,
is `reservedWord` (SYN009), an error:

`and`, `assemble`, `branch`, `buy`, `check`, `choose`, `else`, `false`, `finer`, `for`,
`if`, `import`, `in`, `ingredients`, `let`, `local`, `macro`, `make`, `module`, `not`, `or`,
`package`, `parallel`, `phrases`, `quote`, `repeat`, `requires`, `serve`, `steps`, `takes`,
`true`, `uses`, `variant`, `where`.

Seven of them, `branch`, `for`, `macro`, `parallel`, `quote`, `requires` and `where`, are
reserved because they belonged to syntax that is removed ([Removed syntax](#removed-syntax));
no construct of the language uses them now. The others are words of the current syntax.

## Removed syntax

Some syntax of earlier versions of Ozen is gone. Each removed construct is the error `SYN018`
(`removedSyntax`), whose first argument is the word below and whose second is the
replacement. The parser skips the construct and goes on, so one run reports every place
to change. `branch`, `for`, `macro`, `parallel`, `quote`, `requires` and `where` stay
reserved ([Reserved words](#reserved-words)), and a name spelled like one of them is
`reservedWord`.

| Construct | Word | Replacement | Write instead |
| --- | --- | --- | --- |
| `parallel { branch a { ... } }` | `parallel` | `data flow` | the statements of each branch directly; the order of the steps comes from the values they use |
| `macro m(x) { quote { ... } }` | `macro` | `action with steps` | an action with `steps`, or a recipe and `make` |
| `quote { ... }` | `quote` | `action with steps` | the same |
| `$x` | `$` | `action with steps` | the same |
| `for x in xs { ... }` | `for` | `repeat` | `repeat N { ... }` |
| `action a(x: Food) -> x where x: Trait` | `where` | `Food<Trait>` | the trait in the parameter's type: `x: Food<Trait>` |
| `recipe r requires Oven { ... }` | `requires` | `uses` | nothing in the recipe; the `uses` of its actions give the equipment |
| `tool t { ... }` | `tool` | `kind` | `kind T : Tool` |
| `resource r` | `resource` | `kind` | a `kind`; `hands` is built in |
| `a <-> b` | `<->` | `none` | nothing; the operator had no meaning |
| `before any use` in a `rule` | `before any use` | `wash` | the case without a target: `rule r after Hazard: wash` |
| a `uses` line that ends with `for 2 min` | `uses for` | `takes` | `takes 2 min` on its own line |
| `steps { ... }` inside a `variant` | `steps in variant` | `takes` | the duration of the variant with `takes` |
| a `kitchen` declared with the type `Options` or a type that extends it | `kitchen : Options` | `options` | `options NAME { ... }`, or `options NAME : TYPE { ... }` for a type of one's own |
| `heating { ... }` inside `props` | `props.heating` | `estimates` | the section in `estimates { heating { ... } }` |
| `hardness: soft` inside `props` | `props.hardness` | `estimates` | the heating times in `estimates { heating { ... } }`, by which the estimates compare the order of adding |
| `takes heating(x, simmer, 2)` | `heating()` | `until:` | `until:` on the heating step, whose time the estimates give |
| `shape: whole` in a type, `axes: shape` | `shape` | `form, skin, shell` | the new axes: `form: whole`, `skin: removed`, `shell: intact`, `form: pieces(dice)`; a program's own `axis shape` stays its axis |
| `prep has washed` in a type, `axes: prep` | `prep` | `surface, hydration` | `surface has wet`, `hydration: soaked(30 min)`, `surface has coated(Salt)`; a program's own `axis prep` stays its axis |
| `ingredient Udon : Noodle, Allergen(wheat)` | `Trait(...)` | `Trait<...>` | the argument of a trait in angle brackets: `Allergen<wheat>` |
| `action cook(x: Food) -> CookedRice` | `conversion of one food` | `alias of a state` | an alias of a state and an effect: `alias CookedRice = Rice<doneness: done>`, `-> x<doneness: done>`; an output that names another type stays for an action with `combine: true` or `structural: true` and for one with two or more food parameters |
| `allow: ["vagueAmount"]` in an `options` block | `string in allow, warn, deny` | `a name` | the name without quotes: `allow: [vagueAmount]` |
| `toss(x)`, or `toss` after a pipe | `toss()` | `mix` | `mix(x)` |
| `safeDoneness: par` inside `props` | `props.safeDoneness` | `minDoneness` | the field `minDoneness: par`; an ingredient that writes neither is served safely at `done` when it is `Hazard` and at `raw` otherwise |
| `ingredient Nori : Vegetable, RawEdible`, a `trait`'s supertrait `RawEdible`, or `traits: RawEdible` in a part | `RawEdible` | `minDoneness: raw` | `minDoneness: raw` in the `props` of the ingredient or the part; `RawEdible` in `Food<RawEdible>` and in a `rule` stays, and holds for a food whose `minDoneness` is `raw` |
| `alias OnionSoup = Mixture<contains Onion>`, or an alias of `Assembly<...>` | `alias of a mixture` | `dish` | a dish whose `food` is the type, named after `->`: `dish OnionSoup { food: Mixture<contains Onion> }`; an alias of one food with states or parts, or of candidates, stays |

The forms of action definitions changed too, without a diagnostic of their own: a food
parameter is `x: Food<...>` instead of a one-letter type, the output names the parameter
(`-> x<...>`), and the duration is `takes`. A one-letter type that is not defined is
`undefined`. In `options`, the list of people is `diners` with `Diner { picks, allergies }`.

<!-- file: old.ozen -->
```ozen
action stew(x: Food) -> x<doneness: done> where x: Vegetable {
  uses HeatSource<stovetop>, Pot
  takes 10 min
}

recipe salad {
  ingredients {
    cabbage: 0.25 pcs
    carrot: 0.5 pcs
  }
  parallel {
    branch a { let cabbageCut = cabbage |> wash |> cut(julienne, 2 mm) }
    branch b { let carrotCut = carrot |> peel |> cut(julienne, 2 mm) }
  }
}
```

<!-- run: ozen check old.ozen -->
```text
error SYN018 removedSyntax old.ozen:1:43-1:48 args=["where", "Food<Trait>"]: where is no longer part of the language; use Food<Trait> instead
--> old.ozen:1
 | action stew(x: Food) -> x<doneness: done> where x: Vegetable {
 |                                           ^~~~~
error SYN018 removedSyntax old.ozen:11:3-11:11 args=["parallel", "data flow"]: parallel is no longer part of the language; use data flow instead
--> old.ozen:11
 |   parallel {
 |   ^~~~~~~~
result error errors=2 warnings=0 infos=0
```

<!-- file: old.ozen -->
```ozen
action stew(x: Food<Vegetable>) -> x<doneness: done> {
  uses HeatSource<stovetop>, Pot
  takes 10 min
}

recipe salad {
  ingredients {
    cabbage: 0.25 pcs
    carrot: 0.5 pcs
  }
  let cabbageCut = cabbage |> wash |> cut(julienne, 2 mm)
  let carrotCut = carrot |> peel |> cut(julienne, 2 mm)
  let mixed = mix([cabbageCut, carrotCut])
}
```

<!-- run: ozen check old.ozen -->
```text
info SCH009 criticalPath old.ozen:6:8-6:13 args=["480 s"]: The critical path is 480 s
--> old.ozen:6
 | recipe salad {
 |        ^~~~~
info ASM013 callForm old.ozen:13:15-13:43 args=["mix([cabbageCut, carrotCut])", "[cabbageCut, carrotCut] |> mix"]: mix([cabbageCut, carrotCut]) is written in call form; write [cabbageCut, carrotCut] |> mix
--> old.ozen:13
 |   let mixed = mix([cabbageCut, carrotCut])
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=2
```

## Checking

`ozen check FILE` prints one line per diagnostic and a result line, and exits 1 when there
is an error. `ozen check --format json FILE` prints the same as JSON, which is easier for
tools and agents to read. [diagnostics.md](diagnostics.md) lists every diagnostic.

A code starts with its category: `SYN` syntax, `NAM` names and imports, `TYP` types and
states, `LIN` amounts and ending values, `SAF` safety, `KIT` the kitchen, `SCH` the schedule,
`MAC` the limits of evaluation, `PKG` packages and files, `ASM` assumptions, `EST` the
estimates and `REC` records. `allow`, `warn` and `deny` select a whole category by its name:
`--warn LIN` makes every `LIN` diagnostic a warning ([Annotations](#annotations)).

The entry of a file is its only menu, or with no menu its only recipe; with several, a command
that needs one entry is `ambiguousEntry` (NAM009), and `--entry NAME` chooses. `ozen check`
without `--entry` checks every recipe and menu; with `--entry`, it checks the entry and what it
makes. Every definition is checked either way. Here `rice` is checked only without `--entry`,
and the action `rinse`, which has no time, both ways:

<!-- file: tea.ozen -->
```ozen
recipe tea {
  ingredients {
    water: 300 ml
  }
  let hot = water |> boilWater
}

recipe rice {
  ingredients {
    rice: 300 g
  }
  let washed = wash(rice)
}

action rinse(x: Food) -> x<surface has wet> {
  uses hands
}
```

<!-- run: ozen check --entry tea tea.ozen -->
```text
info ASM002 noPlating tea.ozen:1:8-1:11 args=["tea"]: tea has no plating, so it is scheduled only up to cooking
--> tea.ozen:1
 | recipe tea {
 |        ^~~
info ASM004 unlimitedEquipment tea.ozen:1:8-1:11: Without a kitchen, equipment and cooks were treated as unlimited
--> tea.ozen:1
 | recipe tea {
 |        ^~~
info SCH009 criticalPath tea.ozen:1:8-1:11 args=["600 s"]: The critical path is 600 s
--> tea.ozen:1
 | recipe tea {
 |        ^~~
info ASM007 provisionalValue tea.ozen:5:13-5:31 args=["boilWater"]: The time to boilWater is a provisional value
--> tea.ozen:5
 |   let hot = water |> boilWater
 |             ^~~~~~~~~~~~~~~~~~
error TYP032 durationMissing tea.ozen:15:8-15:13 args=["rinse"]: rinse has no duration; write it with takes (takes 5 min, or takes and the name of a parameter)
--> tea.ozen:15
 | action rinse(x: Food) -> x<surface has wet> {
 |        ^~~~~
result error errors=1 warnings=0 infos=4
```

<!-- run: ozen check tea.ozen -->
```text
info SCH009 criticalPath tea.ozen:1:8-1:11 args=["600 s"]: The critical path is 600 s
--> tea.ozen:1
 | recipe tea {
 |        ^~~
info SCH009 criticalPath tea.ozen:8:8-8:12 args=["180 s"]: The critical path is 180 s
--> tea.ozen:8
 | recipe rice {
 |        ^~~~
info ASM013 callForm tea.ozen:12:16-12:26 args=["wash(rice)", "rice |> wash"]: wash(rice) is written in call form; write rice |> wash
--> tea.ozen:12
 |   let washed = wash(rice)
 |                ^~~~~~~~~~
error SAF001 undercooked tea.ozen:12:16-12:26 args=["Rice", "raw"]: Rice is undercooked (raw)
--> tea.ozen:12
 |   let washed = wash(rice)
 |                ^~~~~~~~~~
error TYP032 durationMissing tea.ozen:15:8-15:13 args=["rinse"]: rinse has no duration; write it with takes (takes 5 min, or takes and the name of a parameter)
--> tea.ozen:15
 | action rinse(x: Food) -> x<surface has wet> {
 |        ^~~~~
result error errors=2 warnings=0 infos=3
```

Without `--entry`, `ozen check` and the modes of `ozen debug` that check take no entry, even
in a file of one recipe: each recipe and menu is judged on its own, `@vessel` plates nothing,
the `ASM` infos of an entry are not given, and the `entry` of the JSON is `null`. `ozen build`
and `ozen render` take the entry, as `--entry` does, and `ozen debug entry` prints it:

<!-- file: glass.ozen -->
```ozen
recipe tea @vessel(Glass) {
  ingredients {
    water: 300 ml
  }
  let hot = water |> boilWater
}
```

<!-- run: ozen check glass.ozen -->
```text
info SCH009 criticalPath glass.ozen:1:8-1:11 args=["600 s"]: The critical path is 600 s
--> glass.ozen:1
 | recipe tea @vessel(Glass) {
 |        ^~~
result ok errors=0 warnings=0 infos=1
```

<!-- run: ozen check --entry tea glass.ozen -->
```text
info ASM004 unlimitedEquipment glass.ozen:1:8-1:11: Without a kitchen, equipment and cooks were treated as unlimited
--> glass.ozen:1
 | recipe tea @vessel(Glass) {
 |        ^~~
info SCH009 criticalPath glass.ozen:1:8-1:11 args=["660 s"]: The critical path is 660 s
--> glass.ozen:1
 | recipe tea @vessel(Glass) {
 |        ^~~
info ASM007 provisionalValue glass.ozen:1:12-1:26 args=["plate"]: The time to plate is a provisional value
--> glass.ozen:1
 | recipe tea @vessel(Glass) {
 |            ^~~~~~~~~~~~~~
info ASM007 provisionalValue glass.ozen:5:13-5:31 args=["boilWater"]: The time to boilWater is a provisional value
--> glass.ozen:5
 |   let hot = water |> boilWater
 |             ^~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=4
```

The plate on the glass adds a minute to the critical path.

A diagnostic inside a recipe that a `make` evaluates ends with `via` and the place of each
`make` that led to it, innermost first (`related` in the JSON, as `kind: via`). With the same
severities, a kitchen or today's conditions only add diagnostics, but for the `ASM` infos,
`servingsUnknown` and `peopleCount`, which say what the deeper check no longer assumes.

The word `level` has two meanings in Ozen, and one it does not have. It is a kind of axis,
whose effects may lower a value (`axis temp : level { ... }`,
[Steps and states](#steps-and-states)). It is the depth of a check: level 0 checks a recipe
alone, level 1 adds today's conditions, and level 2 a kitchen with a full schedule
(`schedule lunch level=2`, [Kitchens and schedules](#kitchens-and-schedules)). It is never the
weight of a diagnostic: that is its **severity**, `error`, `warning` or `info`, which
`allow`, `warn`, `deny`, `--strict` and the annotations change
([Options and diners](#options-and-diners)).

`ozen debug MODE` prints what the compiler sees, for finding out why a check reports what it
does. Without `FILE`, a mode reads the package in the current folder.

| Mode | What it prints |
| --- | --- |
| `ast [--no-spans] [--rules] FILE` | the syntax tree of one file, without resolving names; `--rules` lists the grammar rules the file uses instead |
| `modules` | each module of the package with its file |
| `definitions [FILE]` | every definition, `std` and `estimates` included, as JSON |
| `steps [FILE]` | each recipe's steps as calls, with the type and amount of each result |
| `requires [FILE]` | the equipment each recipe needs |
| `ir [FILE]` | the IR: each step with its states, amounts, equipment and time |
| `schedule [FILE]` | the schedule, with a kitchen (`-k`) or without |
| `record [FILE]` | each slot of a recipe with its origin, and each source line ([Records](#records)) |
| `entry [--entry NAME] [FILE]` | the entry that render and bundle take, or the one a target or `--entry` names, which `check` then checks; `noEntry` (NAM010) or `ambiguousEntry` (NAM009) when there is none or several |
| `options [OPTIONS]` | the options block and the condition flags, each as an `options` block |
| `embedded-std` | the source of `std` built into `ozen` |
| `embedded-estimates` | the source of the package `estimates` built into `ozen` |
| `annotations` | each built-in annotation and its targets |
| `fields` | each field of each kind of declaration, with its type |
| `std-check` | the result of the definition checks over the embedded `std` |

### Writing twice

A key the writer chooses names one thing in its place: a field of a declaration or of one of
its sections (`name: value`, `name { ... }` and a bare `name` are one key), a key of a record
or of a construct (`Pot { count: 1 }`), an axis of type arguments (`Onion<doneness: raw>`), a
named argument of a call or of an annotation, a parameter, a name of `let (...)`, an
ingredients line, a `serve` block, a field of an options block, an entry of a kitchen, a field
of a type, a value of an enum or an axis, a `finer` line, the name of a `check`, a case of a
`rule` (its target, or the level without a target), a name an `import` brings, and an item of a list that means a set (`axes:`, an ingredient's `leaves:`,
`modes:`, `traits:`, the parents, `allow:`, `warn:`, `deny:`, `prefer:`, a diner's `allergies`
and `picks`, `smallTools`, the names of one `@allow`). Writing one twice in its place is
`duplicateArgument` (NAM014), an error at each occurrence after the first, which no option,
annotation or flag lowers ([Fixed diagnostics](#fixed-diagnostics)). Two `ingredients` blocks in one recipe are
written twice, as are two serving annotations on one place, or two of `@sameVessel` and
`@newVessel`; the other annotations are taken once on a place, but `@allow`, `@warn`, `@deny`,
`@expect`, `@source` and `@notRecorded`, which are written twice only with the same names or
positions. An action's variants and its `leaves:` lines are keyed by the variant's name and by
the dirt and its place. What is not a key may repeat: the items of a plate (each a use of a
value, `doubleUse` LIN001), the requirements of `uses`, a list given to a call, and the
positions inside one `@source`. A declaration written twice in a module stays
`duplicateDefinition` (NAM004), and a `let` that binds a name bound before, or a parameter and
an ingredients line of one name, `rebind` (NAM003).

<!-- file: twice.ozen -->
```ozen
kitchen home {
  tools {
    pot: Pot { count: 1, count: 3 }
  }
}
recipe tea {
  ingredients {
    water: 300 ml
  }
  let hot = water |> boilWater @useWithin(5 min) @useWithin(10 min)
}
```

<!-- run: ozen check twice.ozen -->
```text
error NAM014 duplicateArgument twice.ozen:3:26-3:34 args=["Pot", "count"]: count of Pot is written twice
--> twice.ozen:3
 |     pot: Pot { count: 1, count: 3 }
 |                          ^~~~~~~~
info SCH009 criticalPath twice.ozen:6:8-6:11 args=["600 s"]: The critical path is 600 s
--> twice.ozen:6
 | recipe tea {
 |        ^~~
error NAM014 duplicateArgument twice.ozen:10:50-10:68 args=["hot", "useWithin"]: useWithin of hot is written twice
--> twice.ozen:10
 |   let hot = water |> boilWater @useWithin(5 min) @useWithin(10 min)
 |                                                  ^~~~~~~~~~~~~~~~~~
result error errors=2 warnings=0 infos=1
```

### Fixed diagnostics

A fixed diagnostic keeps its severity. No `allow` or `warn`, as an annotation, a flag or a field
of the options, lowers or hides it, since a run that hid it could end `result ok` with a safety
check left unmade. An `allow` or a `warn` that names one, by its name, its category or
a group, is `fixedSeverity` (SAF002), an info, at the annotation or, for a flag or the options,
at the start of the first file the project loads. The fixed diagnostics are:

- every diagnostic of the categories `SAF`, `SYN` and `MAC`: a syntax error or a limit stops the
  checks or cuts them short, and `removedSyntax` (SYN018) leaves a removed form unread, so the
  checks they did not reach would be lost;
- `duplicateArgument` (NAM014), since the value written twice may be the one a safety check
  reads ([Writing twice](#writing-twice));
- `reservedName` (NAM024), a name of the compiler or of an ingredient of `std` taken by a
  definition outside `std` ([Definitions](#definitions));
- `safetyUnknown` (SAF008), `foodArithmetic` (TYP043) and `dependencyErrors` (PKG015), below;
- the diagnostics of the argument of the std's `Allergen` and of a diner's allergies
  ([Serving safely](#serving-safely)).

**Unknown material.** The safety checks read of a food its type, its traits, its allergen kinds,
its states and the dirt it leaves. A food whose type does not resolve (`pork: Prok 200 g`, an
implicit `prok: 200 g`, a dish's `food: Prok`) or whose declaration is broken is
`safetyUnknown` (SAF008), with the food and the code of the error behind it, at the ingredients
line, the `buy` or the dish's `food:` that names it, once per food. A declaration of kind
`ingredient`, `trait`, `kind`, `dirt` or `rule` is broken when a diagnostic that is an error by
default lies inside it, or names it as `duplicateDefinition` (NAM004); a food is broken when its
declaration is, or a trait or a kind it descends from, or a dirt its `leaves:` names. A warning or
an info breaks nothing, and neither does an error inside `estimates { ... }`, an
`extend ingredient` or the package `estimates`, nor an error of a step. A broken declaration that
no recipe uses gives no `safetyUnknown`, and the other safety checks of a broken food still run
with what is known. An options block with an error in `diners`, or in a field its type does not
have (a misspelt `diner:`), leaves the diners unknown: `safetyUnknown` names `diners`, at the
block's name.

**Arithmetic on foods.** `+` does not combine foods; `mix([a, b])` or another action does. An
operator (`+`, `-`, `*`, `/`, a comparison, `and`, `or`) with an operand that is a food, a list
or a choice is `foodArithmetic` (TYP043), with the operator and the kind of the left operand when
it is one of these, else of the right (`Food`, `List` or `Choice`). Its foods count as used, so
no `unended` follows, and its value is unknown. A food divided by a number or a quantity is a
share of it ([Conditions and repeats](#conditions-and-repeats)). Here the type `Prok` is
misspelt, `Ham` has a misspelt parent, and `+` would leave the raw ham out of the bowl:

<!-- file: fixed.ozen -->
```ozen
ingredient Ham : Meat, Hazzard {
  axes: doneness, form, surface, temp
}

recipe lunch {
  ingredients {
    pork: Prok 200 g
    ham: Ham 100 g
    rice: 200 g
  }
  let fried = fry(pork |> cut(dice, 10 mm), 5 min)
  let cooked = rice |> wash |> simmer(20 min)
  let bowl = mix([cooked + ham, fried])
}
```

<!-- run: ozen check fixed.ozen -->
```text
error NAM001 undefined fixed.ozen:1:24-1:31 args=["Hazzard", "Hazard"]: Hazzard is not defined; did you mean Hazard?
--> fixed.ozen:1
 | ingredient Ham : Meat, Hazzard {
 |                        ^~~~~~~
info SCH009 criticalPath fixed.ozen:5:8-5:13 args=["1380 s"]: The critical path is 1380 s
--> fixed.ozen:5
 | recipe lunch {
 |        ^~~~~
error SAF008 safetyUnknown fixed.ozen:7:5-7:21 args=["Prok", "NAM001"]: The safety of Prok cannot be checked because of the error NAM001; fix that error
--> fixed.ozen:7
 |     pork: Prok 200 g
 |     ^~~~~~~~~~~~~~~~
error NAM001 undefined fixed.ozen:7:11-7:15 args=["Prok"]: Prok is not defined
--> fixed.ozen:7
 |     pork: Prok 200 g
 |           ^~~~
error SAF008 safetyUnknown fixed.ozen:8:5-8:19 args=["Ham", "NAM001"]: The safety of Ham cannot be checked because of the error NAM001; fix that error
--> fixed.ozen:8
 |     ham: Ham 100 g
 |     ^~~~~~~~~~~~~~
info ASM013 callForm fixed.ozen:11:15-11:51 args=["fry(pork |> cut(dice, 10 mm), 5 min)", "pork |> cut(dice, 10 mm) |> fry(5 min)"]: fry(pork |> cut(dice, 10 mm), 5 min) is written in call form; write pork |> cut(dice, 10 mm) |> fry(5 min)
--> fixed.ozen:11
 |   let fried = fry(pork |> cut(dice, 10 mm), 5 min)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged fixed.ozen:12:16-12:46 args=["simmer", "Rice", "done"]: simmer is not checked against the estimates for Rice at done, for which they have no heating data; check that it is cooked through
--> fixed.ozen:12
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm fixed.ozen:13:14-13:40 args=["mix([cooked + ham, fried])", "[cooked + ham, fried] |> mix"]: mix([cooked + ham, fried]) is written in call form; write [cooked + ham, fried] |> mix
--> fixed.ozen:13
 |   let bowl = mix([cooked + ham, fried])
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP043 foodArithmetic fixed.ozen:13:19-13:31 args=["+", "Food"]: + does not combine foods; use mix([a, b]) or another action
--> fixed.ozen:13
 |   let bowl = mix([cooked + ham, fried])
 |                   ^~~~~~~~~~~~
estimates version=0.6.0 sources=
result error errors=5 warnings=0 infos=4
```

`--allow NAM` hides the two `undefined` but not what they leave unchecked, and `--allow TYP`
does not lower `foodArithmetic`:

<!-- run: ozen check --allow NAM --allow TYP fixed.ozen -->
```text
info SAF002 fixedSeverity fixed.ozen:1:1-1:1 args=["TYP"]: The severity of TYP cannot be changed
--> fixed.ozen:1
 | ingredient Ham : Meat, Hazzard {
 | ^
info SCH009 criticalPath fixed.ozen:5:8-5:13 args=["1380 s"]: The critical path is 1380 s
--> fixed.ozen:5
 | recipe lunch {
 |        ^~~~~
error SAF008 safetyUnknown fixed.ozen:7:5-7:21 args=["Prok", "NAM001"]: The safety of Prok cannot be checked because of the error NAM001; fix that error
--> fixed.ozen:7
 |     pork: Prok 200 g
 |     ^~~~~~~~~~~~~~~~
error SAF008 safetyUnknown fixed.ozen:8:5-8:19 args=["Ham", "NAM001"]: The safety of Ham cannot be checked because of the error NAM001; fix that error
--> fixed.ozen:8
 |     ham: Ham 100 g
 |     ^~~~~~~~~~~~~~
info ASM013 callForm fixed.ozen:11:15-11:51 args=["fry(pork |> cut(dice, 10 mm), 5 min)", "pork |> cut(dice, 10 mm) |> fry(5 min)"]: fry(pork |> cut(dice, 10 mm), 5 min) is written in call form; write pork |> cut(dice, 10 mm) |> fry(5 min)
--> fixed.ozen:11
 |   let fried = fry(pork |> cut(dice, 10 mm), 5 min)
 |               ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged fixed.ozen:12:16-12:46 args=["simmer", "Rice", "done"]: simmer is not checked against the estimates for Rice at done, for which they have no heating data; check that it is cooked through
--> fixed.ozen:12
 |   let cooked = rice |> wash |> simmer(20 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm fixed.ozen:13:14-13:40 args=["mix([cooked + ham, fried])", "[cooked + ham, fried] |> mix"]: mix([cooked + ham, fried]) is written in call form; write [cooked + ham, fried] |> mix
--> fixed.ozen:13
 |   let bowl = mix([cooked + ham, fried])
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP043 foodArithmetic fixed.ozen:13:19-13:31 args=["+", "Food"]: + does not combine foods; use mix([a, b]) or another action
--> fixed.ozen:13
 |   let bowl = mix([cooked + ham, fried])
 |                   ^~~~~~~~~~~~
estimates version=0.6.0 sources=
result error errors=3 warnings=0 infos=5
```

**Dependencies.** The diagnostics of a dependency's files are not shown to the project, but for
its `SAF` errors and its fixed errors. A dependency with at least one error gives the project one
line, `dependencyErrors` (PKG015), with the package and the number of its errors, at the entry of
`requires` that names it, or at the start of the project's `package.ozen` when another package
requires it. Each package counts its own errors as its own annotations leave them; the project's
flags and options change neither the count nor the line. `ozen check` in the dependency's folder
shows them. Here the dressing of `greens` is never used (`unended`):

<!-- file: package.ozen -->
```ozen
package home {
  version: "0.1.0"
  requires: {
    farm: "1.0"
  }
}
```

<!-- file: deps/farm/package.ozen -->
```ozen
package farm {
  version: "1.0.0"
}
```

<!-- file: deps/farm/greens.ozen -->
```ozen
recipe greens {
  ingredients {
    cabbage: 0.25 pcs
    dressing: 2 tbsp
  }
  let shredded = cabbage |> wash |> cut(julienne, 2 mm)
}
```

<!-- file: lunch.ozen -->
```ozen
import farm.greens.{greens}

menu lunch(people: 2) {
  let side = make greens
}
```

<!-- run: ozen check -->
```text
info SCH009 criticalPath lunch.ozen:3:6-3:11 args=["360 s"]: The critical path is 360 s
--> lunch.ozen:3
 | menu lunch(people: 2) {
 |      ^~~~~
error PKG015 dependencyErrors package.ozen:4:5-4:16 args=["farm", "1"]: The package farm has 1 errors; check it on its own (ozen check in its folder)
--> package.ozen:4
 |     farm: "1.0"
 |     ^~~~~~~~~~~
result error errors=1 warnings=0 infos=1
```

