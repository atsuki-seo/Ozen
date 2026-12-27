# The `ozen` command

`cli/` is the `ozen` command. It reads the files, calls the compiler in
[`core/`](../core/README.md), and prints or writes the result. `ozen render` passes the result to
the [renderer](../renderers/README.md) through node.

## Commands

```
ozen init [DIR] [--name NAME]                        # a new cookbook: package.ozen and AGENTS.md
ozen check [OPTIONS] [ENTRY|FILE]                    # diagnostics (--format text|json|sarif)
ozen build [OPTIONS] [ENTRY|FILE...]                 # every entry into out/
ozen render [OPTIONS] [ENTRY|FILE]                   # text or HTML through the renderer
ozen bundle [ENTRY|DIR] [-o FILE]                    # one shareable file
ozen unbundle FILE [-o DIR]                          # back to module files
ozen fix [FILE]                                      # apply each unique non-safety fix
ozen explain CODE|NAME                               # a diagnostic with a bad and a fixed example
ozen doc [NAME]                                      # a std definition, or every name
ozen fmt FILE                                        # rewrite FILE in subject-first form
ozen diff FILE1 FILE2                                # the steps that differ between two files
ozen new recipe|menu|kitchen NAME                    # one recipe, menu or kitchen file
ozen debug ast [--no-spans] [--rules] FILE           # the syntax tree of one file
ozen debug modules                                   # each module with its file
ozen debug definitions [FILE]                        # every definition, as JSON
ozen debug steps|requires|ir|schedule|record [FILE]  # what the check sees, one view each
ozen debug entry [--entry NAME] [FILE]               # the entry a command takes
ozen debug options [OPTIONS]                         # the options block and the condition flags
ozen debug embedded-std                              # the source of std built into ozen
ozen debug embedded-estimates                        # the source of the package estimates built into ozen
ozen debug annotations                               # each built-in annotation and its targets
ozen debug fields                                    # each field of each kind of declaration, with its type
ozen debug std-check                                 # the definition checks over the embedded std
ozen --version                                       # the version
ozen --help                                          # this usage
```

The modes of `ozen debug` are described in [Checking](../reference/language.md#checking).
`ozen --help` (or `-h`) prints this usage to standard output and exits 0, wherever it stands
among the arguments; a command it does not know prints the usage to standard error and exits 2.
`ozen --version` prints `ozen` and the version, and takes no other argument.

What is written on the command line is read or refused, never dropped. Before it reads a file,
the command exits 2 with a `cli:` line for:

- a flag given twice, in its long or short form (`cli: --entry given twice`). `--allow`,
  `--warn` and `--deny` take one diagnostic each and may be repeated, but a diagnostic is given
  once over the three (`cli: criticalPath given to --deny and --allow`);
- a valued flag that ends the line or is followed by a flag (`cli: --entry needs a value`), an
  empty value or an empty item of a list (`cli: --emit names nothing`), and an item of a list
  named twice (`cli: --emit names ir twice`);
- a flag the command does not read (`cli: --format applies to check, build and debug schedule
  only`). The flags `--kind`, `--lang`, `--dialect` and `--stage` belong to `render`, and
  `--output` (`-o`) to `render`, `bundle` and `unbundle`. Three flags are read only in some
  forms: `build` takes `--format sarif` only and `debug schedule` `--format text` or `json`;
  `--emit` applies to `check --format json` only; and `--fixes` is refused with
  `check --format json` and `--format sarif`.

A long option is written whole: `--kit` is an unknown option, not `--kitchen`, and exits 2.

An entry is a `recipe` or a `menu` of the project's own modules. A target `ENTRY` names one as
a module path (`menus.dinner`: the one entry of that module) or a module path and the name of
an entry in it (`menus.meals.lunch`); inside a package, a `FILE` names its module the same way,
and outside a package a `FILE` is the whole project. `--entry NAME` names an entry by its name or
by `MODULE.NAME`, and beside a target it chooses among the target's entries; `FILE:NAME` is
refused with exit 2. Without a target or `--entry`, `ozen check` and the modes of `ozen debug`
that check read every recipe and menu, while `ozen render`, `ozen bundle` and `ozen debug entry`
take the only menu, or with no menu the only recipe. Every command finds an entry the same way:
a target or an `--entry` that names no entry is `noEntry` (NAM010), and one that names several
is `ambiguousEntry` (NAM009) with each `MODULE.NAME`, printed as the result of the command in its
format with exit 1. With this package, `ozen check nosuch` prints:

<!-- file: package.ozen -->
```ozen
package kitchenBook {
  version: "0.1.0"
}
```

<!-- file: menus/meals.ozen -->
```ozen
recipe rice {
  ingredients {
    rice: 300 g
  }
  let washed = wash(rice)
  let cooked = simmer(washed, 20 min)
}

recipe tea {
  ingredients {
    water: 300 ml
  }
  let tea = water |> boilWater
}
```

<!-- run: ozen check nosuch -->
```text
error NAM010 noEntry menus/meals.ozen:1:1-1:1 args=["nosuch"]: There is no menu or recipe to use as the entry
--> menus/meals.ozen:1
 | recipe rice {
 | ^
result error errors=1 warnings=0 infos=0
```

`ozen check menus.meals` is `ambiguousEntry` with `menus.meals.rice` and `menus.meals.tea`, and
`ozen check menus.meals.tea` checks `tea`.

Without a target, `ozen check` and `ozen build` read the package in the current folder, and a
folder or a module path as the target of `ozen build` builds the entries in it, in the order of
their module names; `ozen build --entry NAME` builds that entry only. A module that holds only
definitions is checked and builds nothing.
`ozen build` empties `out/` and writes, for each entry, `out/MODULE/` (with `ENTRY/` below it
when the module has several entries) holding `schedule.json`, `ir.txt` and `diagnostics.json`,
and `out/index.json` lists the entries with their status. It goes on after an entry that
fails, ends with `build: N entries, M passed`, and exits 1 when any entry has an error.

A cookbook written from a source can be checked as a record: `--record` (or `record: on` in
`package.ozen`) turns on the record checks, which ask every ingredient line and step for its
position in the source (see [Records](../reference/language.md#records)). `ozen debug record`
prints each slot of a recipe with its origin and positions, and `ozen check --format json
--emit record` adds the same as the `record` section of the result JSON.

`ozen init` starts a cookbook in `DIR` (created if missing) or in the current folder. The
package name is the folder's name, or `NAME`. It writes `package.ozen` and an `AGENTS.md`
that points AI agents to the [guide](../reference/ai-guide.md) of the installed version (the text of
[agents-template.md](agents-template.md), built into `ozen`), and it never overwrites either file.

## Check levels

A kitchen spec (`-k`, `--kitchen`) and today's conditions (`--options`, or `-s`
`--servings`, `-c` `--cooks`, `-t` `--serve-at`) deepen the check from a recipe alone (level 0) to today's conditions (level 1) and a kitchen with a
full schedule (level 2).
For example, with these two files:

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

menu lunch(people: 2) {
  let soupPot = make soup
  serve main {
    plate perPerson on SoupBowl { soupPot }
  }
}
```

<!-- file: kitchen.ozen -->
```ozen
kitchen home {
  places {
    stove: IHStove { burners: 2 }
  }
  tools {
    board: CuttingBoard
    knife: Knife
    peeler: Peeler
    pot: Pot
  }
  tableware {
    bowl: SoupBowl { count: 2 }
  }
}
```

`ozen debug schedule --entry lunch -k kitchen.ozen soup.ozen` prints the schedule:

<!-- run: ozen debug schedule --entry lunch -k kitchen.ozen soup.ozen -->
```text
schedule lunch level=2 cooks=1
  0..120 (60) %2 peel by cook1 [counter#1]
  120..240 (180) %5 peel by cook1 [counter#1]
  240..420 (300) %6 cut by cook1 [counter#1, board#1, knife#1]
  420..600 (480) %3 cut by cook1 [counter#1, board#1, knife#1]
  600..600 (600) %8 combine unattended
  600..1500 (1500) %9 simmer unattended [stove#1, pot#1]
  1500..1560 (1518) %10 plate perPerson by cook1 [bowl#1, bowl#2]
  serve main at 1560
  total 1560
info ASM007 provisionalValue soup.ozen:7:18-7:31 args=["peel"]: The time to peel is a provisional value
--> soup.ozen:7
 |   let onionCut = onion |> peel |> cut(slice, 3 mm)
 |                  ^~~~~~~~~~~~~
info ASM007 provisionalValue soup.ozen:8:19-8:56 args=["cut"]: The time to cut is a provisional value
--> soup.ozen:8
 |   let carrotCut = carrot |> peel |> cut(rollCut, 20 mm)
 |                   ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM013 callForm soup.ozen:9:14-9:58 args=["simmer([water, onionCut, carrotCut], 15 min)", "[water, onionCut, carrotCut] |> simmer(15 min)"]: simmer([water, onionCut, carrotCut], 15 min) is written in call form; write [water, onionCut, carrotCut] |> simmer(15 min)
--> soup.ozen:9
 |   let soup = simmer([water, onionCut, carrotCut], 15 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue soup.ozen:15:5-15:44 args=["plate"]: The time to plate is a provisional value
--> soup.ozen:15
 |     plate perPerson on SoupBowl { soupPot }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=4
```

Times are in seconds. Each step line shows start..end, the earliest end (the start and the
shortest time) in parentheses, the step, the cook (or `unattended`), and the equipment.
At level 0 the schedule assumes as many cooks as the steps need, and its lines name no cook:
`ozen debug schedule --entry lunch soup.ozen` peels the onion and the carrot at once.

<!-- run: ozen debug schedule --entry lunch soup.ozen -->
```text
schedule lunch level=0
  0..120 (60) %2 peel
  0..120 (60) %5 peel
  120..300 (180) %3 cut
  120..300 (180) %6 cut
  300..300 (300) %8 combine
  300..1200 (1200) %9 simmer
  1200..1260 (1218) %10 plate perPerson
  serve main at 1260
  total 1260
info ASM007 provisionalValue soup.ozen:7:18-7:51 args=["cut"]: The time to cut is a provisional value
--> soup.ozen:7
 |   let onionCut = onion |> peel |> cut(slice, 3 mm)
 |                  ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM007 provisionalValue soup.ozen:7:18-7:31 args=["peel"]: The time to peel is a provisional value
--> soup.ozen:7
 |   let onionCut = onion |> peel |> cut(slice, 3 mm)
 |                  ^~~~~~~~~~~~~
info ASM013 callForm soup.ozen:9:14-9:58 args=["simmer([water, onionCut, carrotCut], 15 min)", "[water, onionCut, carrotCut] |> simmer(15 min)"]: simmer([water, onionCut, carrotCut], 15 min) is written in call form; write [water, onionCut, carrotCut] |> simmer(15 min)
--> soup.ozen:9
 |   let soup = simmer([water, onionCut, carrotCut], 15 min)
 |              ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
info ASM004 unlimitedEquipment soup.ozen:12:6-12:11: Without a kitchen, equipment and cooks were treated as unlimited
--> soup.ozen:12
 | menu lunch(people: 2) {
 |      ^~~~~
info SCH009 criticalPath soup.ozen:12:6-12:11 args=["1260 s"]: The critical path is 1260 s
--> soup.ozen:12
 | menu lunch(people: 2) {
 |      ^~~~~
info ASM007 provisionalValue soup.ozen:15:5-15:44 args=["plate"]: The time to plate is a provisional value
--> soup.ozen:15
 |     plate perPerson on SoupBowl { soupPot }
 |     ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=6
```

`-k NAME` looks for the kitchen of that name among the declarations of the whole package,
`local` ones included, when the target is a module path or is not given, and among those of
the file when the target is a `FILE`. A name that matches no kitchen, or more than one, exits 2
(`cli: kitchen not found: NAME`, `cli: kitchen is ambiguous: NAME (FILE, FILE)`).

Today's conditions are an `options` block, with the fields of `type Options` in `std`:

<!-- file: options.ozen -->
```ozen
options today {
  cleanup: afterMeal
  diners: [Diner { allergies: [egg] }, Diner { }]
}
```

`--options today` looks for the block of that name where `-k NAME` looks for a kitchen, with the
same errors (`cli: options not found: NAME`, `cli: options are ambiguous: NAME (FILE, FILE)`),
and `--options options.ozen` reads it from a file; only the block named is read. `-s`, `-c`,
`-t`, `--cleanup`, `--prefer`, `--strict`, and `--estimates` replace the same field of the block,
and `--allow`, `--warn`, and `--deny` apply after its lists. `ozen debug options` prints the
block and the condition flags, each as an `options` block.

`--estimates on|off` (the field `estimates`, `on` by default) runs or skips the estimates
stage, which reads the package `estimates`. With it off, the checks of the language report the
same, and `check`, `build`, and `render` record `"on": false` in the `estimates` field of the
result JSON.

## Output flags

`--format text|json|sarif` chooses the form of the diagnostics of `check`: one line each and a
result line (the default), the result JSON, or SARIF. `ozen build --format sarif` also writes
`diagnostics.sarif` beside each entry's `diagnostics.json`, and takes no other value;
`ozen debug schedule --format json` prints the schedule as JSON, and `debug schedule` takes
`text` and `json` only.

`out/index.json` follows [`schemas/index.schema.json`](../schemas/index.schema.json)
(`schemaVersion` 1): `entries` lists each entry built with its `module`, `entry`, `status`
(`ok` or `error`), the counts `errors`, `warnings` and `infos`, and `dir`, its folder under
`out/`.

The result JSON follows [`schemas/result.schema.json`](../schemas/result.schema.json)
(`schemaVersion` 3). It has no floating-point number: a quantity is `{value, unit}`, and a
value that can be a fraction, such as an amount or a time, is an exact fraction `{num, den}` or a
range `{lo, hi}` of two. Each node of the IR has an integer `id`, and its `inputs` name other
nodes by that `id`. Each diagnostic has `code`, `name`, `category`, `severity` (after `--allow`,
`--warn` and `--deny`), `defaultSeverity`, `span` (the index of its file in `files`, and the
start and end), `args`, `related` (the other places, each with a `kind` and a `span`) and
`fixes`.

The SARIF is version 2.1.0. Each code is a rule whose `id` is the code and whose `name` is the
diagnostic's name; each result's `ruleId` is the code, and its `level` is the severity, with
`info` written as `note`. The `related` places become `relatedLocations`, and each fix becomes a
`fixes` entry that replaces the diagnostic's span with the fix's text. The `estimates` field of
the result JSON goes into the run's `properties`.

`--emit LIST` adds sections to the result JSON of `ozen check --format json`, one for each
value of the list, separated by commas; a value not in this table is refused with exit 2, and so
is `--emit` with text or SARIF output or with another command. Each value adds the key of its
row; `schedule` adds `schedules`, the list of every schedule of the entry.

| Value | Key it adds |
| --- | --- |
| `ir` | `ir` |
| `schedule` | `schedules` |
| `steps` | `steps` |
| `signatures` | `signatures` |
| `definitions` | `definitions` |
| `types` | `types` |
| `record` | `record` |

`--emit types` also adds `values`, each bound value of the entry with its type and state.

`--watch` repeats `ozen check` when a source file of the project changes.

`--fixes` adds the fixes the compiler proposes to each diagnostic line of the text output, as
`fixes=[...]` before the message; the result JSON and SARIF always carry them, so
`ozen check` refuses it with `--format json` and `--format sarif`. `ozen build` (in `ir.txt`),
`ozen render` and `ozen bundle` (in the lines of a result with an error) and the modes of
`ozen debug` that check read it too. With this recipe, whose water has not boiled:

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

`ozen check --fixes potatoes.ozen` prints:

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

Four limits bound the work of one run; past one, the run reports the error of its row:

| Flag | What it bounds | Default | Error |
| --- | --- | --- | --- |
| `--max-input-bytes N` | the size of a source file, in bytes | 1048576 | `inputTooLarge` (SYN010) |
| `--max-depth N` | the depth of nesting and of evaluation | 256 | `nestingTooDeep` (SYN011), `depthExceeded` (MAC002) |
| `--max-nodes N` | the nodes the compiler builds | 100000 | `nodeLimit` (MAC003) |
| `--max-steps N` | the steps of evaluation | 1000000 | `fuelExhausted` (MAC001) |

## Bundles

`ozen bundle` puts the entry and everything it reaches, except `std` and the package
`estimates`, into one file. Each module stays an inline `module` with its full name, and the
header records the versions of `std` and `estimates` and the packages it came from. `ozen unbundle` writes the module files,
manifests, and phrases back and never overwrites a file. With this manifest next to
`soup.ozen`:

<!-- file: package.ozen -->
```ozen
package kitchenBook {
  version: "0.1.0"
}
```

<!-- file: soup.ozen -->
```ozen
recipe soup {
  ingredients {
    dashi: 400 ml
  }
  let soup = simmer(dashi, 15 min)
}

recipe tea {
  ingredients {
    water: 300 ml
  }
  let tea = water |> boilWater
}
```

The header has one `from:` line for each package, with its version, and a `license:` line; the
phrases of the packages go into one `phrases LANG """ ... """` block for each language, split
by `### PACKAGE` lines, and the modules are written in the order of their names. Checking a
bundle compares its `std` with the installed one as `requires` does (`requiresNewer`,
`requiresIncompatible`), refuses a module named `std` (`stdReserved`, PKG005), and keeps a
`local` definition in its module.

`ozen bundle --entry soup` leaves out `tea`, which the entry does not use:

<!-- run: ozen bundle --entry soup -->
```text
bundle {
  std: "0.10.0"
  estimates: "0.6.0"
  entry: soup
  from: kitchenBook "0.1.0"
}

module kitchenBook.soup {
recipe soup {
  ingredients {
    dashi: 400 ml
  }
  let soup = simmer(dashi, 15 min)
}
}
```

Before it writes, `ozen bundle` checks the entry as `ozen check --entry` does. When the check
finds an error, it prints the same diagnostics, writes nothing, and exits 1. With the recipe
`potatoes` of [Output flags](#output-flags) in a package:

<!-- file: package.ozen -->
```ozen
package kitchenBook {
  version: "0.1.0"
}
```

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

<!-- run: ozen bundle --entry potatoes -->
```text
info ASM002 noPlating potatoes.ozen:1:8-1:16 args=["potatoes"]: potatoes has no plating, so it is scheduled only up to cooking
--> potatoes.ozen:1
 | recipe potatoes(servings: 2) {
 |        ^~~~~~~~
info ASM004 unlimitedEquipment potatoes.ozen:1:8-1:16: Without a kitchen, equipment and cooks were treated as unlimited
--> potatoes.ozen:1
 | recipe potatoes(servings: 2) {
 |        ^~~~~~~~
info ASM005 defaultServings potatoes.ozen:1:8-1:16 args=["2"]: No servings were given, so 2 were assumed
--> potatoes.ozen:1
 | recipe potatoes(servings: 2) {
 |        ^~~~~~~~
info SCH009 criticalPath potatoes.ozen:1:8-1:16 args=["1020 s"]: The critical path is 1020 s
--> potatoes.ozen:1
 | recipe potatoes(servings: 2) {
 |        ^~~~~~~~
info ASM007 provisionalValue potatoes.ozen:6:16-6:30 args=["peel"]: The time to peel is a provisional value
--> potatoes.ozen:6
 |   let boiled = potato |> peel |> boil(water, 15 min)
 |                ^~~~~~~~~~~~~~
info EST016 heatingNotJudged potatoes.ozen:6:16-6:53 args=["boil", "Potato", "done"]: boil is not checked against the estimates for Potato at done, for which they have no heating data; check that it is cooked through
--> potatoes.ozen:6
 |   let boiled = potato |> peel |> boil(water, 15 min)
 |                ^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
error TYP006 stateRequired potatoes.ozen:6:39-6:44 args=["boil", "water", "water"]: water is not in the state that boil needs for water
--> potatoes.ozen:6
 |   let boiled = potato |> peel |> boil(water, 15 min)
 |                                       ^~~~~
estimates version=0.6.0 sources=
result error errors=1 warnings=0 infos=6
```

A bundle checked alone takes the `entry:` of its header as its entry. `ozen check
tea-bundle.ozen` checks only `tea`, though the module also holds `soup`:

<!-- file: tea-bundle.ozen -->
```ozen
bundle {
  std: "0.10.0"
  estimates: "0.6.0"
  entry: tea
  from: kitchenBook "0.1.0"
}

module kitchenBook.soup {
recipe soup {
  ingredients {
    dashi: 400 ml
  }
  let soup = simmer(dashi, 15 min)
}

recipe tea {
  ingredients {
    water: 300 ml
  }
  let tea = water |> boilWater
}
}
```

<!-- run: ozen check tea-bundle.ozen -->
```text
info ASM002 noPlating tea-bundle.ozen:16:8-16:11 args=["tea"]: tea has no plating, so it is scheduled only up to cooking
--> tea-bundle.ozen:16
 | recipe tea {
 |        ^~~
info ASM004 unlimitedEquipment tea-bundle.ozen:16:8-16:11: Without a kitchen, equipment and cooks were treated as unlimited
--> tea-bundle.ozen:16
 | recipe tea {
 |        ^~~
info SCH009 criticalPath tea-bundle.ozen:16:8-16:11 args=["600 s"]: The critical path is 600 s
--> tea-bundle.ozen:16
 | recipe tea {
 |        ^~~
info ASM007 provisionalValue tea-bundle.ozen:20:13-20:31 args=["boilWater"]: The time to boilWater is a provisional value
--> tea-bundle.ozen:20
 |   let tea = water |> boilWater
 |             ^~~~~~~~~~~~~~~~~~
result ok errors=0 warnings=0 infos=4
```

