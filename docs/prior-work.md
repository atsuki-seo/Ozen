# Prior work and Ozen

> A survey as of October 2026. **Looked at part by part, almost everything in Ozen has prior
> examples.** In particular, scheduling several dishes with the kitchen's equipment and number
> of people in mind (including washing up) has been studied in Japanese research for more than
> 10 years. What is new is not the parts but **the combination: putting them into a statically
> type-checked language whose vocabulary writers can extend, and allowing step-by-step
> verification by giving the kitchen and today's conditions**.

The [concept](concept.md) gives the reasons for the design, and [reference/](../reference/README.md)
the rules. This document compares Ozen with existing work and maps the elements of four papers'
models to Ozen's counterparts.

## Comparison with existing work

| Category | Examples | Where it overlaps | How Ozen differs |
|---|---|---|---|
| Recipe markup | Cooklang | Describing ingredients, equipment and time, scaling by servings, shopping list, recipe references, menus (`.menu`), LSP | Annotations on text. No type check, resources or scheduling (an idea for a type checker is mentioned on the official blog) |
| "Finish at the same time" apps | Chef's Multi-Dish Timer, Cooking Time Planner, MealTime, and many more | Working back from the finish time, sharing the oven | Do not handle competition for hands, burners and the sink, or the internal structure of recipes |
| Cooking scheduling research | Matsushima, Funabiki et al. (2011–2015), Nakabe et al. (NAIST, 2021), Yamabuki et al., Kayahara et al. (2017) | A kitchen model of cooks, pots, cutting boards, burners and the sink; cooking steps that include "wash"; tool state transitions; taking washing into account; formulation as RCPSP; dynamic rescheduling; finishing temperature | The kitchen is input data for an algorithm. No language, type check, or user extension |
| Formal representation and robots | MILK (2008), FOON, action graph DSL (2025), Cook2LTL | Typed predicates, graphs of objects and actions, state, representing the environment and concurrency | The aims are extracting structure from text, ontologies, and robot planning. A static-checking compiler for home use is not the subject (for the 2025 DSL only the abstract was checked; the full text still needs checking) |
| Guided cooking appliances | Thermomix (Cookidoo) | Treats recipes as step data a machine can run (overlaps with the future picture of an IR for robots) | Linear steps for one device. A closed ecosystem |
| Others | schema.org/Recipe, Chef (esoteric language), Bwyd (cooking-notes DSL), Corel (graduation project on a cooking DSL) | Structuring, the form of a DSL | No type check, resources or scheduling, or small in scale |

## Points that seem new

**The biggest strength: writers can define and extend types and steps, vocabulary and all.**
The type system, giving the kitchen and so on are built on top of this extensible mechanism.

1. **Writers can grow the vocabulary itself**: every prior example has a fixed vocabulary (in
   the research the kinds of cooking steps are decided in advance; FOON and MILK annotate with a
   vocabulary chosen by the researchers; Thermomix can only be written within the functions the
   maker provides; Cooklang also has a fixed notation and leaves meaning to each tool). Ozen
   writes its standard library in the same language, so there is no privileged built-in
   vocabulary. An `ingredient` or `action` defined by a writer is type-checked the same way as
   the standard ones ([Definitions](../reference/language.md#definitions),
   [Defining actions](../reference/language.md#defining-actions)).
   - Writers can add Japanese dashi and fermentation, regional units (the Japanese `cup`),
     appliances only their home has, and even new kinds of dirt and dishes.
   - Definitions can be shared as source (passed on like sharing food with neighbors), and
     knowledge spreads from person to person.
   - Extension has its safety devices: checks at definition time (contradictory state
     transitions, circular units, unreachable states), compile-time evaluation that always
     stops (fuel), and diagnostics with expansion history
     ([diagnostics.md](../reference/diagnostics.md)).
2. **A combination of static type systems for cooking**: the compiler checks dimension types,
   state types and linear types, and makes missing steps, too little quantity and double use
   errors ([Steps and states](../reference/language.md#steps-and-states),
   [Ending values](../reference/language.md#ending-values)). As far as we looked, this
   combination does not exist elsewhere. The same checks apply to extended vocabulary.
3. **Separating requirements, equipment and today's conditions, and matching them by type**: in
   research, the kitchen was input data for an algorithm. A language design where a recipe's
   needs come from the `uses` of its actions and the kitchen is matched by type is new
   ([Kitchens and schedules](../reference/language.md#kitchens-and-schedules)). Writers can
   also extend the types of kitchens and conditions
   ([Options and diners](../reference/language.md#options-and-diners)).
4. **Verification levels and stating assumptions**: verification gets deeper with the amount of
   input, and diagnostics never decrease (monotonicity). This brings the thinking of compilers
   and build systems into cooking ([Check levels](../cli/README.md#check-levels)).
5. **A single core that runs offline and deterministically**: an engineering difference rather
   than novelty. A strength research prototypes do not have ([core/](../core/README.md)).

**Positioning (a phrasing that does not exaggerate)**: the results of cooking scheduling
research turned into a typed language and compiler whose vocabulary writers can extend.

## Cautions

- **Do not claim scheduling itself as new.** The models of earlier research (classification of
  cooking steps, handling of washing, tool state transitions) were the starting point of the
  standard library's actions ([std.md](../reference/std.md)); the table below maps them.
- **Term collision**: Cooklang uses `pantry.conf` to mean "the stock of ingredients currently in
  the kitchen". This differs from Ozen's "pantry" (definitions and libraries). The file
  extension is only `.ozen`, and `pantry` is just a conventional folder name, so there is no
  collision in file names ([Files, packages and imports](../reference/language.md#files-packages-and-imports)).
  Take care not to mix them up when explaining terms.
- **Balancing the effort of writing against the value**: Cooklang's strength is the ease of
  "adding marks little by little to ordinary text". The samples need to show clearly that the
  value (checks and scheduling) is worth the effort of writing with types.
- **Vocabulary split**: if everyone defines their own `onion`, recipes can no longer be mixed.
  Grow the standard library as a common base, and recommend that custom definitions extend it
  (add traits, override properties). Namespaces and `import` support this
  ([Files, packages and imports](../reference/language.md#files-packages-and-imports)).
- **No integration with Cooklang**: no importer is made. Cooklang lacks the strictness of state,
  equipment and quantity, so a conversion would only give a skeleton, and rewriting would take
  as much effort as writing from scratch. Keeping up with its spec would also be a large
  burden, and the intended users ([concept](concept.md)) can write in Ozen from the start.
  Reconsider if demand clearly appears.

## References (including some that need rechecking)

- Cooklang: https://cooklang.org/ , spec https://cooklang.org/docs/spec/ , conventions (`.menu`, pantry) https://cooklang.org/docs/conventions/
- Matsushima, Funabiki, Nakanishi, "A Proposal of Cooking Model and Cooking Step Scheduling Algorithm for Multiple Dishes", IMECS 2011
- Nakabe, Mizumoto, Suwa, Yasumoto, "Optimal Cooking Procedure Presentation System for Multiple Recipes and Investigating Its Effect", Algorithms 14(2), 2021 https://www.mdpi.com/1999-4893/14/2/67
- Kayahara, Kuwabara, Kunieda, "Dynamic Scheduling Method of Cooking Process Considering The Finishing Temperature of Dishes", IEICE Tech. Rep. MVE2017-21
- Tasse, Smith, MILK / CURD corpus (2008); "SOUR CREAM: Toward Semantic Processing of Recipes", CMU-LTI-08-005, 2008
- Paulius, Huang, Milton, Buchanan, Sam, Sun, "Functional Object-Oriented Network for Manipulation Learning" (FOON), arXiv:1902.01537
- Kumbhakern, Gupta, Dey, Das, "Towards an Action-Centric Ontology for Cooking Procedures Using Temporal Graphs", arXiv:2509.04159 (2025)
- Thermomix Guided Cooking (Cookidoo)
- Example heat transfer coefficients for cooking by searing: heat conduction analysis of how to cook steaks and patties, arXiv:2206.13900 (heated surface 900, air side 60 W/m²℃)
- Basis for the heating time model: Alan Davidson's (1980) rule for cooking time (square of the thickness); "Boiling, steaming or rinsing? (physics of the Chinese cuisine)" arXiv:1806.09912 (time to heat a slab ∝ L², discussion of estimation errors); "Kinetic analysis of the softening of daikon radish and the degradation of pectin by heating" (Hiroshima University Institutional Repository https://ir.lib.hiroshima-u.ac.jp/00030155 . Softening follows a first-order rate equation. Authors and journal need checking)
- References for the design of diagnostics: rustc lint levels (allow / warn / deny / forbid / expect, `--cap-lints`) https://doc.rust-lang.org/rustc/lints/levels.html , Ruff's rule selection and suppression (selection by prefix, unused-noqa) https://docs.astral.sh/ruff/linter/ , SARIF 2.1.0 https://docs.oasis-open.org/sarif/sarif/v2.1.0/sarif-v2.1.0.html
- Sources for yield: MEXT, "Standard Tables of Food Composition in Japan (Eighth Revised Edition), Supplement 2023" (refuse rate and refuse parts, weight change rate from cooking); "Comparison of measured food refuse rates in food service practice with the values of the Standard Tables of Food Composition in Japan (Report 1)" (measured values can be higher than the table values)

## The elements of four papers' models

Each row maps an element of the cooking-procedure model of a paper to its counterpart in Ozen,
with the section of the reference that holds its rules, or says "No counterpart" with the
reason. The papers are not in the repository. Up to `v0.8.0`, the file
`spec/notes/prior-work-elements.yaml` recorded each element with its page number, and where
each paper was retrieved with its SHA-256.

### Nakabe et al. (2021)

| Element | Ozen | Basis |
| --- | --- | --- |
| `nakabe2021-task-graph` | The IR is a graph of steps whose edges are data dependencies; durations come from action times | [Checking](../reference/language.md#checking) (`debug ir`), [Defining actions](../reference/language.md#defining-actions) |
| `nakabe2021-cooking-task` | One action call is one step; the granularity is chosen by the recipe author | [Steps and states](../reference/language.md#steps-and-states) |
| `nakabe2021-quantity` | Quantities are dimension-typed values and change the IR and resource needs (servings, container capacity) | [Recipes and ingredients](../reference/language.md#recipes-and-ingredients), [Capacities](../reference/language.md#capacities) |
| `nakabe2021-required-resource` | `uses` of an action: hands, places, and tools requested by kind | [Defining actions](../reference/language.md#defining-actions) |
| `nakabe2021-holding-resource` | A holding tool (`Pot`, `FryingPan`, `MixingBowl`, `Blender`) keeps its product after the step; the next step that uses the same kind of tool continues in that unit | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `nakabe2021-cooking-time` | Action times are ranges in the standard library; scheduling uses the upper bound | [Defining actions](../reference/language.md#defining-actions), [std.md](../reference/std.md) |
| `nakabe2021-preparing-time` | An action has one duration. `peel` and `cut` are separate steps, each with its own time. A `uses` of `K<heated: T>` makes the schedule insert an unattended `preheat` before the step. There is no second preparation-time field on an action | [Defining actions](../reference/language.md#defining-actions), [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `nakabe2021-cooking-holding-type` | Dirt left on tools and places, whose parents decide how it is cleaned by the `rule` declarations | [Definitions](../reference/language.md#definitions) (`dirt`, `rule`) |
| `nakabe2021-starting-requirement` | Data dependencies between values are the precedence constraints (an implicit join) | [Steps and states](../reference/language.md#steps-and-states) |
| `nakabe2021-holding-requirement` | The next holding step continues in the unit that holds its input, with no washing, no preheating and no other step in between, unless `@newVessel` or `@sameVessel` changes that | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules), [Annotations](../reference/language.md#annotations) |
| `nakabe2021-previous-task` | Holding continuation starts the next holding step when the previous holding step ends, on the same unit. There is no annotation that one arbitrary step must start exactly when another ends | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `nakabe2021-resource-vector` | The kitchen gives the count of each place and tool, and the options give the number of cooks | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules), [Options and diners](../reference/language.md#options-and-diners) |
| `nakabe2021-cooking-procedure` | The schedule, including inserted washing and the cleanup chosen by `cleanup` (`--cleanup`) | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules), [Options and diners](../reference/language.md#options-and-diners) |
| `nakabe2021-washing-task` | Washing is inserted during assignment when no clean tool of the kind is free, with a reason attached | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `nakabe2021-washing-as-overhead` | Washing is treated as sequence-dependent setup time decided at scheduling time, not in the IR | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `nakabe2021-cleanup-task` | `cleanup: none`, `beforeMeal` or `afterMeal` defines the final state of the kitchen | [Options and diners](../reference/language.md#options-and-diners) |
| `nakabe2021-objective` | Objective order: serving, then total time (or the latest start with `serveAt`, `-t`), then `prefer` | [Options and diners](../reference/language.md#options-and-diners) |
| `nakabe2021-gap-time` | Waiting versus washing is chosen during assignment by the earliest finish; idle time of a cook is the `prefer` criterion `lessWaiting` | [Options and diners](../reference/language.md#options-and-diners) |
| `nakabe2021-pdf-ihs` | No counterpart: Exact optimization is deliberately left out of the core for predictable time and determinism. | — |
| `nakabe2021-allocation-resources` | Ties are broken by candidate order, then by not inserting a wash, then by resource declaration order | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `nakabe2021-preprocessing` | Priority is the longest path to serving, counted with upper-bound durations | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `nakabe2021-bounding` | No counterpart: Part of branch-and-bound search, which Ozen does not use (list scheduling with improvement). | — |
| `nakabe2021-warm-dish-completion` | `@serveWithin` and `@keepWarm` constrain when dishes finish relative to serving | [Annotations](../reference/language.md#annotations), [Menus and serving](../reference/language.md#menus-and-serving) |

### Tasse and Smith (2008)

| Element | Ozen | Basis |
| --- | --- | --- |
| `tasse2008-ingredient` | Ingredients are linear values: created by declarations and steps, ended by steps and plating | [Ending values](../reference/language.md#ending-values) |
| `tasse2008-tool` | Tools are kitchen entries typed by kinds; they are not values in the recipe | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `tasse2008-temporal-order` | Statements are written in order but the schedule follows data dependencies, not the text order | [Steps and states](../reference/language.md#steps-and-states), [Removed syntax](../reference/language.md#removed-syntax) (`parallel`) |
| `tasse2008-state-tuple` | A value's state is a combination of independent axes (`form`, `skin`, `shell`, `surface`, `hydration`, `temp`, `doneness`, `browning`) | [Steps and states](../reference/language.md#steps-and-states) |
| `tasse2008-final-state` | A value that does not end is `unended`; the kitchen's end state is set by `cleanup` | [Ending values](../reference/language.md#ending-values), [Options and diners](../reference/language.md#options-and-diners) |
| `tasse2008-create` | The `ingredients` block declares ingredients with types and quantities | [Recipes and ingredients](../reference/language.md#recipes-and-ingredients) |
| `tasse2008-quantity-in-description` | Quantities are typed literals with units and ranges, not text | [Recipes and ingredients](../reference/language.md#recipes-and-ingredients) |
| `tasse2008-combine` | `combine` is a structural action that makes a `Mixture`; a list argument is sugar for it | [Defining actions](../reference/language.md#defining-actions), [std.md](../reference/std.md#combine) |
| `tasse2008-separate` | An action can have several outputs, such as the parts of `fillet`; a part's yield is in its `props` | [Definitions](../reference/language.md#definitions), [std.md](../reference/std.md#fillet) |
| `tasse2008-manner` | How an action is done is given by typed arguments such as `style` and `heat` (enums) | [Value arguments](../reference/language.md#value-arguments), [std.md](../reference/std.md) |
| `tasse2008-put` | A holding tool keeps the food it holds for the next holding step. A liquid plated on a vessel that is not `HoldsLiquid` is `vesselLiquid` (TYP014). Ozen does not keep a full map of every container | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules), [Menus and serving](../reference/language.md#menus-and-serving) |
| `tasse2008-remove-error` | No counterpart: Follows from containment tracking, which Ozen does not have. | — |
| `tasse2008-cut` | `cut(x, style, size)`, with the cut styles ordered from coarser to finer | [std.md](../reference/std.md#cut) |
| `tasse2008-mix` | `mix` (hands and bowl) is distinct from the structural `combine` | [std.md](../reference/std.md#mix) |
| `tasse2008-cook` | Heating actions (`fry`, `simmer`, `boil`, ...) advance `doneness` and `browning` as declared effects | [Steps and states](../reference/language.md#steps-and-states), [std.md](../reference/std.md) |
| `tasse2008-do` | No counterpart: Every action must be declared with a signature; there is no untyped generic action. | — |
| `tasse2008-serve` | Plating in the menu's `serve` ends the values and assigns vessels | [Menus and serving](../reference/language.md#menus-and-serving) |
| `tasse2008-set` | `heat` on `fry` and `heated` on a `uses` set the preheat target. `lid` is a written argument of `simmer`; covered and uncovered schedules match. A Gas stove and an IH stove give the same fry schedule | [Defining actions](../reference/language.md#defining-actions), [std.md](../reference/std.md), [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `tasse2008-leave` | `rest` and `chill` are actions marked `@unattended` that free the hands | [Defining actions](../reference/language.md#defining-actions), [std.md](../reference/std.md#rest) |
| `tasse2008-chefcheck` | No counterpart: `until:` names the state a heating step brings its food to, and the estimates give its time; checking the food with a sensor is an external integration, deferred. | — |
| `tasse2008-curd-line` | No counterpart: An annotated corpus, not part of a recipe model. | — |

### Paulius et al. (FOON)

| Element | Ozen | Basis |
| --- | --- | --- |
| `foon-bipartite-network` | The IR alternates steps (actions) and values (states of ingredients) | [Checking](../reference/language.md#checking) (`debug ir`) |
| `foon-object-node` | A value is an ingredient type with a state on each axis and traits | [Steps and states](../reference/language.md#steps-and-states), [Definitions](../reference/language.md#definitions) |
| `foon-state-change` | Actions declare state effects on ingredients; tools and places get the dirt left by foods and actions | [Defining actions](../reference/language.md#defining-actions) |
| `foon-motion-node` | Actions are declared once with signatures and may be called many times | [Defining actions](../reference/language.md#defining-actions) |
| `foon-edge` | Arguments are the inputs of a step and its result is the output | [Steps and states](../reference/language.md#steps-and-states) |
| `foon-semi-acyclic` | A value ends once and every step gives a new value, which keeps the IR acyclic | [Ending values](../reference/language.md#ending-values) |
| `foon-functional-unit` | One action call (inputs, action, output) is one step in the IR | [Steps and states](../reference/language.md#steps-and-states) |
| `foon-adjacency-matrix` | No counterpart: A storage format; the Ozen IR is an arena of nodes with indices. | — |
| `foon-subgraph-creation` | No counterpart: Building graphs from annotated videos is outside Ozen, whose recipes are written as programs. | — |
| `foon-merge` | No counterpart: Ozen does not merge recipe graphs into a universal knowledge graph. | — |
| `foon-parser` | Identifiers are fixed ASCII names; display names and regional names come from phrase files | [Phrases](../renderers/README.md#phrases) |
| `foon-motion-harmonics` | No counterpart: Robot trajectories are an external integration, deferred. | — |
| `foon-centrality` | No counterpart: Graph statistics over a knowledge network are not part of Ozen. | — |
| `foon-motion-frequency` | No counterpart: Ozen does not predict actions from statistics. | — |
| `foon-kitchen-list` | The kitchen lists what is available, and the scheduler picks a variant of an action that the kitchen can do | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules), [Defining actions](../reference/language.md#defining-actions) |
| `foon-task-tree-retrieval` | No counterpart: Ozen does not plan recipes backward from a goal; the author writes the recipe. | — |
| `foon-unsolvable` | When no variant of an action can be done in the kitchen, the check fails with `noVariant` | [diagnostics.md](../reference/diagnostics.md#kit001-novariant) |
| `foon-motion-cost` | The `prefer` criteria (`fewerWashes`, `lessWaiting`, `fewerTools`, `steadyPace`) order otherwise equal schedules | [Options and diners](../reference/language.md#options-and-diners) |
| `foon-task-sequence` | The schedule is rendered as step-by-step text by the renderer | [renderers/](../renderers/README.md) |
| `foon-quantities-missing` | Quantities are first-class dimension types with ranges, and each value ends exactly once | [Recipes and ingredients](../reference/language.md#recipes-and-ingredients), [Ending values](../reference/language.md#ending-values) |

### Kumbhakern et al. (2025)

| Element | Ozen | Basis |
| --- | --- | --- |
| `kumbhakern-action-graph` | Recipes compile to an IR graph; the scheduler picks one order among those the data dependencies allow | [Checking](../reference/language.md#checking) (`debug ir`), [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `kumbhakern-process` | An action call with requirements and effects on state axes and typed arguments (time, heat) | [Defining actions](../reference/language.md#defining-actions) |
| `kumbhakern-transfer` | No counterpart: Locations and moving items between places are a non-goal (positions and movement in the kitchen). | — |
| `kumbhakern-plate` | Plating and assembly in menus (`plate`, `assemble`, vessels) | [Menus and serving](../reference/language.md#menus-and-serving) |
| `kumbhakern-ingredient-schema` | Ingredient declarations have a type, a quantity with unit, and optional part | [Recipes and ingredients](../reference/language.md#recipes-and-ingredients), [Definitions](../reference/language.md#definitions) |
| `kumbhakern-environment` | No counterpart: Positions and geometry in the kitchen are a non-goal. | — |
| `kumbhakern-ppc` | Intermediate results are values bound by `let` or passed directly through `\|>` and nested calls | [Steps and states](../reference/language.md#steps-and-states) |
| `kumbhakern-provenance` | Every value is traced back to its ingredients; a food made from others keeps the hazards and allergens of its inputs | [Defining actions](../reference/language.md#defining-actions), [Serving safely](../reference/language.md#serving-safely) |
| `kumbhakern-technique-lexicon` | The standard library's actions give each action's arguments, defaults, requirements, and effects | [std.md](../reference/std.md) |
| `kumbhakern-temperature` | Heat is an enum argument (`low`, `medium`, `high`) instead of a unit | [std.md](../reference/std.md) |
| `kumbhakern-global-axioms` | The type checker enforces the IR invariants: dimensions, states, linear use, and safety | [Steps and states](../reference/language.md#steps-and-states), [Ending values](../reference/language.md#ending-values), [Serving safely](../reference/language.md#serving-safely) |
| `kumbhakern-concurrency` | Steps that use none of each other's values may run at the same time; the order comes from the values the steps use | [Removed syntax](../reference/language.md#removed-syntax) (`parallel`), [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `kumbhakern-relative-timing` | No counterpart: Ozen cannot interject a step inside a running step; a candidate to consider (relative timing within a step). | — |
| `kumbhakern-termination-condition` | No counterpart: `until:` names the state a heating step brings its food to, with a time the estimates give; ending a step by what a sensor observes is an external integration, deferred. | — |
| `kumbhakern-utensil` | `uses` requests tools by kind, and container capacity is computed from quantities | [Defining actions](../reference/language.md#defining-actions), [Capacities](../reference/language.md#capacities) |
| `kumbhakern-instance-tag` | Distinct values are distinguished by their `let` names and step numbers | [Steps and states](../reference/language.md#steps-and-states) |
| `kumbhakern-environment-occupancy` | Tools and places are resources whose occupancy the scheduler checks; a tool is busy until its step ends and washing is done | [Kitchens and schedules](../reference/language.md#kitchens-and-schedules) |
| `kumbhakern-plugin-recipe` | Recipe outputs are typed and can be used by other recipes in a menu | [Result types](../reference/language.md#result-types), [Menus and serving](../reference/language.md#menus-and-serving) |
| `kumbhakern-transfer-limitations` | Portions of a value are written as divisions (`pork / 2`), and a food divided ends when its shares add up to the whole | [Ending values](../reference/language.md#ending-values) |
| `kumbhakern-implicit-step-recovery` | No counterpart: Ozen does not add steps the author did not write; missing steps are type errors instead. | — |

### Candidates to add to Ozen

Elements with no counterpart that could be added to Ozen:

- Holding beyond the current holding tool: a tool that is not `Pot`, `FryingPan`, `MixingBowl` or `Blender` does not keep its product (`nakabe2021-holding-resource`, `nakabe2021-holding-requirement`).
- Preparation time as a second duration field on an action (`nakabe2021-preparing-time`).
- No-gap continuation for an arbitrary pair of steps: one step must start exactly when another ends (`nakabe2021-previous-task`).
- A full map of which container holds which food (`tasse2008-put`, `tasse2008-remove-error`).
- Relative timing: interjecting a step inside a running step (`kumbhakern-relative-timing`).
