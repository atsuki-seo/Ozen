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
know prints the usage to standard error and exits 2. The flags `--kind`, `--lang`, `--dialect`
and `--stage` belong to `render`, and `--output` (`-o`) to `render`, `bundle` and `unbundle`:
given to another command, they are refused with exit 2 instead of being ignored.

A cookbook written from a source can be checked as a record: `--record` (or `record: on` in
`package.ozen`) turns on the record checks, which ask every ingredient line and step for its
position in the source (see [Records](../reference/language.md#records)). `ozen debug record`
prints each slot of a recipe with its origin and positions, and `ozen check --format json
--emit record` adds the same as the `record` section of the result JSON.

`ozen init` starts a cookbook in `DIR` (created if missing) or in the current folder. The
package name is the folder's name, or `NAME`. It writes `package.ozen` and an `AGENTS.md`
that points AI agents to the [guide](../reference/ai-guide.md) of the installed version, and
it never overwrites either file.

## Check levels

A kitchen spec (`-k`) and today's conditions (`--options`, or `-s`, `-c`, `-t`) deepen
the check from a recipe alone (level 0) to today's conditions (level 1) and a kitchen with a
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
  240..420 (300) %3 cut by cook1 [counter#1, board#1, knife#1]
  420..540 (480) rinse board#1 after odor by cook1 [sink#1, board#1]
  540..600 (570) rinse knife#1 after odor by cook1 [sink#1, knife#1]
  600..780 (660) %6 cut by cook1 [counter#1, board#1, knife#1]
  780..780 (780) %8 combine unattended
  780..1680 (1680) %9 simmer unattended [stove#1, pot#1]
  1680..1740 (1698) %10 plate perPerson by cook1 [bowl#1, bowl#2]
  serve main at 1740
  total 1740
info ASM007 provisionalValue soup.ozen:7:18-7:51 args=["cut"]: provisional value
info ASM007 provisionalValue soup.ozen:7:18-7:31 args=["peel"]: provisional value
info SCH006 washInserted soup.ozen:8:19-8:56 args=["board#1", "odor"]: wash inserted
info SCH006 washInserted soup.ozen:8:19-8:56 args=["knife#1", "odor"]: wash inserted
info ASM007 provisionalValue soup.ozen:15:5-15:44 args=["plate"]: provisional value
result ok errors=0 warnings=0 infos=5
```

Times are in seconds. Each step line shows start..end, the latest start in
parentheses, the step, the cook (or `unattended`), and the equipment.

Today's conditions are an `options` block, with the fields of `type Options` in `std`:

<!-- file: options.ozen -->
```ozen
options today {
  cleanup: afterMeal
  diners: [Diner { allergies: [egg] }, Diner { }]
}
```

`--options today` reads the block of that name among the declarations of the target, and
`--options options.ozen` reads it from a file; only the block named is read. `-s`, `-c`,
`-t`, `--cleanup`, `--prefer`, `--strict`, and `--estimates` replace the same field of the block,
and `--allow`, `--warn`, and `--deny` apply after its lists. `ozen debug options` prints the
block and the condition flags, each as an `options` block.

`--estimates on|off` (the field `estimates`, `on` by default) runs or skips the estimates
stage, which reads the package `estimates`. With it off, the checks of the language report the
same, and `check`, `build`, and `render` record `"on": false` in the `estimates` field of the
result JSON.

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

`ozen bundle --entry soup` leaves out `tea`, which the entry does not use:

<!-- run: ozen bundle --entry soup -->
```text
bundle {
  std: "0.3.0"
  estimates: "0.1.0"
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
