# The standard library `std`

`stdlib/` is the package `std` written in Ozen and embedded in the compiler: dimensions
and units ([`stdlib/units/`](units/)), state axes, traits, ingredients with parts,
actions with their requirements, effects and durations, equipment kinds, vessels, dirt and
washing rules, and the `Kitchen`, `Options` and `Diner` types. The names that the compiler
gives a meaning to (such as `Hazard`, `doneness` and `Mixture`) are declared here
too, and a definition outside `std` may not reuse them.

- `ozen debug definitions` lists it.
- `ozen debug std-check` runs the checks of the definition stage over it.
- [`stdlib/sources.ozen`](sources.ozen) records where each value comes from.
- [`phrases/ja.ftl`](../phrases/ja.ftl) and [`phrases/en.ftl`](../phrases/en.ftl) hold
  its names and sentences for the [renderer](../renderers/README.md).

## Safe doneness

Every ingredient writes `minDoneness`, the lowest `doneness` at which it may be served
([Serving safely](../reference/language.md#serving-safely)). A food without the axis
`doneness` takes `raw`. The values follow general food-safety guidelines, not a source of
a quantity, so they carry no `@source`:

| Ingredient | `minDoneness` | Guideline |
| --- | --- | --- |
| `Pork` | `done` | Japan forbids serving raw pork (MHLW, 2015: hepatitis E, *Salmonella*, parasites); heat the centre through |
| `Chicken` | `done` | *Campylobacter* and *Salmonella*; MHLW's guidance heats the centre to 75 °C for 1 min |
| `Beef` | `surface` | the bacteria of an intact block are on its surface, so heating the surface is enough (MHLW's standard for raw beef, 2011; USDA allows whole cuts at 63 °C); a leaf whose `form` is `pieces(mince, …)` uses `done` |
| `Egg` | `par` | *Salmonella*; Japan eats raw eggs only within a best-before date for raw eating, which a recipe does not know, so a raw egg is `undercooked` and a soft one `lightlyCooked` |
| `Buri` | `raw` | fish sold for sashimi is eaten raw; *Anisakis* is controlled by inspection and freezing before sale |
| `Rice` | `done` | raw rice is not eaten; its starch is digestible only once cooked |
| `Potato` | `par` | raw potato is not eaten (its starch is indigestible raw); `par`, so that a recipe of blanched potato can be written, with `lightlyCooked` |
| `BeanSprouts` | `done` | sprouts grow pathogens (EHEC, *Salmonella*) in warm, wet sprouting; MHLW and the makers advise heating them |
| `SteamedNoodles`, `Naan`, `CurryRoux` | `done` | sold cooked; they start `done` |
| `Onion`, `Carrot`, `Cabbage`, `Tomato` | `raw` | eaten raw in salads; soil is checked apart (`soilServed`) |
| `Tofu`, `Milk`, `Dashi` | `raw` | sold ready to eat or drink (milk pasteurised under Japan's milk ordinance) |
| `Lettuce`, `Cucumber`, `Wakame`, `Strawberry`, `Banana`, `Cornflakes`, `Cream`, `VanillaIce`, `Dressing`, `Ice`, `Water` | `raw` | eaten as bought; no axis `doneness` |
| `Miso`, `Salt`, `Pepper`, `Oil`, `WorcesterSauce`, `Sugar`, `SoySauce` | `raw` | seasonings eaten as bought |
| `Garlic`, `Ginger`, `GreenOnion`, `Apple`, `Butter`, `Cheese` | `raw` | eaten as bought or used as seasoning |
| `Flour`, `Shiitake` | `done` | raw flour and raw shiitake are not served; they are cooked through |
| `Bread` | `done` | sold baked |

An error of `SAF` cannot be lowered, so a value set too high blocks a recipe; a change of
this table changes what every recipe may serve.

## Provisional values

Many values of the std are provisional ranges, and the compiler reports them as
`provisionalValue` (an info diagnostic). The search for a primary source of each value
is recorded in `spec/sources/search-log.yaml` (see [spec/README.md](../spec/README.md#sources)).
