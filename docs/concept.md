# Ozen: concept and direction

This document says why Ozen is as it is. The rules of the language, what a recipe may write
and what the compiler does with it, are in [reference/](../reference/README.md): the
language in [language.md](../reference/language.md), the estimates in
[estimates.md](../reference/estimates.md), every diagnostic in
[diagnostics.md](../reference/diagnostics.md), and the command in
[cli/README.md](../cli/README.md). Each part below links to the sections that hold its rules.
The examples are run by the gates, so their output is the output of the current `ozen`.

The language is named Ozen, from the Japanese word "ozendate", getting a meal ready; the app
is Ozendate, and a file ends in `.ozen`.

## What Ozen is, and for whom

Ozen is a language and a compiler that describe cooking steps with types, concurrency and the
limits of a kitchen, and compile them into steps with a schedule (the IR). The core of the
compiler is written once in C and runs on the Web, iOS, Android and Linux.

It is for people who love cooking and have some programming background. It is open source,
and one person drives it. Its goals:

- A recipe is a program that can be checked, not prose: a missing step, a wrong amount, a value
  forgotten or used twice, and food served raw are found before anyone cooks.
- The schedule of the work done at the same time is planned from the servings and the kitchen:
  the burners, the hands and the tools.
- Units, ingredients, actions and kinds of equipment are defined in the language, so a writer
  extends the vocabulary without changing the compiler.
- The result is a recipe page, a schedule and a shopping list in the reader's language.

## Settled policies

- One extension, `.ozen`, for every kind of file: the content says what a file declares, and
  folders show where it belongs. A whole cookbook can be one file, and splitting or merging
  files keeps the meaning.
- The keywords are English and ASCII; the names of ingredients and the comments are UTF-8. The
  phrases a reader sees come from phrase files, in any language.
- Only the mistakes that should be errors become types: quantities have dimensions, foods
  have states, and what a step uses is linear. What is used in calculations stays data.
- The writer says which steps are independent; whether they run at the same time is the
  scheduler's decision, from the kitchen and today's conditions.
- Compiling makes no machine code. It builds a checked graph of steps and returns it as data.
- The core is written once and stays behind a few calls of "text in, result out". It runs
  offline: libraries and extensions are shared as source files.
- Robots and other machines are later work; the IR leaves room for their attributes.

The code is MIT or Apache-2.0, the documents and samples CC BY 4.0, and the data of the food
composition tables follows its source's terms ([README.md](../README.md#license)). A recipe
written in Ozen, and the schedule and IR a build makes of it, belong to their writer.

Two things are called compiling, and they are apart. Developers and CI compile the core from C
into machine code. A user compiles a recipe: the app calls the core, which checks the recipe
and returns its schedule and IR as data. iOS allows no code generated on the device, and Ozen
generates none.

## Types: dimensions, states and lines

A recipe goes wrong in a few ways that a type can catch, and Ozen has one kind of type for
each ([Steps and states](../reference/language.md#steps-and-states),
[Ending values](../reference/language.md#ending-values)).

**Dimensions.** Mass, volume, length, time, temperature and counts are types, so a mass where
a time is asked is an error before it is a ruined pot. A mass and a volume convert only
through the density of the food, and a count through its weight per piece; fractions stay
exact. An amount that cannot be given a range is written `[any amount]`, and the group
`strict` makes it an error where a recipe must be exact.

<!-- file: soup.ozen -->
```ozen
recipe soup {
  ingredients {
    onion: 1 pcs
    water: 400 ml
  }
  let sliced = onion |> peel |> cut(slice, 3 mm)
  let soup = simmer([sliced, water], 10 g)
}
```

<!-- run: ozen check soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:1:8-1:12 args=["310 s"]: The critical path is 310 s
--> soup.ozen:1
 | recipe soup {
 |        ^~~~
info ASM013 callForm soup.ozen:7:14-7:43 args=["simmer([sliced, water], 10 g)", "[sliced, water] |> simmer(10 g)"]: simmer([sliced, water], 10 g) is written in call form; write [sliced, water] |> simmer(10 g)
--> soup.ozen:7
 |   let soup = simmer([sliced, water], 10 g)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP001 dimension soup.ozen:7:38-7:42 args=["Mass", "Time"]: The dimensions differ (Mass and Time)
--> soup.ozen:7
 |   let soup = simmer([sliced, water], 10 g)
 |                                      ^~~~
result error errors=1 warnings=0 infos=2
```

**States.** A food's state is a set of independent axes: doneness, browning, form, skin, shell,
surface, hydration and temperature. An action says which axes it needs and which it changes,
and leaves the others alone. One chain of states would grow with every combination, and could
not say "boil, then peel"; independent axes can. Heating and browning are apart, so a roast
browned outside and cooked slowly inside is easy to write. A step on a food in another state
is an error, so a forgotten `peel` is found:

<!-- file: soup.ozen -->
```ozen
recipe soup {
  ingredients {
    onion: 1 pcs
    water: 400 ml
  }
  let sliced = onion |> cut(slice, 3 mm)
  let soup = simmer([sliced, water], 10 min)
}
```

<!-- run: ozen check soup.ozen -->
```text
info SCH009 criticalPath soup.ozen:1:8-1:12 args=["780 s"]: The critical path is 780 s
--> soup.ozen:1
 | recipe soup {
 |        ^~~~
error TYP006 stateRequired soup.ozen:6:16-6:21 args=["cut", "x", "onion"]: onion is not in the state that cut needs for x
--> soup.ozen:6
 |   let sliced = onion |> cut(slice, 3 mm)
 |                ^~~~~
info ASM013 callForm soup.ozen:7:14-7:45 args=["simmer([sliced, water], 10 min)", "[sliced, water] |> simmer(10 min)"]: simmer([sliced, water], 10 min) is written in call form; write [sliced, water] |> simmer(10 min)
--> soup.ozen:7
 |   let soup = simmer([sliced, water], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=2
```

**Lines.** Every value ends exactly once: served, given to a step, stored or discarded. A food
used twice is an error, since the first step consumed it, and so is a food that never ends,
since throwing away a cooked pot or a cut of meat is almost always a mistake of writing. A
`let` binds once, which fits the same rule.

<!-- file: stew.ozen -->
```ozen
recipe stew {
  ingredients {
    pork: 200 g
    water: 600 ml
  }
  let browned = fry(pork, 5 min)
  let soup = simmer([browned, water], 30 min)
  let plate = mix([soup, browned])
}
```

<!-- run: ozen check stew.ozen -->
```text
info SCH009 criticalPath stew.ozen:1:8-1:12 args=["2220 s"]: The critical path is 2220 s
--> stew.ozen:1
 | recipe stew {
 |        ^~~~
info ASM013 callForm stew.ozen:6:17-6:33 args=["fry(pork, 5 min)", "pork |> fry(5 min)"]: fry(pork, 5 min) is written in call form; write pork |> fry(5 min)
--> stew.ozen:6
 |   let browned = fry(pork, 5 min)
 |                 ^~~~~~~~~~~~~~~~
info ASM013 callForm stew.ozen:7:14-7:46 args=["simmer([browned, water], 30 min)", "[browned, water] |> simmer(30 min)"]: simmer([browned, water], 30 min) is written in call form; write [browned, water] |> simmer(30 min)
--> stew.ozen:7
 |   let soup = simmer([browned, water], 30 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm stew.ozen:8:15-8:35 args=["mix([soup, browned])", "[soup, browned] |> mix"]: mix([soup, browned]) is written in call form; write [soup, browned] |> mix
--> stew.ozen:8
 |   let plate = mix([soup, browned])
 |               ^~~~~~~~~~~~~~~~~~~~
error LIN001 doubleUse stew.ozen:8:26-8:33 args=["browned"] firstUse stew.ozen:7:22-7:29: browned is used twice
--> stew.ozen:8
 |   let plate = mix([soup, browned])
 |                          ^~~~~~~
result error errors=1 warnings=0 infos=4
```

The kind of a food, onion or carrot, is a type; a category, such as peelable or root
vegetable, is a trait, so an action is written once for every food that has it; the state is
the axes; and density, weight per piece and the data of the estimates are properties, read for
amounts and estimates but never deciding a type
([Definitions](../reference/language.md#definitions)). A union alias accepts only what holds for
every food it names, so a check stays safe when the cut bought is not known. There is no
overloading: a diagnostic, a schedule and a phrase each name one definition, so two actions of
one name would have to be told apart everywhere.

## Serving safely

Serving raw pork is not a matter of taste, and Ozen checks it as it checks a type. Each food
has the lowest doneness at which it may be served, and a plate below it is an error; between
the lowest and done it is a warning. A carrot that still has soil on it is found the same way.
The diagnostics of safety keep their severity: no option, annotation or dependency lowers them
([Serving safely](../reference/language.md#serving-safely),
[Annotations](../reference/language.md#annotations)).

<!-- file: shabu.ozen -->
```ozen
recipe shabu {
  ingredients {
    pork: 200 g
  }
  let sliced = pork |> cut(slice, 2 mm)
}
```

<!-- run: ozen check shabu.ozen -->
```text
info SCH009 criticalPath shabu.ozen:1:8-1:13 args=["180 s"]: The critical path is 180 s
--> shabu.ozen:1
 | recipe shabu {
 |        ^~~~~
error SAF001 undercooked shabu.ozen:5:16-5:40 args=["Pork", "raw"]: Pork is undercooked (raw)
--> shabu.ozen:5
 |   let sliced = pork |> cut(slice, 2 mm)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~
result error errors=1 warnings=0 infos=1
```

A mixture keeps each food's state: a step on it changes each food that has the axis, and a
plate checks each food, so chicken cooked first and egg added late are judged apart. A food
made of others keeps their allergens, and a plate checks every diner's allergies against them.

## The kitchen and today's conditions are given apart

A recipe says what it needs: a heat source on the stovetop, a pot, hands. A kitchen says what
there is: the burners, the pots, the tableware; it rarely changes. Today's conditions say who
cooks, for how many, when to serve and who eats what; they change every time. If the kitchen
or the cooks were written in the recipe, it would work only in its writer's kitchen on one
day. Compiling is recipe, kitchen and conditions in, schedule out, so one recipe serves every
kitchen ([Kitchens and schedules](../reference/language.md#kitchens-and-schedules),
[Options and diners](../reference/language.md#options-and-diners)).

The check deepens with what is given ([Check levels](../cli/README.md#check-levels)): a
recipe alone is level 0, with today's conditions level 1, and with a kitchen a full schedule
at level 2. A writer checks with what they have, and what is missing is reported as an
assumption, not guessed in silence. A deeper check only adds constraints, so it never hides
an earlier error. There is no default kitchen and no default conditions: a reader's schedule
never uses the writer's kitchen without saying so. A kitchen is checked as a type too, and an
action asks for capabilities, not for named tools, so a new appliance works with the actions
that exist once its kind says what it can do.

Without a kitchen, the same recipe assumes enough of everything and cooks the rice in the
microwave, the variant that ends first; with a kitchen of one burner and no microwave, the
rice cooks in a pot on that burner, and the cook stays with it:

<!-- file: dinner.ozen -->
```ozen
recipe dinner(servings: 2) {
  ingredients {
    rice: 300 g
    riceWater: Water 360 ml
    dashi: 600 ml
    tofu: Tofu 150 g
  }
  let cooked = rice |> wash |> soak(30 min) |> cookRice(riceWater)
  let soup = simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)
  let meal = [cooked, soup]
}

kitchen home {
  places {
    stove: IHStove { burners: 1 }
  }
  tools {
    board: CuttingBoard
    knife: Knife
    pot: Pot { count: 2 }
  }
}
```

<!-- run: ozen debug schedule dinner.ozen -->
```text
schedule dinner level=0
  0..180 (60) %2 wash
  0..180 (60) %7 cut
  180..1980 (1980) %3 soak
  180..180 (180) %9 combine
  180..780 (780) %10 simmer
  1980..3180 (2880) %5 cookRice/microwave
  total 3180
info SCH009 criticalPath dinner.ozen:1:8-1:14 args=["3180 s"]: The critical path is 3180 s
--> dinner.ozen:1
 | recipe dinner(servings: 2) {
 |        ^~~~~~
info SCH003 variantChosen dinner.ozen:8:16-8:67 args=["cookRice", "microwave", "cooker", "earlier"]: cookRice uses microwave (it finishes earlier than cooker)
--> dinner.ozen:8
 |   let cooked = rice |> wash |> soak(30 min) |> cookRice(riceWater)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm dinner.ozen:9:14-9:63 args=["simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)", "[dashi, tofu |> cut(dice, 15 mm)] |> simmer(10 min)"]: simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min) is written in call form; write [dashi, tofu |> cut(dice, 15 mm)] |> simmer(10 min)
--> dinner.ozen:9
 |   let soup = simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged dinner.ozen:9:14-9:63 args=["simmer", "Dashi", "done"]: simmer is not checked against the estimates for Dashi at done, for which they have no heating data; check that it is cooked through
--> dinner.ozen:9
 |   let soup = simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged dinner.ozen:9:14-9:63 args=["simmer", "Tofu", "done"]: simmer is not checked against the estimates for Tofu at done, for which they have no heating data; check that it is cooked through
--> dinner.ozen:9
 |   let soup = simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=5
```

<!-- run: ozen debug schedule -k home dinner.ozen -->
```text
schedule dinner level=2 cooks=1
  0..180 (60) %2 wash by cook1 [sink#1]
  180..1980 (1980) %3 soak unattended [pot#1]
  180..360 (240) %7 cut by cook1 [counter#1, board#1, knife#1]
  360..360 (360) %9 combine unattended
  360..960 (960) %10 simmer unattended [stove#1, pot#2]
  1980..4080 (3480) %5 cookRice/pot by cook1 [stove#1, pot#1]
  total 4080
info SCH003 variantChosen dinner.ozen:8:16-8:67 args=["cookRice", "pot", "cooker", "unavailable"]: cookRice uses pot (cooker is not available)
--> dinner.ozen:8
 |   let cooked = rice |> wash |> soak(30 min) |> cookRice(riceWater)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm dinner.ozen:9:14-9:63 args=["simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)", "[dashi, tofu |> cut(dice, 15 mm)] |> simmer(10 min)"]: simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min) is written in call form; write [dashi, tofu |> cut(dice, 15 mm)] |> simmer(10 min)
--> dinner.ozen:9
 |   let soup = simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged dinner.ozen:9:14-9:63 args=["simmer", "Dashi", "done"]: simmer is not checked against the estimates for Dashi at done, for which they have no heating data; check that it is cooked through
--> dinner.ozen:9
 |   let soup = simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info EST016 heatingNotJudged dinner.ozen:9:14-9:63 args=["simmer", "Tofu", "done"]: simmer is not checked against the estimates for Tofu at done, for which they have no heating data; check that it is cooked through
--> dinner.ozen:9
 |   let soup = simmer([dashi, tofu |> cut(dice, 15 mm)], 10 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
estimates version=0.6.0 sources=
result ok errors=0 warnings=0 infos=4
```

## Steps are a graph, and the core schedules them

The writer says what each step takes, and nothing about when it runs. Steps that do not use
each other's values are independent, and how many run at once depends on the kitchen and the
cooks, which differ every time; an order written in the recipe would build one kitchen's
sequence into it. The core plans the schedule with a deterministic list scheduler: no
threads and no solver, so every platform gives the same schedule, at once. An exact
optimizer would take an unknown time and is hard to keep deterministic, and at the size of a
home meal a light repacking is enough
([Planning the schedule](../reference/language.md#planning-the-schedule)).

Washing up is part of the plan. Whether a board must be washed depends on what it cut before,
as the setup time between jobs does in a factory's schedule, so the washing and the choice
among an action's variants are made while scheduling and are not in the IR. One IR then serves
every kitchen and every number of cooks. The kitchen is counted, not drawn: positions, areas
and paths would cost the writer more than they add.

## A dish is a type

A recipe's result has the type of the food it makes, so `make` and `buy` can take each other's
place and recipes compose like functions. A `dish` says once what every recipe of that dish
must give, so a recipe that drifts from it is found; the label, not the type, tells two dishes
apart on the table ([Dishes](../reference/language.md#dishes),
[Menus and serving](../reference/language.md#menus-and-serving)). A dish holds only what the
steps record: "still hot when served" would need a model of cooling, which belongs to the
estimates, not to the language.

The menu, one meal, is what is compiled: the competition for burners, pots and the sink
appears only when the dishes are made together, and one dish compiles differently in two
menus. The courses of a meal are waves of serving, not a pace: how fast people eat is not
known when the meal is compiled.

## The estimates are outside the language

The language holds what has one meaning, one check and one place: values as written, data,
declared results and their arithmetic. A model that predicts a state from a time, a size or a
temperature, such as heating, evaporation or the order of adding, is an estimate. It changes
only its own diagnostics and the times, and never decides a type or whether a recipe has an
error, so a better model never turns a correct recipe into a wrong one
([estimates.md](../reference/estimates.md)).

## The core ends at the IR

The core parses, evaluates, checks, schedules and returns the IR, the schedule and the
diagnostics, each a code with its arguments and its place. It knows no phrase. The recipe
text, the schedule table, the HTML and the settings form are made by the renderer, outside the
core, from that data and from phrase files ([renderers/README.md](../renderers/README.md)).
The words depend on the reader's language, region and layout; kept out of the core, one core
serves every app, and a translation is a change of a phrase file, not of code. Walking a
project and writing files is the command's work, not the core's, so the core reads no file.

## One C core on every platform

A C ABI is the thinnest bridge to Swift, to the JVM and to WebAssembly, so each platform calls
the same core and gets the same result: amounts are exact fractions, and the core does no
I/O. The public boundary is a few calls of text in and result out, with no global state, so
the wrappers stay small, and the core can be rewritten in another language without touching
a platform. C has no exhaustiveness check and no memory safety, so the core uses one arena with
references by index, and CI runs sanitizers and fuzzing from the start. A user who writes
recipes builds nothing: the releases ship the built libraries.

## A recipe from a stranger is safe to check

Recipes and libraries come from other people, and a check must be safe on any of them. The
core only reads text and returns data: evaluation is pure, always ends, and is bounded by
limits on the size of the input, the depth, the nodes and the steps. The literal forms are fixed, so a file cannot
change the parser, and blocks are braces, so a paste cannot change the meaning. Extensions are
source, never code. `std` cannot be replaced by a shared file, and a kitchen or conditions in a
shared file are not used unless named. Every node has a span, diagnostics are collected and
returned together, and a check never stops halfway.

## Diagnostics

A diagnostic has a code and a name; its severity is not part of its code, since a project
may change it. The question that sets a default severity: would the cook be in trouble if they
went on as written? A narrower place wins, since an annotation written where it applies says
the most specific intent, and an expectation that no longer holds is reported, so silenced
diagnostics do not pile up. A dependency's diagnostics are not shown, but its safety errors
are: safety comes before quiet ([Annotations](../reference/language.md#annotations),
[Checking](../reference/language.md#checking)).

## Files and packages

A package's manifest is written in Ozen, so there is no second format. Dependencies are
copied into the project, which keeps the work offline and fixes the version by the copy;
version ranges are not worth their cost at this scale. A definition can be `local` to its
module, an import names what it takes, and a name imported twice is an error only where it is
used, so the writer of a library can rename a helper without breaking its users, and two
imports never clash in silence. A recipe shared with someone becomes one file, a bundle, that
keeps its modules apart
([Files, packages and imports](../reference/language.md#files-packages-and-imports),
[Bundles](../cli/README.md#bundles)).

## Prior work

Almost every part of Ozen has been done before: scheduling several dishes with a kitchen's
equipment and people in mind, washing included, has been studied for more than ten years.
What is new is the combination: the parts in one statically checked language whose vocabulary
its writers extend, with a check that deepens as the kitchen and the conditions are given.
[prior-work.md](prior-work.md) compares it with the existing work and lists the cautions.

## What is in, and what is out

In: the language, its checks, the scheduler with washing up, plating, menus and their courses,
the kitchen and today's conditions, packages and bundles, the standard library, the renderer
and the settings forms, and the builds for every platform. Later: robots and other machines,
deep integration with an OS, editors (a language server, highlighting) and a block editor,
which the syntax tree as the source of truth leaves room for.

Not goals: compiling C or machine code on the device; anything that needs a network; a
general-purpose language; drying, positions and paths in the kitchen; plans of many days,
courses within courses, pacing by plate and cooking at the table; warming dishes and the look
of a plate; and an importer or exporter of Cooklang, unless the need is clear.

## Risks

- Bugs in the evaluator, written in C: an arena and discipline, sanitizers and fuzzing from
  the start, and a C ABI behind which the core can be replaced.
- Errors from expanded definitions that are hard to read: a span on every node, with the trail
  of the expansion.
- States so fine that writing is a chore: independent axes instead of every combination, and
  defaults for what a food starts as.
- Results that differ by platform: exact fractions, no floating point.
- A shared recipe or library made to attack: limits, a pure core, and fuzzing.
- A vocabulary split, every writer defining their own: a standard library as the common base,
  extensions of it encouraged, and namespaces, imports and overrides to manage clashes.
- A scheduler made complex by washing up: washing treated as the setup time between steps,
  and designed with its vocabulary from the start.

