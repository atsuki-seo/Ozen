# The `ozen` command

`cli/` is the `ozen` command. It reads the files, calls the compiler in
[`core/`](../core/README.md), and prints or writes the result. `ozen render` passes the result to
the [renderer](../renderers/README.md) through node.

## Commands

```
ozen init [DIR] [--name NAME]           # a new cookbook: package.ozen and AGENTS.md
ozen check [OPTIONS] [ENTRY|FILE]       # diagnostics (--format text|json|sarif)
ozen build [OPTIONS] [ENTRY|FILE...]    # every entry into out/
ozen render [OPTIONS] [ENTRY|FILE]      # text or HTML through the renderer
ozen bundle [ENTRY|DIR] [-o FILE]       # one shareable file
ozen unbundle FILE [-o DIR]             # back to module files
ozen debug ast|modules|definitions|steps|requires|ir|schedule|entry|options
ozen debug record [FILE]
ozen debug annotations                  # each built-in annotation and its targets
ozen debug fields                       # each field of each kind of declaration, with its type
ozen debug std-check                    # the definition checks over the embedded std
```

`ozen --help` (or `-h`) prints this usage to standard output and exits 0; a command it does not
know prints the usage to standard error and exits 2. `ozen --version` prints `ozen` and the
version. The flags `--kind`, `--lang`, `--dialect`
and `--stage` belong to `render`, and `--output` (`-o`) to `render`, `bundle` and `unbundle`:
given to another command, they are refused with exit 2 instead of being ignored.
A long option is written whole: `--kit` is an unknown option, not `--kitchen`, and exits 2.

`ENTRY` is a module path (`menus.dinner`) or a module path and the name of an entry in it
(`menus.meals.lunch`); a file is chosen with `FILE` and `--entry NAME`, and `FILE:NAME` is refused
with exit 2. Without a target, `ozen check` and `ozen build` read the package in the current
folder, and a folder or a module path as the target reads the entries in it, in the order of
their module names; a module that holds only definitions is checked and builds nothing.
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
info ASM007 provisionalValue soup.ozen:7:18-7:31 args=["peel"]: provisional value
info ASM007 provisionalValue soup.ozen:8:19-8:56 args=["cut"]: provisional value
info ASM007 provisionalValue soup.ozen:15:5-15:44 args=["plate"]: provisional value
result ok errors=0 warnings=0 infos=3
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
info ASM007 provisionalValue soup.ozen:7:18-7:51 args=["cut"]: provisional value
info ASM007 provisionalValue soup.ozen:7:18-7:31 args=["peel"]: provisional value
info ASM004 unlimitedEquipment soup.ozen:12:6-12:11: unlimited equipment
info SCH009 criticalPath soup.ozen:12:6-12:11 args=["1260 s"]: critical path
info ASM007 provisionalValue soup.ozen:15:5-15:44 args=["plate"]: provisional value
result ok errors=0 warnings=0 infos=5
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
`diagnostics.sarif` beside each entry's `diagnostics.json`.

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
value of the list, separated by commas; a value not in this table is refused with exit 2. On
SARIF, on text output and on other commands it changes nothing.

| Value | Key it adds |
| --- | --- |
| `ir` | `ir` |
| `schedule` | `schedules` |
| `steps` | `steps` |
| `signatures` | `signatures` |
| `definitions` | `definitions` |
| `types` | `types` |
| `record` | `record` |

`--fixes` adds the fixes the compiler proposes to each diagnostic line of the text output, as
`fixes=[...]` before the message; the result JSON and SARIF always carry them. It acts on
`check` and on the `debug` modes that print diagnostics. With this recipe, whose water has not
boiled:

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
info SCH009 criticalPath potatoes.ozen:1:8-1:16 args=["1020 s"]: critical path
error TYP006 stateRequired potatoes.ozen:6:39-6:44 args=["boil", "water", "water"] fixes=["boilWater(water)"]: state required
result error errors=1 warnings=0 infos=1
```

Four limits bound the work of one run; past one, the run reports the error of its row:

| Flag | What it bounds | Default | Error |
| --- | --- | --- | --- |
| `--max-input-bytes N` | the size of a source file, in bytes | 1048576 | `inputTooLarge` (SYN010) |
| `--max-depth N` | the depth of nesting and of evaluation | 256 | `nestingTooDeep` (SYN011), `depthExceeded` (MAC002) |
| `--max-nodes N` | the nodes the compiler builds | 100000 | `nodeLimit` (MAC003) |
| `--max-steps N` | the steps of evaluation | 1000000 | `fuelExhausted` (MAC001) |

`--fail-alloc-at N` makes the `N`th allocation fail. It is a hook for the tests of the paths
that run out of memory, not a flag for use.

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
  std: "0.9.0"
  estimates: "0.5.0"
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
info ASM002 noPlating potatoes.ozen:1:8-1:16 args=["potatoes"]: no plating
info ASM004 unlimitedEquipment potatoes.ozen:1:8-1:16: unlimited equipment
info ASM005 defaultServings potatoes.ozen:1:8-1:16 args=["2"]: default servings
info SCH009 criticalPath potatoes.ozen:1:8-1:16 args=["1020 s"]: critical path
info ASM007 provisionalValue potatoes.ozen:6:16-6:30 args=["peel"]: provisional value
error TYP006 stateRequired potatoes.ozen:6:39-6:44 args=["boil", "water", "water"]: state required
result error errors=1 warnings=0 infos=5
```

A bundle checked alone takes the `entry:` of its header as its entry. `ozen check
tea-bundle.ozen` checks only `tea`, though the module also holds `soup`:

<!-- file: tea-bundle.ozen -->
```ozen
bundle {
  std: "0.9.0"
  estimates: "0.5.0"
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
info ASM002 noPlating tea-bundle.ozen:16:8-16:11 args=["tea"]: no plating
info ASM004 unlimitedEquipment tea-bundle.ozen:16:8-16:11: unlimited equipment
info SCH009 criticalPath tea-bundle.ozen:16:8-16:11 args=["600 s"]: critical path
info ASM007 provisionalValue tea-bundle.ozen:20:13-20:31 args=["boilWater"]: provisional value
result ok errors=0 warnings=0 infos=4
```
