# Plan for restructuring the Ozen language

- Created: 2026-12-03
- Source: none (no upstream code). The starting point is a review of the language at `a9b997e` (version 0.2.0), made on 2026-12-02 and 2026-12-03, which found about 80 inputs that are wrong and pass without a diagnostic, and traced them to five structures (§1).
- Target: `/home/atsuki/Documents/Ozen`, `main` (D157). The facts in §3 were read and run at `a9b997e`, with an `ozen` built by hand from the same sources (`build/manual-build.sh`, gcc release).
- Rules: `CLAUDE.md` (work on `main`, committed files in English, `G-REPO-NOREPLY` before every push). The goals in §5 of the earlier plans are prerequisite goals as far as D159 keeps them (§5).

## 0. How to read this plan

- This plan follows the record plan (`plans/ozen-record-checks.md`) and continues its numbers. Design decisions start at **D156** and spec items at **S1237** (the record plan ends at D155 and S1236).
- Every completion condition is a command whose result decides pass or fail. Checks by people are not tasks; they go to the hand-over list in §8.
- Completion conditions refer to the prerequisite goals listed in §5 and to the `G-LR-*` goals defined in §5. The code block in §5 holds the authoritative commands.
- Thirteen decisions (D161–D173) were made by the user on 2026-12-02 and 2026-12-03, before this plan was written, one question each. They are marked `[decided]`. The other 24 decisions (D156–D160, D174–D192) were decided on 2026-12-03 in one answer from the user, without a question for each: every one is the recommendation. Each section has a `- **Decision:**` line at the top; the comparison of the recommendation and the alternatives stays as history (P0-1). §4 is written with the recommended choices, which are the decisions.
- After writing, the plan had one independent audit by a subagent: 33 findings, 32 taken in full and 1 in part (end of §5.3). One finding became the decision D192.
- "Today" in §3 and in the examples means the behavior at `a9b997e`. Each example marked "today" was run with the built `ozen`.
- Each checkable claim in §4 has a spec item ID. The coverage table in §5.3 assigns each S item a test, a goal, or a hand-over in §8 with its reason.
- Words used in this plan:
  - **dish**: a recipe or a menu that is evaluated.
  - **leaf**: one ingredient inside a composite value, with its own state and amount. A value that is not a composite is its own single leaf.
  - **composite**: a value made of several leaves: a mixture, an assembly or a choice.
  - **compiler-known name**: a name of the standard library that the core gives a meaning to (`Hazard`, `doneness`, `Mixture`, `hands`).
  - **silent**: wrong input passes with no diagnostic, or a part of the program is dropped with no diagnostic.

---

## 1. Purpose and scope

**Purpose**: Make the language small enough to define completely, and make every rule hold everywhere. After this plan, a name is always resolved, an argument is always checked against its parameter, a field is always checked against the form of its declaration, and nothing is dropped without a diagnostic. The surface loses the constructs that neither the standard library nor any sample uses, and the constructs that say the same thing twice.

The review found that the silent cases are not separate defects. They come from five structures:

| # | Structure | Today | After this plan |
| --- | --- | --- | --- |
| 1 | How checking proceeds | One evaluation of each dish with its default arguments does the checking. What the evaluation does not reach is not checked, and a value that is not known makes the rest disappear | Definitions are checked on their own; each call is checked with its real arguments; a value that is not known is reported (§4.11, §4.12) |
| 2 | Values and types | `T<...>` is read in five places with five meanings. A one-letter name is a type variable that is never bound. Only ingredients and quantities are checked as arguments | A requirement and an effect are written apart; every argument is checked (§4.2, §4.6, §4.7) |
| 3 | Composite values | A mixture, an assembly, the result of `make` and the result of `choose` are four mechanisms. Only `doneness` reaches the ingredients of a mixture; an assembly is not checked at all; a choice is not a value | One model: a composite is its leaves, and every property is derived from them (§4.7, §4.8, §4.10) |
| 4 | Definitions and vocabulary | The body of a definition is free-form, and the core reads about 60 names of the standard library by their text. An unknown field, annotation or kitchen section is ignored | Every declaration, annotation, kitchen and options block has a form; the compiler-known names are listed and cannot be replaced (§4.3–§4.5, §4.9) |
| 5 | Menus and people | The number of people enters in four places that do not know each other | The menu's number of people is the one source (§4.10) |

A recipe, a menu and the conditions after this plan (recommended syntax):

```
action fry(x: Food<shape != inShell>, time: Time in 0 s<.., heat: Heat = medium)
    -> x<doneness: done, browning: light> {
  uses hands, HeatSource<stovetop>, FryingPan<heated: heat>
  takes time
  leaves: oil on FryingPan
}

recipe oyakodon(servings: 3) -> Mixture<contains Egg<doneness >= par>> {
  ingredients {
    chicken: Chicken<thigh> 100 g per serving
    egg: 1 pcs per serving
    water: 200 ml
  }
  let chickenCut = chicken |> cut(biteSize, 30 mm)
  let simmered = simmer([chickenCut, water], 10 min)
  let beaten = egg |> crack |> beat
  let topping = simmer([simmered, beaten], until: doneness >= par)
}

menu dinner(people: 4) {
  let rice = make cookedRice                      // 4 servings: the menu's people
  let topping = choose perPerson from { make oyakodon, make toriDon }   // 3 and 1, from the diners
  serve main {
    plate perPerson on Donburi { rice, topping }
  }
}

options family {
  diners: [Diner { picks: [oyakodon] }, Diner { picks: [oyakodon] }, Diner { picks: [oyakodon] },
    Diner { picks: [toriDon], allergies: [egg] }]
}
```

### In scope

- Removing syntax: `parallel` and `branch`, macros, `for`, `where`, a recipe's `requires`, `tool` and `resource` declarations, the operator `<->`, `before any use` in a rule, `steps` inside a `variant`, `uses ... for` (D161–D165, D167, D172).
- The form of an action definition: `Food<...>` parameters, `-> x<...>` outputs, `takes` (D166, D167).
- The general rules: names, arguments, fields and annotations are always checked (D174, D178, D179).
- The model of values: leaves, composites, effects, conversions, dish labels (D168, D173, D175, D176).
- Kitchens and options as two declarations checked against their types; the number of people; diners, picks and allergies (D169–D171, D182).
- The stages of checking, values that are not known, and which dishes a command checks (D180, D181).
- The compiler-known names (D177).
- New and retired diagnostics, the result JSON, the standard library, the samples, the tests, the reference and the concept (D183–D190, D192).

### Out of scope (reasons)

- **New cooking vocabulary** (actions that record seasoning or resting in the state, new ingredients, new axes): the review showed that steps such as `season` and `rest` leave no trace in a type, but which states to add is a question of cooking knowledge with more than one answer. This plan makes the rules uniform; it adds no vocabulary. D187 only removes or keeps vocabulary that nothing reads.
- **Splitting a task by the capacity of equipment in the scheduler**: `repeat` with a kitchen value stays the way to write batches (D163, and D31 of the roadmap).
- **The scheduler's algorithm** (`core/src/sched.c`): only its inputs change (the durations of `takes`, the plates per diner). The capacities that `FryingPanSpec`, `ContainerSpec` and `CounterSpec` declare and the scheduler does not read are listed in §3.6 and left as they are.
- **Splitting `core/src/sema.c`** (12,004 lines) into files for its own sake: code moves only where a stage of §4.12 needs it (§4.17).
- **The formal typing rules for a paper**: the user handles the paper on a separate track.
- **Windows, and the bindings' own code**: the bridges pass files to the core unchanged; `G-PLAT-CI` reads the platforms.
- **Checks by people**: handed over in §8.

---

## 2. Design decisions

### D156. Plan name, goal prefix and start tag [decided]

- **Decision:** As recommended: the file `plans/ozen-language-restructure.md`, the goal prefix `G-LR-`, the start tag `lr-start`, the range `LR=lr-start..HEAD`. (2026-12-03, confirmed by the user)
- **Recommendation**: the file `plans/ozen-language-restructure.md`, the goal prefix `G-LR-`, the start tag `lr-start`, the range `LR=lr-start..HEAD`, new tests under `tests/golden/silent/` and under the existing folders of the feature they test.
  - Reason: "restructure" is the word the user used for this work, and `LR` is used by no plan.
- Alternative: `plans/ozen-kernel.md`, `G-KN-`, `kn-start`. Shorter, but "kernel" names only the first part of the work (what stays in the language), not the rules, the values and the menus.

### D157. Where to work, and pushing [decided]

- **Decision:** As recommended: work on `main`, tag `lr-start` in P0-2, push in batches at the phase gates, and ask the user before each push. (2026-12-03, confirmed by the user)
- **Recommendation**: work on `main` (`CLAUDE.md`). P0-2 sets the tag `lr-start`. Commits are per task or smaller. Push in batches at the phase gates, and ask the user before each push; run `G-REPO-NOREPLY` before each push. Throwaway commits for mutation checks stay in a temporary worktree and are never pushed.
  - Reason: `CLAUDE.md` says work happens on `main`. The record plan pushed without asking (D138), but that was the user's answer for that plan; the user's general rule is to ask before a push, and this plan changes the syntax that published files use, so each push is worth a look.
- Alternative: push without asking at each phase gate, as D138. Faster for `G-PLAT-CI`, but it needs the user's standing yes for this plan.
- Alternative: a long-lived branch merged at the end. `main` stays usable with the 0.2.0 syntax until the whole change is ready, but it goes against `CLAUDE.md`, and the range goals count commits on `main`.

### D158. The record plan's open range [decided]

- **Decision:** As recommended: tag `rc-end` on `05c6825`, close `RC`, and make `G-RC-GOLDEN-SAME`, `G-RC-STD-SAME`, `G-RC-DIAG` and `G-RC-VERSION` read the tree of `rc-end`. (2026-12-03, confirmed by the user)
- **Recommendation**: tag `rc-end` on `05c6825` (the record plan's last commit, "Record the user's decision on G-RC-SELFTESTS"), change `RC` to `rc-start..rc-end` in `scripts/goals.sh`, make `G-RC-GOLDEN-SAME`, `G-RC-STD-SAME`, `G-RC-DIAG` and `G-RC-VERSION` read the tree of `rc-end` instead of the working tree, and add one line with the reason to §9 of the record plan.
  - Reason: `RC` is `rc-start..HEAD` today. `G-RC-SCOPE` already fails at `a9b997e`, because that commit (a fix to `scripts/bump-version.sh`, made after the record plan's final gate) is outside the record plan's scope; every commit of this plan would fail it too, and the four goals named would fail at the first change to a golden, to `stdlib/`, to the registry or to `VERSION`. This is the precedent of D87, D111, D118 and D139.
- Alternative: tag `rc-end` on `a9b997e`. One commit fewer between the plans, but `G-RC-SCOPE` then stays failing unless the scope list of the record plan is widened after its end.

### D159. Goals of earlier plans that this plan changes on purpose [decided]

- **Decision:** As recommended: the three rules: a goal that describes the tree as an earlier plan left it is read on a tag; a goal that checks a living property stays; `G-RC-ANNOTATIONS` and `G-DS-GOALS-SAME` are retired. (2026-12-03, confirmed by the user)
§3.7 lists the goals of earlier plans that read the working tree and that this plan must break.

- **Recommendation**: three rules, applied in P0-3 and recorded goal by goal in §9 (goal, rule, reason), with one line in §9 of the plan that owns the goal.
  1. **A goal that describes the tree as an earlier plan left it is read on a tag.** These goals fix what the tests, the standard library or a document looked like when their plan ended: numbers of files in a folder (`G-QC-GOLDEN-ARGS`, `G-QC-GOLDEN-BOUNDS`, the six `G-FB-GOLDEN-*`, `G-RC-GOLDEN`, `G-RC-CLI`), the existence of earlier goldens (`G-RF-GOLDEN-COUNT`, `G-QC-RF-COUNT`), the test names of an earlier coverage table (`G-PLAN-TESTS-EXIST`, `G-RF-PLAN-TESTS`, `G-QC-PLAN-NAMES`, `G-FB-PLAN-NAMES`, `G-RC-PLAN-NAMES`, `G-FB-REVIEW-ANNOT`), and literal lines of the prelude (`G-FB-PRELUDE`). From this plan on they read the tree of `lr-start` (`git ls-tree`, `git show lr-start:<path>`), as `G-QC-GOLDEN-CHANGED` and `G-DS-GOLDEN-SAME` were moved to their end tags.
  2. **A goal that checks a property that must still hold stays as it is**, and the files it reads change with the feature: the grammar and its rule table, the registry and the phrases, the schema, the reference and its examples, the README examples and their outputs, the samples.
  3. **A goal that compares the current `ozen` with the text of an earlier plan is retired when this plan changes that text on purpose**: `G-RC-ANNOTATIONS` (the list of annotations of the record plan; replaced by `G-LR-ANNOTATIONS`). Its function prints `retired by D159` and passes. `G-DS-GOALS-SAME`, which already fails at `a9b997e` because it reads untracked files under `build/`, is retired the same way.
  - Reason: the earlier plans' goals are prerequisites of every task. Without a rule, the first commit that deletes a macro test fails goals of four plans. Rule 1 keeps each earlier plan checkable as a record of what it delivered, without making its tests immortal.
- Alternative: keep every earlier test file and its name, and turn the tests of removed constructs into tests that expect `SYN018`. No goal changes, but a test named `macro/hygiene-args` that expects a syntax error says nothing that its name promises, and the fixed numbers of files would forbid adding a test to those folders for ever.
- Alternative: stop treating the earlier plans' goals as prerequisites. Simple, but the goals of rule 2 are the ones that catch a half-done change.

### D160. One plan or several [decided]

- **Decision:** As recommended: one plan, with a phase for each part and a gate after each. (2026-12-03, confirmed by the user)
- **Recommendation**: one plan with one phase for each part (§6), and a phase gate after each. The order is: removals, the definition stage, arguments and values, menus and people, the stages and outputs, documents.
  - Reason: the parts share the rewritten standard library and the rewritten tests. Split into plans, each plan would rewrite the same 180 action definitions for its own change.
- Alternative: two plans, the removals and the new forms first (a release 0.3.0), the rules and the values second. Each is smaller to review, but between the two the language has the new forms and the old holes.

### D161. `parallel` and `branch` [decided]

- **Decision:** Remove them. The order of steps comes from the flow of data only. (2026-12-02, confirmed by the user)
- Facts: the order in which the statements of a recipe are written does not reach the schedule; only data flow does. `parallel` adds one thing: inside a `branch`, the statements run in the order written. A name bound inside a `branch` is resolved after the block but dropped by the evaluator, so `simmer([water, onionCut], 15 min)` after the block becomes a step with no input and the result says `ok`. Neither `stdlib/` nor `samples/` uses `parallel`; 16 goldens do, most of them with a single branch, to fix an order.
- Alternative: replace it with a construct that fixes an order. Alternative: keep the form and let the names out.

### D162. Macros [decided]

- **Decision:** Remove `macro`, `quote` and `$`. Steps are reused with an action that has `steps`, and with `make`. (2026-12-02, confirmed by the user)
- Facts: only a macro can bind a name in the caller and take an argument as syntax. Neither `stdlib/` nor `samples/` uses a macro; 28 goldens and six diagnostics exist for them. The concept's "level 3 metaprogramming" loses its macro part.
- Alternative: keep them and check the body at the definition.

### D163. `if`, `repeat` and `for` [decided]

- **Decision:** Keep `if` and `repeat`; remove `for`. A condition or a count that cannot be decided is reported, and a branch that is not taken is still checked for names and arguments (D180). D31 of the roadmap (kitchen values may be used) stays. (2026-12-02, confirmed by the user)
- Facts: no sample uses any of the three; `for` is in two goldens. Today a condition that is not known drops both branches without a diagnostic.
- Alternative: keep all three. Alternative: remove all three and let the scheduler split by capacity.

### D164. Syntax without a meaning, `where`, and a recipe's `requires` [decided]

- **Decision:** Remove the `tool` declaration, the operator `<->`, `before any use` in a rule, `where`, and `requires` on a recipe. (2026-12-02, confirmed by the user)
- Facts: `tool`, `<->` and `before any use` reach the syntax tree and nothing else. `where T: X` does what `T<X>` does, with another diagnostic. A recipe's `requires` adds an equipment requirement that the `uses` of an action can state (`<heated: temp>` already checks `maxTemp`); three goldens use it.

### D165. `steps` inside a `variant` [decided]

- **Decision:** Remove it, by D164's rule for syntax without a meaning: the core reads `steps` only directly inside an action. `cookRice`'s pot variant loses `steps { boil; simmer; rest }`. (2026-12-03, reported to the user as an application of D164)
- Facts: the IR and the schedule of `cookRice` in a kitchen with only a pot are one task `cookRice/pot` of 25 to 35 min; the three names appear nowhere.

### D166. How an action definition is written [decided]

- **Decision:** A food parameter is `x: Food<...>`, and an output names the parameter: `-> x<...>`. One-letter type variables go. (2026-12-02, confirmed by the user)
- Facts: today any one-letter name is a type variable, it is never bound (two `T` parameters take different ingredients), and `-> T<...>` means "the first food argument with these effects". About 180 goldens and the 33 actions of `std` define actions and are rewritten mechanically (D186).
- Alternative: keep the notation and define `T`. Alternative: separate `needs` and `gives` clauses.

### D167. Durations [decided]

- **Decision:** `takes EXPR` is the one place of a duration. `uses` lists what is used and has no `for`. A duration that an argument gives is written `takes time`. An action without `takes` is an error, apart from the exceptions of S1254. (2026-12-03, confirmed by the user)
- Facts: today 22 actions of `std` write `uses ... for RANGE`, 8 rely on a parameter being named `time`, and none uses `takes`. A parameter named `minutes` gives a task of 0 s without a diagnostic; `uses ... for EXPR` with a call gives 0 s too.
- Alternative: keep `uses ... for` and remove `takes`; an action that uses nothing (`rest`) then has no place for its time.

### D168. Dish names [decided]

- **Decision:** The name of a dish is a label on the result of `make` (the name of the recipe), not a type. `-> X` takes defined types only. `picks` names a recipe, or the type of a bought item. (2026-12-02, confirmed by the user)
- Facts: today `make oyakodon` gives a value of an undeclared type `Oyakodon`, which `picks: [Oyakodon]` matches. So `-> CookedRise` passes as a new name, and two recipes declared `-> Mixture<...>` cannot be told apart by `picks` (in `samples/T2` this gives `SAF004` for a correct menu).
- Alternative: keep dish types and ask for a declaration of each.

### D169. Today's conditions [decided]

- **Decision:** `options NAME { ... }` is its own declaration, checked against `type Options`; `kitchen` is checked against `type Kitchen`. (2026-12-02, confirmed by the user)
- Facts: today both are written `kitchen`, the core does not tell them apart, and the CLI scans the source text for `kitchen NAME` at the start of a line and reads a `:` after it as "options". `kitchen x : Kitchen { }` is therefore not found as a kitchen. `type Kitchen` checks nothing: a section named `plcaes` works.
- Alternative: keep one keyword and tell them apart in the core by the type.

### D170. Where the number of people comes from [decided]

- **Decision:** The menu's number of people is the one source. `make` without `servings` uses it; inside a `choose` the servings come from the assignment and a written number is compared with it; the list of people in the options must have that length; allergies are checked on every plate. (2026-12-02, confirmed by the user)
- Facts: today the menu's `people`, a recipe's `servings`, the options' `servings` and the options' list `people` do not know each other. `people: 9` with four people listed passes; `servings: 1` for an alternative that three picked passes and the amounts follow the written 1; a list of people in the options turns the menu's `people` into nothing, so one vessel is enough and a real shortage is hidden.
- Alternative: keep the four entries and add diagnostics for the mismatches.

### D171. The list of diners, and `avoids` [decided]

- **Decision:** The options' list is `diners: [Diner { picks, allergies }]`. `avoids` is removed; cooks stay a number. (2026-12-03, confirmed by the user)
- Facts: `avoids` is in one golden and in no document. It treats the i-th person as the i-th cook, matches a requirement only by its exact text, and when a task cannot be placed the schedule is dropped without a diagnostic.
- Alternative: `cooks: [Cook { avoids }]`. Alternative: keep the name `people`.

### D172. Kinds of declaration [decided]

- **Decision:** Remove `resource`; `hands` becomes a compiler-known name. Keep `trait`, `ingredient`, `kind`, `vessel` and `dirt`. A reference checks the kind of what it names (S1261). (2026-12-03, confirmed by the user)
- Facts: a resource that a user declares has no capacity, so two tasks that use it run at the same time; only `hands` has a meaning, by its name. `vessel` differs from `kind` in the allocation of vessels, in `VesselSpec` and in the check for liquids, so it stays.
- Alternative: also fold `vessel` into `kind`. Alternative: give `resource` a capacity in the kitchen.

### D173. An effect that reaches nothing [decided]

- **Decision:** A call whose action has effects, none of which reaches any leaf, is an error (`TYP027`). When some effect reaches some leaf there is no diagnostic. (2026-12-03, confirmed by the user)
- Facts: `Lettuce` has no `doneness`, so `lettuce |> fry(1 min)` keeps the type `Lettuce` today. Of the 64 distinct applications of an effect in the samples, none reaches nothing, and 9 reach some leaves only (sugar in a simmered pot).
- Alternative: a warning. Alternative: give every ingredient every standard axis.

### D174. The general rules [decided]

- **Decision:** As recommended: the four general rules (names resolve, arguments are checked, fields and annotations have a form, nothing is dropped without a diagnostic). (2026-12-03, confirmed by the user)
- **Recommendation**: adopt four rules that hold everywhere, and write the spec from them instead of from a list of features:
  1. Every name resolves, in recipes and in the bodies of definitions (S1258).
  2. Every argument is checked against its parameter, whatever its sort (S1283, S1284, S1285).
  3. Every field, section and annotation is checked against a declared form (S1265, S1270, S1321).
  4. Nothing is dropped without a diagnostic: a statement that is not evaluated, an effect that reaches nothing and a diagnostic inside a `make` are all reported (S1348, S1305, S1358).
  - Reason: the type-check spec of the roadmap (S186–S277) lists features one by one. A place that no item names, such as an enum argument of an action, is unchecked today. A general rule has no such gaps, and each rule has one answer.
- Alternative: fix the silent cases of §4.18 one by one, without the rules. Each fix is small, but the next unlisted place is open again.

### D175. How a composite is matched and shown [decided]

- **Decision:** As recommended: a composite has no state of its own; it is matched leaf by leaf and its type shows its leaves only. (2026-12-03, confirmed by the user)
- **Recommendation**: a composite has no state of its own. Its type shows its leaves only (S1296); a requirement is matched leaf by leaf, the same for a list and for a bound value (S1298, S1299); an effect goes to every leaf that has the axis (S1303).
  - Reason: today a mixture keeps `doneness` and `prep` for itself and a copy of each leaf, and the two disagree: a bound mixture with an egg in its shell passes `shape != inShell` because the mixture has no `shape`, while the same list fails. One level of state cannot disagree with itself. The rule "leaf by leaf" is the one the concept already gives for lists.
  - What changes for a writer: `-> Mixture<doneness: done>` in a result type now asks every leaf to be `done`, so a pot with sugar in it does not match; the writer asks for the ingredients that matter with `contains`. `drain` of a mixture whose leaves are all washed passes (it fails today).
- Alternative: keep a state on the composite, derived from the leaves (`doneness` the lowest of them), and match a state written directly on a composite against the derived value. `-> Mixture<doneness: done>` keeps working, but there are again two rules, one for a state on the composite and one for its leaves.

### D176. What a conversion keeps [decided]

- **Decision:** As recommended: a conversion keeps the allergens of what went in, and `Hazard`. (2026-12-03, confirmed by the user)
- **Recommendation**: the result of an action whose output is an ingredient type (`cookRice`, `whip`) keeps the allergens of what went in, and is `Hazard` when a leaf that went in was (S1311, S1312).
  - Reason: today the result is a new value of the output type and forgets its inputs: whipped cream has no milk allergen, and raw pork that goes through such an action is no longer `Hazard`. Safety must not depend on which action was used.
- Alternative: keep the whole list of leaves on the converted value and show it in the type. Complete, but `CookedRice<contains Rice<...>>` is noise in every recipe with rice.

### D177. Where the compiler-known names live [decided]

- **Decision:** As recommended: one table `core/src/lang_items.def`; the declarations stay in `stdlib/prelude.ozen`; defining a row's name outside `std` is an error. (2026-12-03, confirmed by the user)
- **Recommendation**: one table `core/src/lang_items.def` with the name, its kind and its use. The core reaches a name of `std` only through the table; a goal checks that each row is declared in `stdlib/` and that no other string literal in `core/src` names a definition of `stdlib/`. Defining a row's name outside `std` is an error (S1280). The declarations stay in `stdlib/prelude.ozen`.
  - Reason: today the names are string literals spread over `sema.c`, and a user file that defines `trait Mixture` replaces the standard one with only an info: frying then records no `doneness`, and a correct recipe fails the safety check. The table makes the boundary between the language and its library visible and checkable without moving any declaration.
- Alternative: a separate module `std.core` for the declarations, loaded before the prelude. The boundary is then visible in the library too, but every tool that reads `prelude.ozen` (`tools/std-from-vocab`, `tools/stdcheck`, `tools/refgen`) changes for a cosmetic gain.

### D178. Where the fields of a definition are declared, and data the core does not read [decided]

- **Decision:** As recommended: the table `core/src/fields.def`, printed by `ozen debug fields`; data the core does not read goes in `meta { }`. (2026-12-03, confirmed by the user)
- **Recommendation**: a table in the core, `core/src/fields.def`, printed by `ozen debug fields`. Data that the core does not read goes in a section `meta { }`, which is parsed and otherwise ignored (S1268). The fields that tools read and the core does not (`refuse`, read by `tools/fct`) are rows of the table.
  - Reason: the fields are what the core reads, so the list belongs with the code that reads them, and a goal can compare the table with the reference. `meta` is already the concept's name for data that neither the checks nor the schedule use (§4.1, the season of an ingredient).
- Alternative: declare the form of each kind of declaration in `std` with `type`, as `Kitchen` and `Options` are. Writers could then add fields in the language, but nothing would read them, and the core would still need the list of the fields it reads.

### D179. How annotations are declared [decided]

- **Decision:** As recommended: the table `core/src/annotations.def`; an unknown annotation is always `NAM022`; `@info` is removed; `@unattended` is allowed on definitions only. (2026-12-03, confirmed by the user)
- **Recommendation**: a table in the core, `core/src/annotations.def`, with each built-in annotation's targets and parameters, printed by `ozen debug annotations`. An unknown annotation is always `NAM022` (today only with the record checks on). A `property` may give a new name to a built-in annotation with fixed arguments, as `whileWarm` does; nothing else defines an annotation. `@info` is removed (nothing reads it), and `@unattended` is allowed on definitions only.
  - Reason: the 23 built-in names are a list in `sema.c` today, and neither the target nor the arguments are checked: `@serveWithin(60 g)` works as 60 s, and 20 annotations on places that do not read them give no diagnostic.
- Alternative: let a writer declare an annotation in the language. There is no use for one that the core does not read; `meta` holds free data.

### D180. Branches that are not taken, and values that are not known [decided]

- **Decision:** As recommended: every branch is checked statically; a statement that needs a missing kitchen is skipped with the info `ASM009`; missing servings are `TYP020`. (2026-12-03, confirmed by the user)
- **Recommendation**: three rules. (1) Every branch and every body is checked statically for names and for the number, names, sorts and literal dimensions of arguments (S1350). The checks that need the state of a value (requirements, effects, use of each value once) are made for the branch that is evaluated. (2) A condition or count that needs the kitchen, when none is given, skips the statement with the info `ASM009 notEvaluated` (S1348). (3) A condition that needs `servings` when the servings are not known is the existing error `TYP020` (S1349).
  - Reason: checking the state in a branch that is not taken would need the values to be joined after the `if`, and a `repeat` whose count is not known cannot be checked for using each value once. The static part is what a typing mistake needs. An info for a missing kitchen keeps level 0 usable for a recipe that splits by a kitchen value, and it disappears when the kitchen is given, like the other assumptions.
- Alternative: make a missing kitchen an error too. Uniform with `servings`, but such a recipe could then not be checked at level 0 at all.

### D181. Which dishes a command checks [decided]

- **Decision:** As recommended: with an entry, the entry and what it reaches through `make`; without one, every dish; the definitions of the whole package always; the same for every output format. (2026-12-03, confirmed by the user)
- **Recommendation**: with an entry, the entry and what it reaches through `make`; without an entry, every recipe and menu of the target. The definitions of the whole package are always checked. The same for every output format (S1354, S1355, S1356).
  - Reason: today `ozen check --entry E` evaluates every dish of the package as text and only the reachable ones as JSON, so the same command gives two verdicts. The sample `expect.yaml` files already expect the JSON behavior. Definitions are checked for the whole package because a wrong definition is wrong whoever calls it.
- Alternative: always evaluate every dish, also with an entry. One rule, but a broken recipe elsewhere in a cookbook then fails the build of an unrelated menu.

### D182. How a diner's choice is written and checked [decided]

- **Decision:** As recommended: each diner's `picks` name exactly one alternative of each `choose`; without a `diners` list the split is even. (2026-12-03, confirmed by the user)
- **Recommendation**: `picks` lists names; a `make r` alternative is named by the recipe `r` and a `buy X` alternative by the type `X`. For each `choose` of the entry, each diner's `picks` must name exactly one alternative (`TYP031` otherwise). Without a `diners` list, the split is even with `ASM001`, as today.
  - Reason: today a pick that matches nothing, and an undefined name, are counted for the first alternative without a diagnostic. "Exactly one" is the only reading under which the servings can be computed.
- Alternative: let a diner without a pick fall into an even split of the rest. Convenient, but a typing mistake in a name then becomes an even split instead of an error.

### D183. Old files that use removed syntax [decided]

- **Decision:** As recommended: `SYN018 removedSyntax` names the construct and its replacement, the parser goes on, and the words stay reserved. (2026-12-03, confirmed by the user)
- **Recommendation**: one diagnostic, `SYN018 removedSyntax`, names the removed construct and its replacement (S1237); the parser skips the construct and goes on. The five words stay reserved (S1239). The reference lists the same table.
  - Reason: a file written for 0.2.0 then says what to change, line by line, in one run. Without it, `parallel {` is an "unexpected token" at the brace. The cost is a small table in the parser.
- Alternative: plain syntax errors, and free the five words for use as names. Less code, but a migrating writer gets one unhelpful error at a time.

### D184. New diagnostics, and retiring old ones [decided]

- **Decision:** As recommended: eleven new diagnostics after `REC007`; seven retired through `core/tests/diag-retired.txt` and `--retired` in the registry check. (2026-12-03, confirmed by the user)
- **Recommendation**: add the eleven diagnostics of S1360 after `REC007`, reuse existing ones where their meaning fits (§4.15), and retire the seven of S1361. A retired diagnostic keeps its line in `core/src/diag_codes.def` unchanged, and its code is listed in a new file `core/tests/diag-retired.txt`. `scripts/check-diag-registry.sh` learns `--retired FILE`: a listed code needs no golden that shows it, and must have none.
  - Reason: codes and names are never used again (S266 of the roadmap), and `G-CORE-DIAG-APPEND` counts an edited line as a deleted one, so the mark cannot go on the line. Today the registry check fails a diagnostic that no golden shows, so there is no way to stop producing one.
- Alternative: keep the seven producible by giving them in place of `SYN018` (for example `LIN004` for any `parallel`). No change to the registry check, but the names then say something else than what happened.

### D185. The result JSON and its schema version [decided]

- **Decision:** As recommended: `schemaVersion` 2. (2026-12-03, confirmed by the user)
- **Recommendation**: raise `schemaVersion` to 2. The types of composites, the missing dish types, the `dish` key and the choice among a plate's inputs change what a reader of version 1 would find.
  - Reason: the record plan kept version 1 because it only added optional keys. This plan changes the text of existing values (type names such as `Oyakodon` disappear), which a consumer may match on.
- Alternative: stay at 1 and call the changes additions. It is not true for the type names.

### D186. How the tests are migrated [decided]

- **Decision:** As recommended: `scripts/migrate-0.3.py`, two commits for each change of form, hand-written tests for new behavior, and the script deleted in the last phase. (2026-12-03, confirmed by the user)
- **Recommendation**: a script `scripts/migrate-0.3.py` rewrites the mechanical forms in `.ozen` files (the `T` parameters and outputs, `uses ... for` to `takes`, `kitchen X : Options` to `options X`, `people:` and `Person` to `diners:` and `Diner`). Where an action has a parameter `time: Time` and no duration, it adds `takes time`; where an action has no duration at all, it adds `takes 0 s`, which is what such an action lasts today (48 definitions in 40 tracked files have none, and 14 rely on the name `time`). Each change of form is made in two commits: first the expected outputs that print syntax (`debug ast`, `debug definitions`, the signatures of the JSON), by hand; then the parser, the standard library and every input the script rewrites. The second commit changes no expected output (`G-RF-SEPARATION` forbids it), so the goldens that pass after it show that a change of spelling changed nothing else; `G-LR-GOLDEN-ACCOUNTED` lists every output that differs from `lr-start`, with its reason. An existing golden that a new rule makes wrong for another reason (a `plate` without `on`, a `picks` that names a type) is rewritten by hand in the task of that rule, with the reason `input-changed`. Tests of new behavior, and every `cgolden/silent/*`, are written by hand and committed before the implementation. The script is deleted in the last phase.
  - Reason: about 180 goldens define actions, and a change of spelling should change no output. `G-RF-SEPARATION` forbids an expected output in the same commit as `core/src` or `stdlib/`, and says nothing about inputs, so this order follows it. Between the two commits the build is red, so pushes happen only at the phase gates (D157).
- Alternative: no script; rewrite by hand, folder by folder. The same result with days of mechanical edits and more chances of a slip.

### D187. Standard vocabulary that nothing reads [decided]

- **Decision:** As recommended: keep the classifying traits and the unused values; remove `FatLevel`, `rinse before dessert` and `@info`; `Dish` stays as the type of `Diner.picks`. (2026-12-03, confirmed by the user)
The review found declarations of `std` that neither an action, nor a rule, nor the core reads: the traits `Vegetable`, `Root`, `Meat`, `Fish`, `Grain`, `Dairy`, `Fruit`, `Refrigerated`, `Frozen`, `Capability`; `enum FatLevel`; the axis values `prep: salted`, `prep: marinated`, `doneness: surface`, `browning: dark`, `browning: charred`; `CutStyle: mince`; the rule case `before dessert`; the fields `diameter`, `workSpots` and the capacities of some `...Spec` types; the trait `Dish`.

- **Recommendation**: keep the classifying traits and the unused axis and enum values (they are vocabulary for writers' own actions and cost nothing). Remove what the new rules would reject or what says something false: `enum FatLevel` (unused; `Fatty` is the trait), the rule case `rinse before dessert` (`dessert` is not defined) and `@info` on `afterStaining`. The two removals also take one row each out of `spec/vocab/` and `spec/coverage/concept-relations.yaml`. `Dish` stays as the type of `Diner.picks`. Leave the unread `...Spec` fields and list them in §8 for the user.
  - Reason: this plan makes rules uniform and adds no cooking knowledge (§1). Removing a trait such as `Vegetable` would also change `spec/vocab/` and the concept's lists, for no gain in checking.
- Alternative: remove everything unread. A smaller library, but a writer's `action steam(x: Food<Vegetable>)` then has nothing to name.
- Alternative: make storage follow the traits (`Frozen` implies `@frozen`). It removes a duplication the review found, but it is new behavior of the scheduler and is left for a later plan (§8).

### D188. Spec items of earlier plans that this plan replaces [decided]

- **Decision:** As recommended: a table of replaced items in §9 of this plan; the earlier plans are not edited apart from the notes of D159. (2026-12-03, confirmed by the user)
- **Recommendation**: §9 of this plan gets a table "replaced items": each S item of an earlier plan whose claim no longer holds: of the roadmap S210 (mixtures), S217 (`parallel`), S228 (a recipe's `requires`), S242 (dish types), S245 (the breakdown of a choice, as far as D182 changes it), S253 (its `for`), S254–S259 (macros) and S418 (`where`), and of the record plan the item that limits `NAM022` to the record checks, with the item of this plan that replaces it or the word "removed". The earlier plans' files are not edited, except for the one-line notes of D159.
  - Reason: the earlier plans are records of what was decided then; `docs/concept.md` and `reference/` are the description of the language now. A table in one place lets a reader of an old item find its fate.
- Alternative: edit each earlier plan in place. The plans then read as current, but their history ranges and coverage tables would no longer match their text.

### D189. Documents [decided]

- **Decision:** As recommended: rewrite the language parts of `docs/concept.md` with a subsection on removed syntax, and update the reference and the examples. (2026-12-03, confirmed by the user)
- **Recommendation**: rewrite the parts of `docs/concept.md` that describe the language (§4, §5, §6.1) to say what holds after this plan, with a short section "Removed in 0.3" that names the removed constructs and why. Update `reference/language.md` by hand and the generated reference by its generator. Update the examples of `README.md`, `cli/README.md` and `site/index.html` only where their syntax changes.
  - Reason: the concept is the design document that later plans cite; leaving `parallel` and macros in it would send a reader to features that are gone.
- Alternative: leave the concept as the historical design and describe the language only in `reference/`. Less work, but the concept's examples would no longer parse, and `G-DS-CONCEPT16` and the concept goals read them.

### D190. Version [decided]

- **Decision:** As recommended: `0.3.0` in the last phase; a release is asked separately. (2026-12-03, confirmed by the user)
- **Recommendation**: raise `VERSION` to `0.3.0` with `scripts/bump-version.sh` in the last phase. Publishing a release is asked separately after the final gate; until `v0.3.0` is published, `G-DS-RELEASE-PUBLISHED` fails, and the final report names it as waiting for the release.
  - Reason: `v0.2.0` is published, and this plan removes and changes syntax that 0.2.0 accepts. Below 1.0 a breaking change raises the minor number.
- Alternative: `1.0.0`. The language is more settled after this plan, but the standard vocabulary is still small and its values provisional.

### D191. How the goals run on this machine [decided]

- **Decision:** As recommended: build by hand and read the rest from CI, with a Python virtual environment under `~/.local/opt/ozen-venv` for `PyYAML` and `jsonschema`. The user allowed that install with this answer. (2026-12-03, confirmed by the user)
- **Recommendation**: as D155 of the record plan, with one addition. Build `build/core-gcc-release/ozen` by hand with gcc (the command in §9 of the record plan), run locally the goals that need that binary, Python and node, and read the rest from CI after a push (`G-PLAT-CI`). The addition: a Python virtual environment under `~/.local/opt/ozen-venv` with `PyYAML` and `jsonschema`, which `G-SAMPLE-CHECK`, `G-STD-LISTS` and `G-STD-SOURCES` need. Installing it needs the user's yes.
  - Reason: this machine has no `cmake`, and its compilers differ from `toolchain.txt`. Today the goals that check the samples and the lists of the standard library run neither here (the Python modules are missing) nor in CI (which runs seven goals). This plan rewrites the standard library and the samples, so those goals must run somewhere.
- Alternative: no virtual environment; add a CI job that runs the three goals and read it after each push. Nothing is installed here, but a broken sample is then seen one push late.
- Alternative: leave them not run, as the record plan did. It was acceptable there because the record plan changed neither `stdlib/` nor `samples/`.

### D192. Standard ingredients that an everyday step would now reject [decided]

- **Decision:** As recommended: `Tofu` and `Banana` get the axis `prep`; the three liquids stay without it. (2026-12-03, confirmed by the user)
D173 makes a step an error when none of its effects reaches the ingredient. Five ingredients of `std` have no `prep` axis: `Tofu`, `Banana`, `Milk`, `Water` and `Dashi`. `tofu |> wash` and `banana |> wash` pass today, without changing the type, and would be `TYP027`.

- **Recommendation**: give `Tofu` and `Banana` the axis `prep`, and leave the three liquids without it (S1397). The reference says that an ingredient lists the axes that its steps can change, and that `TYP027` means the ingredient has no such axis.
  - Reason: washing tofu or a banana is ordinary cooking, and washing or soaking a liquid is a mistake that `TYP027` should name. Adding an axis that the library already has to two ingredients adds no new vocabulary, and no sample changes.
- Alternative: give every ingredient of `std` every standard axis. No step is ever rejected for a standard ingredient, but `Salt<doneness: done>` then appears in the type of every simmered pot.
- Alternative: change nothing in `std`. A writer who washes tofu must then define an ingredient or lower the diagnostic with `@allow`.

---

## 3. Facts checked (2026-12-02 and 2026-12-03, `a9b997e`)

Each fact was read in the files at `a9b997e` or seen by running an `ozen` built from them. Line numbers are of `core/src/sema.c` unless another file is named. The review read `sema.c` in three parts with three subagents; the inputs they ran are not in the repository, and §4.18 lists the cases this plan turns into tests.

### 3.1 How checking proceeds

- There is no separate type-check stage. `eval_dish` (11250) evaluates a recipe with its default arguments and checks types, states and single use while it records the IR. The stages of the concept's §5 ("expand, then type check, then IR") are one walk.
- Before any evaluation, only these run: units, `check_axes`, `check_definitions`, the kitchen and options, the rules (11929–11933). `check_definitions` skips a declaration wrapped in `local` (11820–11828).
- Name resolution covers type positions and the bodies of recipes. It does not cover the expressions of fields, `takes`, `uses ... for`, defaults, `property` values, `check` expressions or the targets of rules (`core/src/resolve.c:1396-1431`).
- A value of the evaluator can be "unknown", and this one value stands both for "this input does not decide it" and for "an error happened". An `if` whose condition is unknown drops both branches (6141–6150); `repeat` and `for` skip their body (6169, 6189).
- `make` evaluates the recipe's body with diagnostics switched off (`s->quiet++`, 7444).
- Text and JSON take two paths: `ozni_run_text` evaluates every recipe and menu of the package; `ozni_run_json` (the public API) evaluates the entry and what it reaches (11963–11977). `ozni_bundle_text` is a third caller. `schedule_text` adds diagnostics while it writes (9008–9078), so the JSON path runs it into a buffer that it throws away (10221–10224).
- The type-check spec of the roadmap (S186–S277) is a list of features taken from the concept. It has no item for the arguments of an action other than quantities, for the names of annotations, or for the fields of a definition.

### 3.2 Values and types

- A food value (51–87) holds its type and declaration, part, alias candidates, the state of each axis, amount, a list of leaves (`comps`, for a mixture), allergens in three separate forms, the tool that holds it, and marks for use.
- A type variable is any one-letter name (`type_var_of`, 2255–2262). It is not bound: `satisfies` skips the name check for it (2545), and two `T` parameters take different ingredients. `-> T` copies the first food argument whose parameter has that letter (5092–5104).
- `T<...>` is read by five pieces of code that read different parts of it: requirements (`satisfies_alt`: every alternative and operator), effects (`apply_effects`: the first alternative, `:` and `has` only, 2593–2704), the type of an ingredient line (`food_typed`), parts (`butcher`), and the definition check (`check_axes`).
- Arguments: a food argument is checked against its requirement, and a quantity against its dimension and range (4980–5050). An enum parameter, a default value, and a food passed for a quantity are not checked. `check_value`, which has the enum check (`TYP013`), is called for kitchens, options and recipe parameters only.
- A value whose type has no ingredient declaration (`file == NONE`: an undefined name, a trait or an enum used as a type, `Assembly`) skips every check (4424).
- An action whose output is an ingredient type makes a new value and drops `Hazard`, the allergens and the leaves (5105–5112).

### 3.3 Composite values

- `Mixture` has the axes `doneness` and `prep` of its own (`stdlib/prelude.ozen:642-645`) and a flat list of copies of its leaves (2223–2232). Going up, `combine` takes the lowest `doneness`, any `Hazard`, the union of allergens, all for `RawEdible` (2073–2212). Going down, only `doneness` is raised on the leaves (`raise_comps`, 2709).
- A requirement on a bound mixture reads the mixture's own axes, and on a list reads each element (4996–5010), so the same ingredients give different results in the two forms.
- `assemble` gives a value of type `Assembly`, which `std` does not declare (7561), with the time and equipment of the action `layer`, found by name (7594).
- `choose` evaluates every alternative and returns "unknown" (7804). The assignment of people feeds the `choices` of the JSON and the allergen check, not the amounts and not the plate. In `samples/T2`, the IR of `plate perPerson on Donburi { rice, topping }` has the rice as its only input.
- The result of `make` is renamed to the declared output type or to the recipe's name with a capital (7521).

### 3.4 Definitions and vocabulary

- All declarations share one namespace per module. A parent after `:` is matched by its text, whatever kind it names (`decl_has_trait`, 2359). The values of every `axis` and `enum` go into one project-wide list and count as defined names everywhere (`resolve.c:448-455`).
- The body of a declaration is free-form fields, sections and markers. The core reads the names of §4.15 and ignores the rest. `stdlib/prelude.ozen` itself has fields that the core does not read: `refuse` (16 ingredients), `modes`, `structural`, `diameter`, `workSpots`.
- The core names about 60 definitions of `std` in string literals, among them `Hazard`, `Allergen`, `RawEdible`, `Liquid`, `doneness`, `done`, `Mixture`, `Assembly`, `hands`, `plate`, `layer`, `store`, `combine`, `Sink`, `Dishwasher`, `Options`, `Kitchen`, the suffix `Spec`, and the parameter names `time`, `servings`, `people`, `until`. A user's definition of the same name replaces the standard one with the info `NAM006`.
- Some lists exist twice: `axis cleaning` and `clean_words` (8184), `enum Cleanup` and `enum Preference` and arrays (8540, 9216), the built-in functions in three places.
- The 23 built-in annotations are a list (11985–11988). An unknown annotation is diagnosed only with the record checks on (11817). Targets and arguments are checked for a few (`useWithin`, `sameVessel`).
- Syntax with no meaning: the `tool` declaration, the operator `<->`, `before any use`, `steps` inside a `variant` (the core reads `steps` at 5052, directly inside an action), a record type as a parameter type, `@info`.
- A resource declared by a user: two tasks that use it are scheduled at the same time.
- Durations (1878–1913): `uses ... for`, then `takes`, then a parameter named `time`, then `until`. In `std`: 22 actions use the first, 8 the third, 3 none.
- Not used by `stdlib/` or `samples/` (counted with `ozen debug ast --rules`): `parallel`, `if`, `for`, `repeat`, `macro`, `quote`, `$`, `where`, `takes`, `extend`, `tool`, `local`, a recipe's `requires`, `import ... as`. Golden files that use them: `parallel` 16, `macro` 28, `repeat` 10, `if` 9, `for` 2, `where` 2, `requires` 3.

### 3.5 Menus, kitchens and options

- The core finds a kitchen or an options block by name among all `kitchen` declarations (`find_config`, 3421–3458). The CLI tells them apart by scanning the source text (`cli/src/main.c:444-502`).
- `load_kitchen` (3238–3270) reads any section; `type Kitchen` only supplies default places.
- A parameter of a recipe or a menu is replaced by an options field of the same name, whatever the name (7251). With `people: [Person ...]` in the options, the menu's `people: 4` is therefore not bound, and `plate_people` (6613–6628) falls back to 1.
- The level is 2 with a kitchen, and 1 only when the options have `servings` or `cooks` (3518, 3558–3561).
- `strict` in an options block overrides `--strict` (3461–3464).
- Allergies are compared with the alternatives of a `choose` only (7724).
- `plate` reads the word `shared`; every other word means one per person (6684).

### 3.6 Left as it is

- Declared and not read by the scheduler: `CounterSpec.workSpots`, `FryingPanSpec.diameter` and `capacity`, `ContainerSpec.capacity`, `RiceCookingSpec.capacity`; the traits `Refrigerated` and `Frozen` (storage follows `@chilled` and `@frozen`).
- Steps that change no state (`season`, `rest`, `loosen`, `drain`, `mix`, `toss`, `layer`) cannot be seen in a type, so leaving one out is not caught. This is vocabulary, not a rule (§1).

### 3.7 Goals of earlier plans (read in `scripts/goals.sh`, 230 goals)

- Ranges: `RD`, `QC`, `FB` and `DS` end at a tag. `RC` is `rc-start..HEAD`; there is no tag `rc-end`. `RF` and `R` are open and are used by `G-RF-SEPARATION` and `G-REPO-RED-FIRST`.
- Failing already at `a9b997e`: `G-RC-SCOPE` (the commit `a9b997e` touches `scripts/bump-version.sh` and its test, outside the record plan's scope) and `G-DS-GOALS-SAME` (it reads untracked files `build/ds-goals-P2-*.txt`).
- Goals that this plan must break if they stay as they are (D158, D159):

  | Goal | What it reads today |
  | --- | --- |
  | `G-RC-GOLDEN-SAME` | no file of `tests/golden`, `tests/cli`, `renderers/test` changed or removed since `mixture-end` |
  | `G-RC-STD-SAME` | `git diff rc-start -- stdlib` is empty apart from the version |
  | `G-RC-DIAG` | the registry lines after `TYP026` are exactly the record plan's twelve |
  | `G-RC-VERSION` | `VERSION` is `0.2.0` |
  | `G-RC-SCOPE` | every commit of `rc-start..HEAD` is in the record plan's scope |
  | `G-RC-ANNOTATIONS` | `ozen debug annotations` equals the list of the record plan |
  | `G-FB-PRELUDE` | literal lines of the prelude, among them `for 0.2..0.5 min @source(provisional)` and `deepFry(x: T<shape != inShell>, ...) -> T<doneness: done, browning: golden>` |
  | `G-CORE-DIAG-REGISTRY` | every registered code appears as `CODE name` in some golden output (`scripts/check-diag-registry.sh:53-57`); there is no way to retire one |
  | `G-RF-GOLDEN-COUNT`, `G-QC-RF-COUNT` | each of the 448 goldens of `readme-start` still exists; 38 of them use a removed construct |
  | `G-QC-GOLDEN-ARGS` | `tests/golden/args` has exactly 22 files, two of them macro tests |
  | `G-QC-GOLDEN-BOUNDS`, `G-FB-GOLDEN-EGG`, `-UNTIL`, `-PAN`, `-SAMEPOT`, `-CUE`, `-DEEPFRY`, `G-RC-GOLDEN`, `G-RC-CLI` | a fixed number of files in a folder (they hold while no file is added to or removed from those folders) |
  | `G-PLAN-TESTS-EXIST`, `G-RF-PLAN-TESTS`, `G-QC-PLAN-NAMES`, `G-FB-PLAN-NAMES`, `G-RC-PLAN-NAMES` | each test name of an earlier coverage table resolves to a file; a name with `*` must match an exact number (`cgolden/decl/*` 27, `macro/hygiene-*` 5, `typeargs/*` 7) |

- Goals that hold if their files follow the change (95 goals; the ones with a constraint this plan must respect):
  - `G-CORE-GRAMMAR`: every rule of `core/grammar.ebnf` is used by some golden, and `ozen debug ast --rules` prints no unknown rule.
  - `G-CORE-DIAG-APPEND`: no line of `core/src/diag_codes.def` was ever deleted or edited; lines are added at the end only.
  - `G-RF-SEPARATION`: no commit holds both a `tests/golden/**.out` and a file of `core/src`, `core/include`, `cli/src`, `stdlib`, `phrases`, `schemas`, `tools/schedcheck` or `renderers/lib`. Inputs (`.ozen`), `samples/` and `reference/` are not covered.
  - `G-REPO-RED-FIRST`: a commit that adds an expectation file must fail at that commit. Changed outputs are not looked at.
  - `G-RD-FACTS`, `G-RD-DOC-EXAMPLES`, `G-RD-RENDER-SAME`: lines of the README of `readme-start` still stand, among them the line `ozen debug ast|modules|definitions|steps|requires|ir|schedule|entry|options`, and the outputs of the `soup` example are the same.
  - The concept goals (`G-RF-CONCEPT`, `G-FB-CONCEPT`, `G-DS-CONCEPT16`, `G-DS-CONCEPT-GOALS`, `G-RC-DOCS`): the section numbers §4.1, §4.2, §4.4, §4.5, §6.1, §12.2, §12.3 and named words stay, and the document has at most its present top-level sections.
  - `G-DS-REFERENCE`: `reference/` has its six files and a section `## Records`; each example matches a run.
  - `G-QC-PRELUDE`: the lines `time: Time in 0 s<..` (seven actions), `size: Length in 0 mm<.. = 3 mm` and `servings: Count? in 1..` stay in the prelude.
  - `G-FB-SAMPLE-OYAKODON`: `samples/T2/oyakodon.ozen` keeps `egg |> crack |> beat` and `until: doneness >= par`.
  - `G-DS-RELEASE-PUBLISHED`: a release `v<VERSION>` exists on GitHub.
- The standard library is written by hand (D28 of the roadmap). `spec/vocab/*.yaml` holds its own YAML form and no Ozen syntax, and `tools/std-from-vocab/convert.py` is called by no goal. Tools that read the prelude's forms: `tools/stdcheck/common.py:92-95` takes a duration from the `for` of `uses` only; `tools/stdcheck/lists.py:126-141` assumes a first parameter of type `T` and reads the output's name; `tools/stdcheck/static.py:12` lists `resource` among the kinds; `tools/refgen/refgen.py:106-125` prints `for` and explains `T<shape: peeled>`; `renderers/lib/settings.mjs:101` writes `kitchen today : Options {`.
- The fuzz targets include macro expansion (`core/fuzz/fuzz_expand.c`, `scripts/fuzz-core.sh:7`, `core/CMakeLists.txt:88`).
- A test that a plan's coverage table names can be listed in `scripts/retired-tests.txt` (precedent: D52, the removal of the prototype); a listed name is not looked for.

### 3.8 Running the goals on this machine

- This machine has no `cmake`, `ctest`, `emcc` or `swift`; node is under `~/.local/opt`; Python has no `yaml`, `jsonschema` or `openpyxl`.
- `build/core-gcc-release/ozen` is of 2026-11-24 and says `ozen 0.1.0`; it has neither the record checks nor `contains`. The build command is in §9 of the record plan.
- Run by CI: `G-CORE-BUILD`, `G-CORE-UNIT`, `G-CORE-GOLDEN`, `G-CORE-OOM`, `G-CLI-TESTS`, `G-PLAT-LINUX`, `G-PLAT-WASM`, the fuzz run, the goldens on iOS and Android, `G-REPO-NOREPLY`.
- Run neither here nor by CI today: `G-SAMPLE-CHECK`, `G-STD-LISTS`, `G-STD-SOURCES` (they need `yaml`), `G-CORE-FLAGS`, `G-CORE-NOGLOBAL`, `G-CORE-DETERMINISM`, and `G-REPO-RED-FIRST` in a form that means something (it rebuilds each commit with `cmake`).

---
## 4. Behaviour spec

Each checkable claim has one item ID. Where an item says "the table", a test names every row. "Today" is the behavior at `a9b997e`. A diagnostic is written `CODE name`; unless an item says "info" or "warning", it is an error.

### 4.1 Syntax that leaves the language (D161–D165, D167, D169, D172, D183)

- **S1237** Each construct of this table is `SYN018 removedSyntax`. Its first argument is the word of the table and its second is the replacement of the table.

  | Construct | Word | Replacement |
  | --- | --- | --- |
  | `parallel { branch a { ... } }` | `parallel` | `data flow` |
  | `macro m(x) { quote { ... } }` | `macro` | `action with steps` |
  | `quote { ... }` outside a macro | `quote` | `action with steps` |
  | `$x` | `$` | `action with steps` |
  | `for x in xs { ... }` | `for` | `repeat` |
  | `action a(x: Food) -> x where x: Trait` | `where` | `Food<Trait>` |
  | `recipe r requires Oven { ... }` | `requires` | `uses` |
  | `tool t { ... }` | `tool` | `kind` |
  | `resource r` | `resource` | `kind` |
  | `a <-> b` | `<->` | `none` |
  | `rule after T: wash before any use` | `before any use` | `wash` |
  | `uses hands for 2 min` | `uses for` | `takes` |
  | `variant v { steps { ... } }` | `steps in variant` | `takes` |
  | `kitchen k : Options { ... }` | `kitchen : Options` | `options` |

- **S1238** After `SYN018` the parser skips the construct and goes on: to its closing brace when the construct has a block, and otherwise over the words of the construct only, so that the rest of the line and the body it stands in are still parsed. A second, independent error later in the file is reported in the same run.
- **S1239** No word stops being reserved. `branch`, `for`, `macro`, `parallel`, `quote`, `requires` and `where`, used as a name, are each `SYN009 reservedWord`; a reserved word stays usable as the name of a field, as today (`requires:` in `package.ozen`).
- **S1240** `core/grammar.ebnf` and `core/src/rules.def` have no rule named `parallel`, `branch`, `for`, `macro`, `quote`, `splice`, `where`, `where_item`, `requires`, `tool`, `resource` or `link`, and `ozen debug ast --rules` never prints one of them.
- **S1241** `if`, `else` and `repeat` parse as they do today.
- **S1242** `local`, `import m as n`, `extend action` and `steps` directly inside an action parse and behave as they do today.

### 4.2 Action definitions (D166, D167)

- **S1243** A food parameter is written `name: Food<args>` (any ingredient) or `name: Ingredient<args>` (that ingredient, or an alias). `Food` is a compiler-known name.
- **S1244** A one-letter name has no special meaning. `x: T<shape: peeled>` with no definition named `T` is `NAM001 undefined`.
- **S1245** An output `-> p<effects>` names a food parameter `p` of the action. The result of a call is the value passed for `p`, with the effects applied.
- **S1246** `-> p` without `<...>` returns the value passed for `p` unchanged.
- **S1247** An output that names neither a food parameter of the action nor a defined ingredient is `NAM001`, at the definition.
- **S1248** Inside `-> p<...>` an argument is `axis: value`, `axis has item`, or the name of a part. A comparison (`>=`, `<=`, `!=`), alternatives with `|`, `contains`, and a trait are `TYP028 effectForm`, at the definition.
- **S1249** The axis of an effect must be an axis (`NAM001` otherwise) and its value a value of that axis (`TYP013 axisValue` otherwise), at the definition. The value may be a parameter of the action or a call of an axis value with parameters, as in `shape: cut(style, size)`.
- **S1250** A tuple output `-> (p<a>, p<b>)` gives one value per element; each element names the food parameter and one part.
- **S1251** A call of an action with a tuple output on an ingredient that lacks one of the parts is `TYP009 partless`.
- **S1252** `takes EXPR` gives the duration of the action, or of the variant it stands in. `EXPR` is a time, a range of times, the name of a parameter, or a call of a built-in function, and is evaluated for each call.
- **S1253** A `takes` whose expression is not a time is `TYP001 dimension`, at the definition.
- **S1254** An action that a recipe can call and that has no `takes` (in the action, or in each of its variants) and no `steps` is `TYP032 durationMissing`, at the definition. The exceptions are an action with `combine: true`, and the compiler-known actions `clean` and `wipe`, whose time comes from the equipment.
- **S1255** The name of a parameter gives it no meaning. An action `a(x: Food, time: Time) -> x { takes 5 min }` lasts 5 min for every value of `time`, and an action whose parameter is named `minutes` with `takes minutes` lasts what the call passes.
- **S1256** When a call gives `until:` and leaves out the argument that `takes` names, the duration is estimated as today (the ingredient's `heating` values, then the heating model), and `TYP022 untilTime` when there is no estimate.
- **S1257** `@unattended` is read on the `takes` line, on a `variant` and on the action. On a `uses` line it is `TYP017 annotationTarget`.
- **S1382** `@source(...)` on a `takes` line marks the duration of that line, as it marks the `for` of a `uses` line today. On a `uses` line it is `TYP017`.
- **S1383** `takes 0 s` is accepted and gives a task of 0 s.
- **S1384** An output that is an ingredient type takes no `<...>`: `-> Water<doneness: done>` is `TYP028`. An action that changes the state of its own parameter names the parameter (`boilWater(x: Water) -> x<doneness: done>`).
- **S1385** A parameter typed with a trait or a kind alone, without `Food<...>` (`t: Tool`, `p: Place`), is an equipment parameter.

### 4.3 Names and kinds of declaration (D172, D174)

- **S1258** Every name in a definition resolves, or is `NAM001`. The positions are: a parent after `:`, an entry of `axes`, a key and a value of `initial`, both sides of `leaves: d on k`, an entry of `uses`, the expression of `takes`, a parameter type, a default value, an output, the value of a `property`, the expression of a `check`, the type after `after` in a `rule`, a case of a `rule` (a value of `axis cleaning`), the target of a `rule`, the type of a parameter of an axis value, `traits` and `extends` of a part, the kind of a kitchen entry, and a vessel after `on`. The built-in functions and constructors of §4.15 are known names in these expressions.
- **S1259** The check of S1258 is made for a definition that nothing uses.
- **S1260** A definition marked `local` is checked exactly as one without the mark: the same input with and without `local` gives the same diagnostics, apart from those about importing.
- **S1261** A reference must be to a declaration of a kind that the position allows, or it is `TYP029 declarationKind` with the name, the kinds allowed and the kind found.

  | Position | Kinds allowed |
  | --- | --- |
  | parent of an `ingredient` | `trait` |
  | parent of a `trait` | `trait` |
  | parent of a `kind` | `trait`, `kind` |
  | parent of a `vessel` | `trait`, `vessel` |
  | parent of a `dirt` | `trait` |
  | entry of `axes` | `axis` |
  | type of an ingredient line, of a `buy`, of a food parameter | `ingredient`, `alias`, `Food` |
  | entry of `uses` | `trait`, `kind`, `hands` |
  | `d` in `leaves: d on k` | `dirt`, a food parameter |
  | `k` in `leaves: d on k` | `trait`, `kind` |
  | vessel of `plate ... on` | `vessel`, a `property` made with `vesselOrder` |
  | entry of a kitchen's `places` and `tools` | `kind` |
  | entry of a kitchen's `tableware` | `vessel` |
  | dimension of a `unit` | `dimension` |
  | type of an enum parameter | `enum` |
  | type of an equipment parameter | `trait`, `kind` |
  | type after `after` in a `rule` | `trait` |
  | `traits` of a part | `trait` |
  | `extends` of a part | a part of the same ingredient |
  | type of a parameter of an axis value | `dimension`, `enum`, `trait`, `ingredient` |

- **S1262** The declarations are `dimension`, `unit`, `axis`, `enum`, `trait`, `ingredient`, `kind`, `vessel`, `dirt`, `alias`, `rule`, `property`, `source`, `action`, `extend action`, `recipe`, `menu`, `kitchen`, `options` and `type`.
- **S1263** `hands` is a compiler-known name. An action uses it in `uses` without any declaration in the file or in `std`.
- **S1264** In `unit u : D = EXPR`, `EXPR` must be a quantity of the dimension `D`, or the definition is `TYP001`.

### 4.4 Fields of a definition, and annotations (D178, D179)

- **S1265** Each kind of declaration has a fixed list of fields and sections (§4.15). A field or a section that is not in the list is `NAM023 unknownField`, with the kind of declaration and the name.
- **S1266** The value of a field is checked against the type of the field in the list: a quantity of another dimension is `TYP001`, a name that is not a value of the field's enum or axis is `TYP013`, and a value of another sort is `TYP015 type`.
- **S1267** The keys inside `props` are fixed for each kind of declaration (§4.15), and an unknown key is `NAM023`.
- **S1386** Inside `heating`, a key must be the name of an action (`NAM001` otherwise), and inside it a key must be `heatUp`, `at`, `soften`, `direct` or a value of `doneness` (`NAM023` otherwise). Today `heating { simmr { sofen: 5 min } }` passes.
- **S1387** A bare word in the body of a definition, outside `parts`, is `NAM023`.
- **S1388** In `uses K<...>`, a bare argument must be a mode that `K` declares (`NAM001` otherwise), and a named argument must be `heated` (`NAM013` otherwise). Today `uses HeatSource<stovetpo>` is diagnosed only when a kitchen is given, and `uses Pot<heatd: x>` never.
- **S1268** A section `meta { ... }` is allowed in an `ingredient`, a `trait`, a `kind`, a `vessel` and an `action`. Its content must parse; the core reads nothing in it, and changing it leaves the IR and the schedule unchanged.
- **S1269** `ozen debug fields` prints the list, one line for each field: the kind of declaration, the field and its type.
- **S1270** An annotation that is neither built in nor a `property` whose value is a call of a built-in annotation is `NAM022 unknownAnnotation`, whether the record checks are on or off.
- **S1271** Each built-in annotation has a list of targets (§4.15). On another target it is `TYP017`. The four annotations of the record plan, and `@source` where it gives a position, keep the record plan's rule (its S1128): their targets and arguments are checked only with the record checks on.
- **S1272** The arguments of an annotation are checked: a quantity of another dimension is `TYP001`, an unknown named argument `NAM013 unknownArgument`, a missing argument `NAM012 arity`, an undefined name `NAM001`.
- **S1273** `info` is not an annotation: `@info` is `NAM022`.
- **S1274** The annotations of serving time are `serveWithin`, `keepWarm`, `chilled`, `frozen`, and a `property` that resolves to one of them. A second one on the same item is `TYP017`.
- **S1275** `@unattended` on a statement of a recipe or a menu is `TYP017`.
- **S1276** `ozen debug annotations` prints one line for each built-in annotation: the name, then its targets.
- **S1277** In `@allow`, `@warn`, `@deny`, `@expect` and in the CLI options of the same names, an argument that is neither the name of a diagnostic, nor a category that has a diagnostic, nor a group is `NAM017 unknownDiagnostic`; no argument is `NAM012`.

### 4.5 Compiler-known names (D177)

- **S1278** The names of `std` that the core gives a meaning to are the rows of `core/src/lang_items.def` (§4.15). `core/src/*.c` holds no string literal that is the name of a definition, of an axis value or of an enum value of `stdlib/`, outside the code generated from that table and the literals listed with a reason in `scripts/lang-items-allow.txt` (a word that only happens to equal a name of `std`, such as the built-in function `min` and the unit `min`).
- **S1279** Every row of the table, apart from the rows "built in, no declaration", is declared in `stdlib/` with the kind that the row says.
- **S1280** A definition outside `std` whose name is a row of the table is `NAM024 reservedName`. A name that is not a definition (a `let`, a parameter, an entry of a kitchen such as `plate: FlatPlate`) may equal a row, and `extend action` of a compiler-known action is allowed.
- **S1281** `Assembly` is declared in `std` as a structural ingredient, like `Mixture`.
- **S1282** Each value of `axis cleaning`, `enum Cleanup` and `enum Preference` that the core names is a row of the table, and the rows of each equal the values that `std` declares.

### 4.6 Arguments (D174)

- **S1283** Each parameter has a sort, given by its type: food, quantity, enum value, or equipment. An argument of another sort is `TYP015`, with the sort wanted and the sort found. A list of foods passed for a food parameter is not another sort: it is combined into a mixture, as today. A parameter of type `[Food]` takes a list only. Examples that pass today: `fry(pork, high, 3 min)`, `fry(cabbage, onion)`, `fry(pork, 3 min, heat: 5 g)`, `peel(5 min)`.
- **S1284** An argument for an enum parameter must be a value of that enum, or it is `TYP013`. Examples that pass today: `fry(pork, 3 min, heat: charred)`, `cut(onion, soft, 3 mm)`.
- **S1285** A default value is checked at the definition by the rules of S1283, S1284 and the existing rules for quantities. Examples that pass today: `heat: Heat = charred`, `time: Time in 0 s<.. = 5 g`.
- **S1286** More positional arguments than parameters is `NAM012`, in a call of an action and in `make`.
- **S1287** In `make r(...)`, an unknown named argument is `NAM013`, an argument of another sort is `TYP015`, and an `r` that is not a recipe is `NAM020 notCallable`.
- **S1288** An element of a list argument that is not a food is `TYP015` for that element.
- **S1289** An argument whose own evaluation gave an error gives no further diagnostic at the call, and the result of the call is in error too.
- **S1290** The amount of an ingredient line, of a `buy` and of an item of `assemble` must be a mass, a volume or a count, or it is `TYP001`. Examples that pass today: `buy Buri 4000 mm`, `buy Strawberry 4 min`.
- **S1291** In `serve b after a + T`, `T` must be a time (`TYP001`), and `a` must be a `serve` written earlier in the same menu (`NAM001`). Two `serve` statements of one menu with the same name are `NAM004 duplicateDefinition`.
- **S1292** The word after `plate` is `perPerson` or `shared`, and the word after `choose` is `perPerson`. Another word is `TYP013`.
- **S1293** A built-in function checks the sorts of its arguments: `ceil("abc")`, `min(onion)` and `len(5 min)` are `TYP015`.
- **S1294** The value of a `let` or of an expression statement in a recipe or a menu is a food, a list of foods, a tuple of foods, a quantity or a boolean. A definition used as a value (`let k = Cabbage`) and a record (`Onion { a: 1 }`) are `TYP015`.
- **S1295** A tuple binding must name as many values as the call gives, or it is `TYP015`.

### 4.7 Values, composites and effects (D173, D175, D176)

- **S1296** The type of a composite lists its leaves and nothing else: `Mixture<contains Onion<doneness: done, shape: cut(slice, 3 mm)>, contains Water<doneness: done>>`. Two leaves of the same type and state are shown once, as today.
- **S1297** `Mixture` and `Assembly` declare no axes of their own.
- **S1298** A requirement on a composite is matched leaf by leaf: every leaf must satisfy one of the alternatives.
- **S1299** A composite gives the same result when it is passed as a list and when it is bound first: `f([a, b])` and `let m = combine([a, b])` followed by `f(m)` give the same diagnostics and the same type. Today `fry(combine([egg, oil]), 3 min)` passes and `fry([egg, oil], 3 min)` is `TYP006` (the egg is in its shell).
- **S1300** A leaf without the axis of a requirement satisfies `!=` and fails the other operators, as a single value does today.
- **S1301** A trait in a requirement is tested leaf by leaf, like a state: `whip([cream, sugar])` stays `TYP006`, because sugar is not `Liquid`. The core's own checks read a composite as today: it is `Hazard` and `Liquid` when one leaf is, it has the allergens of all its leaves, and it is `RawEdible` when every leaf is.
- **S1302** `contains X<...>` holds for a composite when it has at least one leaf of `X` and every leaf of `X` meets the states written, as today.
- **S1303** An effect on a composite is applied to every leaf that has the axis of the effect. Today only `doneness` reaches the leaves.
- **S1304** An effect on an ordered axis raises a leaf to the value and leaves a leaf that is already at or past the value as it is.
- **S1305** A call of an action that has effects, where no leaf of the value has an axis of any of the effects, is `TYP027 effectLost`, with the action and the type of the value. Example that passes today: `lettuce |> fry(1 min)`.
- **S1306** When at least one effect reaches at least one leaf, there is no `TYP027`: `egg |> crack |> fry(2 min)` (an egg has no `browning`) and `simmer([onion, sugar], 10 min)` pass.
- **S1307** `until:` on a composite raises each leaf that has the axis and is below the target, as today.
- **S1308** `assemble { a, b }` gives an `Assembly` whose leaves are the leaves of the items, in the order written.
- **S1309** A served assembly with a `Hazard` leaf that is not cooked enough is `SAF001 undercooked`. Today `assemble { buy Pork 100 g, buy Chicken 100 g }` is plated without a diagnostic.
- **S1310** A call of an action whose output is an ingredient type (`cookRice`, `whip`) gives a value of that ingredient in its `initial` state, with the amount as today.
- **S1311** The result of a conversion has every allergen of the leaves that went in.
- **S1312** The result of a conversion is `Hazard` when a leaf that went in was. When it is served, `SAF001` applies to its own `doneness`, and a result without that axis counts as not cooked.
- **S1313** Parts taken from a value with `/` or `split` and a later use of the whole value are counted together: taking more than the whole, or using the whole after a part was taken, is `LIN002 insufficient`.

### 4.8 Result types and dish labels (D168)

- **S1314** In `recipe r -> X<...>`, `X` must be a defined ingredient or alias (`Mixture` and `Assembly` included), or it is `NAM001`. Today `-> CookedRise` passes as a new name.
- **S1315** No type is made from the name of a recipe. The type of `make oyakodon` is the type that the body of `oyakodon` gives.
- **S1316** The result of `make r` carries the label `r`. The label is not part of the type. It is shown where the value is plated, and it is the key `dish` of that input in the result JSON.
- **S1389** The label stays on the value through an action that returns its parameter (`-> x`, with or without effects). A value made by `combine`, by `assemble` or by a conversion has no label.
- **S1317** A declared result type is checked each time the recipe is evaluated, also when a menu makes it (`TYP019`, `TYP026`, as today).
- **S1318** A declared tuple with a single result, a declared single type with a tuple result, and a declared type with no food result are `TYP019 outputMismatch`.
- **S1319** Two recipes that both declare `-> Mixture` stay two alternatives of a `choose`: their labels differ.

### 4.9 Kitchens and options (D169)

- **S1320** `options NAME { ... }` declares today's conditions. Its fields are checked against `type Options` with the checks that today's `kitchen NAME : Options` has: an unknown field is `NAM013`, a value of the wrong type is `TYP001`, `TYP012`, `TYP013` or `TYP015`.
- **S1321** A `kitchen` has the sections `places`, `tools`, `tableware` and `calibration`. Another section, and a field written directly in the kitchen, are `NAM023`. Today a section named `plcaes` is read as if it were right.
- **S1322** An entry of `places`, `tools` or `tableware` is `name: Kind` or `name: Kind { fields }`. An undefined kind is `NAM001`, a wrong kind of declaration is `TYP029` (S1261), and two entries of one kitchen with the same name are `NAM004`.
- **S1401** A key of a kitchen's `calibration` must be a mode of `HeatSource` (`stovetop`, `oven`, `microwave`, `toaster`), or it is `NAM001`. Today `calibration { ovne: 1.1 }` passes.
- **S1323** A `kitchen` takes no type after `:` except `Kitchen`. `kitchen k : Options` is `SYN018` (S1237); another type is `TYP015`.
- **S1324** `-k NAME` and `--options NAME` are resolved by the core among the declarations of that kind. A `local` kitchen is found; text that only looks like a declaration (inside a comment or a string) is not.
- **S1325** `-s`, `-c`, `-t`, `--cleanup`, `--prefer` and `--strict` replace the same field of the named `options` block: `--strict` with `strict: off` in the block is strict. `--allow`, `--warn` and `--deny` are applied after the lists of the block (S1329).
- **S1326** Only the block that `--options` names is read. Another `options` block in the same file changes nothing.
- **S1327** The level is 2 with a kitchen, else 1 with an `options` block or a condition flag, else 0.
- **S1328** A field of the options does not set a parameter of a recipe or a menu that has the same name. The one link is `servings` (S1331).
- **S1329** The severity of a diagnostic is decided in this order, later wins: its default, the `options` block, the CLI flags, the innermost annotation in the code. A `SAF` error is never lowered, as today.
- **S1330** A name written in two of `allow`, `warn` and `deny` of one `options` block is `NAM014 duplicateArgument`.

### 4.10 People, choices and plates (D170, D171, D182)

- **S1331** The number of people `N` of an entry is the menu's `people`, or the recipe's `servings` when the entry is a recipe. `servings` in the options, or `-s`, replaces it.
- **S1332** `make r` in a menu, without `servings:`, makes `r` for `N` servings.
- **S1333** `make r(servings: k)` outside a `choose` makes `k` servings, with no diagnostic when `k` differs from `N`.
- **S1334** A `diners` list whose length is not `N` is `TYP030 peopleCount`, with the length and `N`. Today a list of four people with `people: 9` passes.
- **S1335** Without `diners`, a `choose` splits `N` evenly and gives the info `ASM001 evenChoice`, as today.
- **S1336** With `diners`, each diner gets the alternative that the diner's `picks` names. A `make r` alternative is named by `r`, and a `buy X` alternative by `X`.
- **S1337** A diner whose `picks` name none, or more than one, of the alternatives of a `choose` is `TYP031 pickUnmatched`, with the number of the diner and the names of the alternatives. An undefined name in `picks` is `NAM001`.
- **S1338** A `make r` alternative without `servings:` is made for the number of diners assigned to it.
- **S1339** A `make r(servings: k)` alternative where `k` is not the number of diners assigned is `TYP030`. Today `servings: 1` for an alternative that three people picked passes.
- **S1340** An alternative with no diner is left out: the IR has no node of it.
- **S1390** The amount of a `buy` alternative is the amount written, whatever the number of diners assigned to it, as today.
- **S1341** The value of a `choose` is a composite whose members are the alternatives, each with its number of diners. A `plate perPerson` that lists it plates, for each diner, that diner's alternative; the plate node has the choice among its inputs. Today the plate has no input for it.
- **S1391** A choice can only be plated with `plate perPerson`. Passing it to an action, to `assemble` or to `plate shared` is `TYP015`.
- **S1342** `plate perPerson` needs `N` vessels, with and without `diners` in the options. Today the options' list makes it one vessel.
- **S1343** For each `plate` and each diner who gets it, an allergen of the plated value that the diner lists is `SAF004 allergen`. `perPerson` without a choice and `shared` reach every diner; a choice reaches the diners of each alternative. Today only the alternatives of a `choose` are checked.
- **S1344** `Diner` has the fields `picks` (a list of names; its type stays `[Dish]`) and `allergies`. `people:` in an `options` block and `avoids:` in a `Diner` are `NAM013`, and `Person` is `NAM001`.
- **S1345** A menu without a `serve` gives the info `ASM002 noPlating`, as a recipe without a vessel does.
- **S1346** A `plate` without `on`, none of whose dishes has a `@vessel`, is `KIT005 vesselMissing`.

### 4.11 `if` and `repeat` (D163, D180)

- **S1347** The condition of an `if` must be a boolean known when the dish is evaluated. A range, an enum value and a definition are `TYP015`.
- **S1348** A statement with an expression that reads the kitchen (the condition of an `if`, the count of a `repeat`, an argument), when no kitchen is given, is not evaluated: the statement is skipped and the info `ASM009 notEvaluated` names what is missing. Today the statement is skipped without a diagnostic.
- **S1349** A condition or a count that reads `servings` when the servings are not known is `TYP020 servingsUnknown`. Today both branches are dropped without a diagnostic.
- **S1350** Every branch of an `if` and the body of every `repeat` are checked for undefined names, the number and names of arguments, the sorts of arguments and the dimensions of literal quantities, whether or not they are evaluated.
- **S1351** The count of a `repeat` must be a whole number of zero or more, or it is `TYP015`.
- **S1352** With a kitchen given, `kitchen.a.b` where the kitchen has no entry `a`, or the entry has no field `b`, is `NAM021 valueField`. Today `kitchen.pan.capcity` makes the `repeat` vanish.

### 4.12 Stages of checking, and outputs (D174, D181)

- **S1353** The definitions of every module of the entry's package are checked before any dish is evaluated, and their diagnostics are reported whatever the entry is.
- **S1354** With an entry, the dishes evaluated are the entry and the recipes it reaches through `make`. A diagnostic that only the evaluation of another dish would give is not reported.
- **S1355** Without an entry, every recipe and menu of the target is evaluated, as the text output does today.
- **S1356** For the same command and inputs, the text, JSON and SARIF outputs hold the same diagnostics: the same codes, spans and arguments. Today `check --entry karubiDon` in `samples/T4` gives two errors as text and none as JSON.
- **S1357** The diagnostics of `check` do not depend on which outputs are asked for, and `debug ir`, `debug steps` and `check` give the same diagnostics of the type stage. Today a shortage of vessels for a single recipe shows only when the IR is emitted.
- **S1358** A diagnostic inside a recipe that a menu makes is reported, with the `make` as its trail. Today it is suppressed: a recipe that peels an onion the menu already peeled passes.
- **S1392** Inside a recipe that a menu makes, the diagnostics that speak about an entry (`ASM002 noPlating`, `ASM003 externalIngredient`, `ASM005 defaultServings`) are not given.
- **S1393** A diagnostic with the same code, span, arguments and trail is reported once, also when a menu makes the same recipe twice.
- **S1394** `ozen bundle` reports the same diagnostics as `ozen check` of the same entry.
- **S1359** Adding a kitchen or an `options` block never removes a diagnostic, apart from those of the category `ASM`, `TYP020` (which says that an input is missing) and `TYP030` (which compares two inputs). The two cases found are fixed: the vessel shortage that the options' list of people hid, and the unknown-field errors that `-s` hid.

### 4.13 Diagnostics (D184)

- **S1360** The registry gains these lines after `REC007`, in this order: `SYN018 removedSyntax` (error), `NAM023 unknownField` (error), `NAM024 reservedName` (error), `TYP027 effectLost` (error), `TYP028 effectForm` (error), `TYP029 declarationKind` (error), `TYP030 peopleCount` (error), `TYP031 pickUnmatched` (error), `TYP032 durationMissing` (error), `KIT005 vesselMissing` (error), `ASM009 notEvaluated` (info).
- **S1361** These diagnostics are retired: `LIN004 parallelConsume`, `SYN012 quotePlacement`, `SYN013 spliceOutsideQuote`, `SYN014 macroBody`, `NAM016 undefinedInMacro`, `TYP016 spliceNotName`, `TYP010 whereUnsatisfied`. A retired diagnostic keeps its line in the registry unchanged, is listed in `core/tests/diag-retired.txt`, is produced by no code of `core/src` or `cli/src`, and its code and name are not used again.
- **S1362** The name of a retired diagnostic in `--allow`, `--warn`, `--deny` or their annotations is accepted and has no effect.
- **S1363** `phrases/ja.ftl` and `phrases/en.ftl` have a sentence for each new diagnostic, and the renderer formats each with its arguments.

### 4.14 Standard library, samples and documents (D186, D187, D189, D190)

- **S1364** `stdlib/` is written in the forms of this plan and holds none of the old forms.
- **S1395** `ozen debug std-check` runs the definition stage over the embedded `std` and prints its diagnostics and a result line. It applies every rule of §4.2 to §4.5 except the reachability of axis values, which depends on the packages that use `std`. For the `std` of this plan it prints `result ok errors=0 warnings=0 infos=0`.
- **S1396** `std` has no `enum FatLevel`, no rule case `rinse before dessert`, no `@info`, no `resource`, and no `steps` in a variant (D165, D172, D187).
- **S1397** The `std` ingredients `Tofu` and `Banana` have the axis `prep` (D192).
- **S1365** Each of the 33 actions of `std` keeps its name, its parameters with their names, order, types and defaults, its requirements, its effects, its `uses`, its durations, its `leaves` and its variants. Only the form changes: `T` becomes `Food`, the output names the parameter, and the duration moves to `takes`.
- **S1366** For each run of each sample that has no `choose`, the schedule (tasks, order, times, total) is the same as at `lr-start`.
- **S1367** The samples with a `choose` (`T2`, `menuD`) leave out the `servings:` of the alternatives and name recipes in their `picks` (`oyakodon`, `toriDon`, `cookedRice`), and their runs give the choices that their `expect.yaml` names (`oyakodon: 3, toriDon: 1`).
- **S1368** Every sample passes its `expect.yaml`, and no expectation of an `expect.yaml` of `lr-start` is dropped, apart from those listed with a reason in `tests/lr/changed-expect.txt`.
- **S1369** No tracked `.ozen` file gives `SYN018`, except the tests of S1237.
- **S1370** `reference/language.md` describes action definitions, `options`, diners, dish labels, `meta`, and has a section that lists every row of the table of S1237 with its replacement. Each example in it runs.
- **S1371** `reference/std.md`, `reference/diagnostics.md` and the tables of `reference/ai-guide.md` are generated again and match the definitions and the registry.
- **S1372** `docs/concept.md` describes the language after this plan: outside its section on removed syntax (a subsection of its §4, so that its top-level sections stay as they are) it shows none of the 14 constructs of the table of S1237 as syntax.
- **S1373** The examples of `README.md`, `cli/README.md`, `stdlib/README.md` and `site/index.html` are in the new forms and run.
- **S1398** `cli/README.md` lists `ozen debug fields`, `ozen debug std-check` and `--options` with an `options` block.
- **S1399** The result JSON says `"schemaVersion": 2`, and the schema fixes that value (D185).
- **S1400** The schema defines the key `dish` of a plated input and the choice among the inputs of a plate, and every result of the goldens and the samples is valid against it.
- **S1374** The tools that check `std` (`tools/stdcheck`, `tools/refgen`) read a duration from `takes`. The number of durations whose source `tools/stdcheck` checks is the number at `lr-start`.
- **S1375** The settings form of the renderer writes an `options NAME { ... }` block, and the CLI turns its condition flags into the same form.
- **S1376** `VERSION` and the files that repeat it hold the value of D190.

### 4.15 Things added or changed

| Kind | Items |
| --- | --- |
| Syntax removed | the 14 rows of S1237 |
| Syntax added | `options NAME { }`; `Food<...>`; `-> param<...>`; `meta { }`; `takes` as the only place of a duration |
| Declarations | removed: `tool`, `resource`, `macro`. Added: `options` |
| Diagnostics added | `SYN018`, `NAM023`, `NAM024`, `TYP027`, `TYP028`, `TYP029`, `TYP030`, `TYP031`, `TYP032`, `KIT005`, `ASM009` |
| Diagnostics retired | `LIN004`, `SYN012`, `SYN013`, `SYN014`, `NAM016`, `TYP016`, `TYP010` |
| Diagnostics given in more places | `NAM001`, `NAM004`, `NAM012`, `NAM013`, `NAM014`, `NAM017`, `NAM020`, `NAM021`, `NAM022`, `TYP001`, `TYP006`, `TYP009`, `TYP013`, `TYP015`, `TYP017`, `TYP019`, `TYP020`, `LIN002`, `SAF001`, `SAF004`, `KIT003`, `ASM002` |
| CLI | `ozen debug fields` and `ozen debug std-check` (new); `ozen debug annotations` prints targets; `--options` names an `options` block |
| Standard library | every action in the new form; `Mixture` without axes; `Assembly`; `Diner` in place of `Person`; `Options.diners` in place of `people`; no `resource hands`; no `steps` in `cookRice`; no `@info`; `boilWater` returns its parameter; the changes of D187 and D192 |
| Result JSON | the key `dish` on a plated input; a choice among the inputs of a plate; `schemaVersion` as D185 decides |
| Tables in the core | `core/src/lang_items.def`, `core/src/fields.def`, `core/src/annotations.def` |
| Documents | `reference/language.md`, the generated reference, `docs/concept.md`, `README.md`, `cli/README.md`, `stdlib/README.md`, `site/index.html` |

**Fields of each declaration** (`core/src/fields.def`; the test of S1265 names every row):

| Declaration | Fields and sections |
| --- | --- |
| `ingredient` | `axes`, `initial`, `leaves`, `contains`, `structural`, `props`, `parts`, `meta` |
| `ingredient` `props` | `density`, `unitWeight`, `hardness`, `safeDoneness`, `refuse`, `heating` |
| a part in `parts` | `extends`, `traits`, `discard`, `props` (`yield`, `refuse`, `density`, `unitWeight`) |
| `trait` | `parts`, `modes`, `meta` |
| `kind` | `abstract`, `props`, `meta` |
| `kind` `props` | `washTime`, `wipeTime`, `runTime`, `preheatTime` |
| `vessel` | `meta` |
| `dirt` | none |
| `action` | `uses`, `takes`, `leaves`, `variant`, `steps`, `combine`, `structural`, `meta` |
| `variant` | `uses`, `takes`, `leaves` |
| `ingredient` `heating` | the name of an action; inside it `heatUp`, `at`, `soften`, `direct`, and the values of `doneness` |
| `kitchen` | `places`, `tools`, `tableware`, `calibration` (its keys are the modes of `HeatSource`) |
| `source` | `kind`, `title`, `publisher`, `url`, `retrieved`, `location`, `quote` |
| `package` | `version`, `requires`, `license`, `record` (`PKG004` stays its diagnostic) |

**Targets of each built-in annotation** (`core/src/annotations.def`; the test of S1271 names every row):

| Annotation | Targets |
| --- | --- |
| `allow`, `warn`, `deny`, `expect` | any declaration, statement or item |
| `unattended` | an action, a variant, a `takes` line |
| `source` | a `takes` line, a field of `props`, a `property`, an action, a variant, a recipe, an ingredient line, a statement, a `plate` |
| `deprecated` | a `unit` |
| `needs` | a field of a `type` |
| `group` | a `let`, an ingredient line |
| `useWithin` | a `let`, an expression statement |
| `sameVessel`, `newVessel` | a `let` |
| `serveWithin`, `keepWarm`, `chilled`, `frozen` | a recipe, a `plate`, an item of a `plate` or of an `assemble` |
| `vessel` | a recipe |
| `fixed` | a `rule` |
| `supplied` | a recipe, an ingredient line, a statement, a `plate` |
| `lines`, `notRecorded` | a recipe |
| `cue` | an `enum` |

**Built-in functions and constructors** (known names in the expressions of S1258):

| Kind | Names |
| --- | --- |
| functions | `ceil`, `floor`, `min`, `max`, `len`, `volume`, `heating`, `split`, `fct` |
| constructors of a `property` | `serveWithin`, `keepWarm`, `chilled`, `frozen`, `vessel`, `vesselOrder`, `diagnostics` |
| kitchen values | `kitchen.NAME.FIELD`, `kitchen.has(KIND)` |

**Compiler-known names** (`core/src/lang_items.def`; the list as P2-1 completed it from the code, recorded in §9. Every name in backticks in the second column is a row of the file, and `G-LR-LANG-ITEMS` compares the two):

| Kind | Names |
| --- | --- |
| built in, no declaration | `Food`, `hands`, `sameFoodSameState`, `sameTool`, `allergicPerson` |
| dimensions | `Mass`, `Volume`, `Time`, `Temperature`, `Count` |
| traits | `Hazard`, `Allergen`, `RawEdible`, `Liquid`, `Staining`, `HoldsLiquid`, `Holding`, `HeatSource`, `CuttingSurface`, `Tool`, `Place`, `Chilling`, `Freezing`, `Vessel` |
| kinds | `Sink`, `Dishwasher` |
| axes | `doneness`, `shape`, `cleaning` |
| enums | `Cue`, `Hardness`, `Cleanup`, `Preference`, `StrictMode` |
| ingredients | `Mixture`, `Assembly` |
| actions | `combine`, `plate`, `layer`, `store`, `clean`, `wipe` |
| types | `Kitchen`, `Options`, and the types of the entries of a kitchen: `EquipmentSpec`, `VesselSpec`, `FloorSpec`, `CounterSpec`, `StoveSpec`, `OvenSpec`, `ContainerSpec`, `FryingPanSpec`, `RiceCookingSpec`, `FridgeSpec`, `FreezerSpec` |
| values | `done` (of `doneness`); `cut` (of `shape`); `soft`, `hard` (of `Hardness`); `none`, `rinse`, `wash`, `soakThenWash` (of `cleaning`); `none`, `beforeMeal`, `afterMeal` (of `Cleanup`); `fewerWashes`, `lessWaiting`, `fewerTools`, `steadyPace` (of `Preference`); `on` (of `StrictMode`) |
| properties | `strict`, `longWait`, `soakTime`, `tablewareWashTime`, `smallTools`, `nominalCutSize` |
| sources | `provisional` |

### 4.16 Invariants

- **S1377** In a result with no error, every `op` node of the IR has an input for each food argument and has an output type. Today a call whose argument is not known leaves a node without inputs in a result that says `ok`.
- **S1378** In a result with no error, every plate node has at least one input.
- **S1379** Each input of §4.18 gives the diagnostic that its row names.
- **S1380** An expected output of a golden that exists at `lr-start` changes only for a reason of the closed list of `G-LR-GOLDEN-ACCOUNTED`, and every such change is a line of `tests/lr/changed-outputs.txt`.
- **S1381** The result is the same on every run and platform, as the existing goals check.

### 4.17 Where code goes

| Path | What goes there |
| --- | --- |
| `core/src/lex.c`, `core/src/parse.c`, `core/grammar.ebnf`, `core/src/rules.def`, `core/src/ast.h` | the removed constructs and their `SYN018`; `options`; `Food`; outputs that name a parameter; `takes` only; `meta` |
| `core/src/resolve.c` | names in the bodies of definitions; `local` as a mark on the declaration instead of a wrapping node; the lookup of kitchens and options for the CLI |
| `core/src/defcheck.c` (new) | the definition stage: fields, kinds of declaration, annotations, defaults, effects, `takes`, the static check of branches |
| `core/src/lang_items.def`, `core/src/fields.def`, `core/src/annotations.def` (new) | the three tables |
| `core/src/sema.c` | sorts of arguments; leaves and composites; effects; conversions; labels; choices; diners; the trail of `make`; values that are not known |
| `core/src/levels.c` | the order of severities; retired names |
| `core/src/check.c`, `core/src/api.c` | one path for text and JSON; the same dishes for both |
| `core/src/`, `core/include/ozen.h`, `cli/src/` | the other files of the core and of the CLI that a change of the rows of this table reaches: `defs.c` prints `takes` and its annotations in `debug definitions`, and the header and the CLI follow the lookup of kitchens and options |
| `core/src/diag_codes.def`, `core/tests/diag-names.txt`, `core/tests/severity-examples.txt`, `core/tests/diag-retired.txt` (new), `scripts/check-diag-registry.sh` | the new and retired diagnostics |
| `cli/src/main.c` | no text scan for kitchens; `--options`; `debug fields` |
| `stdlib/`, `tools/stdcheck/`, `tools/refgen/` | the standard library in the new forms, and the tools that read it (`common.py` reads durations, `lists.py` the first parameter and the output, `static.py` the kinds of declaration, `refgen.py` the durations and the explanation of `T<...>`). `spec/vocab/` holds no Ozen syntax and does not change |
| `core/fuzz/`, `scripts/fuzz-core.sh`, `core/CMakeLists.txt`, `core/tests/unit/`, `tests/props/` | the fuzz target of macro expansion goes; the dictionary, the unit tests and the property tests follow the syntax |
| `renderers/lib/`, `renderers/test/`, `phrases/` | the label of a dish in place of its type name; choices; the new diagnostics; `settings.mjs` writes `options` |
| `schemas/result.schema.json` | `dish`, the choice, the version of D185 |
| `tests/golden/`, `tests/cli/`, `renderers/test/`, `samples/` | migrated and new tests |
| `reference/`, `docs/concept.md`, the README files (`README.md`, `cli/README.md`; `stdlib/README.md` is under `stdlib/`), `site/` | the documents |
| `spec/vocab/`, `spec/coverage/` | only the rows of `FatLevel` and of `before dessert` (D187) |
| `scripts/`, `tests/lr/`, `tests/samples/` | the goals, the checkers with their self-tests, the records of `lr-start`, the sample checker if `expect.yaml` gains a key |
| `.github/workflows/ci.yml`, `ci/goals.txt`, `ci/jobs.txt`, `toolchain.txt`, `CONTRIBUTING.md`, `renderers/tools/browser-test.sh`, `bindings/wasm/worker-test.sh` | merged from `origin/main` (2026-12-04): the CI jobs and where each goal runs, changed apart from this plan; this plan does not change them |
| `.githooks/pre-commit` | added on `main` apart from this plan (2026-12-04): the hook that runs the lint goals before each commit; this plan does not change it |
| `.rulesync/` and the generated agent files (`CLAUDE.md`, `AGENTS.md`, `.cursor/rules/overview.mdc`, `.github/copilot-instructions.md`), `VERSION` and the files that repeat it (`stdlib/package.ozen`, `cli/README.md`), `plans/` | this plan's line in the rules, the version, the plans' §9 notes |

### 4.18 The silent cases found by the review

Each row is an input that passes at `a9b997e` without the diagnostic. The golden `tests/golden/silent/<id>` holds the input and expects what the third column says: each code named, or each text after the word "text". A row that needs two runs to show its point names a CLI test instead, and has no golden (S1379).

| ID | Input (short) | Diagnostic after this plan | Item |
| --- | --- | --- | --- |
| `branch-binding` | a name bound in a `branch`, used after the `parallel` | `SYN018` | S1237 |
| `enum-other` | `fry(pork, 3 min, heat: charred)` | `TYP013` | S1284 |
| `enum-quantity` | `fry(pork, 3 min, heat: 5 g)` | `TYP015` | S1283 |
| `positional-swap` | `fry(pork, high, 3 min)` | `TYP015` | S1283 |
| `food-for-time` | `fry(cabbage, onion)` | `TYP015` | S1283 |
| `quantity-for-food` | `peel(5 min)` | `TYP015` | S1283 |
| `string-for-food` | `fry("x", 3 min)` | `TYP015` | S1283 |
| `list-non-food` | `fry([cabbage, done], 3 min)` | `TYP015` | S1288 |
| `default-enum` | `heat: Heat = charred` in a definition | `TYP013` | S1285 |
| `default-dim` | `time: Time in 0 s<.. = 5 g` in a definition | `TYP001` | S1285 |
| `annotation-typo` | `@unatended`, `@useWithn(5 min)`, `@vesel(SoupBowl)` | `NAM022` | S1270 |
| `annotation-dim` | `@serveWithin(60 g)` | `TYP001` | S1272 |
| `annotation-target` | `@vessel(Bowl)` on a `let`; `@unattended` on a statement | `TYP017` | S1271, S1275 |
| `annotation-two-timings` | `@chilled @serveWithin(5 min)` on one plate | `TYP017` | S1274 |
| `annotation-keepwarm-name` | `@keepWarm(on: Nonexistent)` | `NAM001` | S1272 |
| `levels-unknown` | `@warn(XYZ)`, `@allow()`, `--allow QQQ` | `NAM017`, `NAM012` | S1277 |
| `result-typo` | `recipe gohan -> CookedRise` | `NAM001` | S1314 |
| `result-tuple` | `-> (A, B)` declared, one value made | `TYP019` | S1318 |
| `field-typo` | `leeves: soil`, `axs: doneness` in an ingredient | `NAM023` | S1265 |
| `props-typo` | `densty: 0.6 g/ml` | `NAM023` | S1267 |
| `props-dim` | `unitWeight: 800 min` | `TYP001` | S1266 |
| `props-enum` | `hardness: crunchy`, `safeDoneness: wellDone` | `TYP013` | S1266 |
| `effect-value` | `-> x<shape: grated>` | `TYP013` | S1249 |
| `effect-axis` | `-> x<texture: fine>` | `NAM001` | S1249 |
| `effect-form` | `-> x<doneness >= done>`, `-> x<a: b \| c: d>` | `TYP028` | S1248 |
| `output-unbound` | an output that names no parameter | `NAM001` | S1247 |
| `leaves-undefined` | `leaves: nothingHere on Pot`, `leaves: x on Nowhere` | `NAM001` | S1258 |
| `takes-undefined` | `takes Nope`; `takes 3 g` | `NAM001`, `TYP001` | S1258, S1253 |
| `duration-name` | a parameter `minutes: Time` and no `takes` | `TYP032` | S1254 |
| `parent-kind` | `ingredient Nori : dirt, Pot, Mass` | `TYP029` | S1261 |
| `uses-kind` | `uses Onion, doneness, Mass` | `TYP029` | S1261 |
| `ingredient-type-kind` | an ingredient line typed with a trait or an enum | `TYP029` | S1261 |
| `plate-on-kind` | `plate perPerson on Onion { x }` | `TYP029` | S1261 |
| `local-unchecked` | `local action a(x: Food) -> x { takes 3 g }` | `TYP001` | S1260 |
| `unit-dim` | `unit k4 : Time = 1000 g`; `unit weird : Onion = base` | `TYP001`, `TYP029` | S1264, S1261 |
| `rule-unknown` | `rule after Greasy: scrubHard, polish before nosuchTarget` | `NAM001` | S1258 |
| `check-undefined` | a `check` whose expression names nothing defined | `NAM001` | S1258 |
| `std-replaced` | `trait Mixture` in a user file | `NAM024` | S1280 |
| `lettuce-fry` | `lettuce \|> fry(1 min)` | `TYP027` | S1305 |
| `mixture-shell` | `fry(combine([egg, oil]), 3 min)` with the egg in its shell | `TYP006` | S1299 |
| `mixture-effects` | `[onion, cabbage] \|> fry(3 min) \|> blend`: no `browning`, no `pureed` on the leaves | text `browning: light`, text `shape: pureed` | S1303 |
| `assemble-raw` | raw pork and chicken in an `assemble`, plated | `SAF001` | S1309 |
| `convert-hazard` | a raw egg and pork through an action that gives another ingredient, plated | `SAF001` | S1312 |
| `convert-allergen` | whipped cream for a diner allergic to milk | `SAF004` | S1311, S1343 |
| `part-over` | parts of 1200 g that add to 1300 g | `LIN002` | S1313 |
| `tuple-fewer` | `let (h, c) = fish \|> fillet` | `TYP015` | S1295 |
| `definition-as-value` | `let k = Cabbage` | `TYP015` | S1294 |
| `record-as-value` | `Onion { a: 1 }` in a recipe | `TYP015` | S1294 |
| `builtin-args` | `ceil("abc")`, `min(onion)`, `len(5 min)` | `TYP015` | S1293 |
| `make-args` | `make sub(1, 2 min, 3, 4, servngs: 4)` | `NAM012`, `NAM013` | S1286, S1287 |
| `make-not-recipe` | `make peel`, `make otherMenu` | `NAM020` | S1287 |
| `make-inner` | a recipe that peels an onion the menu passed already peeled | `TYP006` with a trail | S1358 |
| `if-unknown` | `if servings > 2` in `recipe r(servings: Count)` | `TYP020` | S1349 |
| `if-enum` | `if done { ... }`, `if high == low { ... }` | `TYP015` | S1347 |
| `repeat-kitchen-typo` | `repeat ceil(pork / kitchen.pan.capcity)` with a kitchen | `NAM021` | S1352 |
| `repeat-no-kitchen` | the same without a kitchen | `ASM009` (info) | S1348 |
| `buy-dim` | `buy Buri 4000 mm`, `buy Strawberry 4 min` | `TYP001` | S1290 |
| `serve-after` | `serve b after nosuch + 10 min`; `after a + 40 ml` | `NAM001`, `TYP001` | S1291 |
| `plate-word` | `plate banana on Bowl { x }` | `TYP013` | S1292 |
| `plate-no-vessel` | `plate perPerson { x }` with no default vessel | `KIT005` | S1346 |
| `menu-no-serve` | a menu that only makes dishes | `ASM002` (info) | S1345 |
| `choose-plate` | the result of a `choose` in a `plate` | text `choice` on the plate line | S1341 |
| `people-mismatch` | `people: 9` with four diners | `TYP030` | S1334 |
| `servings-mismatch` | `make a(servings: 1)` for three diners | `TYP030` | S1339 |
| `picks-unmatched` | `picks: [Salad]` where no alternative is `Salad` | `TYP031` | S1337 |
| `picks-undefined` | `picks: [Nonexistent]` | `NAM001` | S1337 |
| `allergy-plain` | milk plated for everyone, one diner allergic to milk | `SAF004` | S1343 |
| `vessels-with-diners` | four people, two bowls, and a list of four diners | `KIT003` | S1342 |
| `kitchen-section` | `plcaes { ... }`, `nosuchfield: 3` in a kitchen | `NAM023` | S1321 |
| `heating-keys` | `heating { simmr { sofen: 5 min } }` | `NAM001`, `NAM023` | S1386 |
| `body-marker` | a bare word `fragile` in the body of an ingredient | `NAM023` | S1387 |
| `uses-args` | `uses HeatSource<stovetpo>`, `uses Pot<heatd: x>` | `NAM001`, `NAM013` | S1388 |
| `calibration-keys` | `calibration { ovne: 1.1 }` in a kitchen | `NAM001` | S1401 |
| `kitchen-entry` | `thing: Onion`, `other: Nosuchkind`, two entries named `pot` | `TYP029`, `NAM001`, `NAM004` | S1322 |
| `options-two-blocks` | two blocks in one file; the one not named changes the result | CLI test `cli/lr-config-options` | S1326 |
| `strict-flag` | `--strict` with `strict: off` in the block | CLI test `cli/lr-config-flags` | S1325 |
| `level-diners` | options with only `diners` | text `level=1` | S1327 |
| `text-json` | `check --entry` where another dish has an error | CLI test `cli/lr-formats-same` | S1356 |
| `emit-vessels` | a single recipe short of vessels, with and without `--emit ir` | CLI test `cli/lr-emits-same` | S1357 |
| `flag-hides` | an options block with an unknown field, with and without `-s` | CLI test `cli/lr-config-flags` | S1359 |

---
## 5. Machine-checked goals

**Prerequisite goals** (implied in every completion condition): the goals of §5 of the earlier plans, in the form that D158 and D159 leave them, as far as D191 says they run on this machine; P0-2 records which pass at `lr-start`. `G-RF-SEPARATION` and `G-REPO-RED-FIRST` apply to this plan's commits: an expected output is never in the same commit as `core/`, `stdlib/`, `cli/src/`, `phrases/`, `schemas/` or `renderers/lib/`, and a new expectation is committed before the implementation that makes it pass. Before every push: `G-REPO-NOREPLY`, and `G-PLAT-CI` for the previous push. After the final push: `G-PLAT-CI`, waiting for the run.

When a goal fails, report which goal and which check failed. A failing test is not loosened; its cause is found, and a difference from the spec is reported to the user.

- `LR=lr-start..HEAD`, `PLAN_LR=plans/ozen-language-restructure.md`, `OZ=build/core-gcc-release/ozen`.
- `tests/lr/` holds what P0-2 records at `lr-start`: `definitions-at-start.json` (the output of `ozen debug definitions`), `schedules-at-start/` (one file for each run of each sample's `expect.yaml`: the output of `ozen check --format json --emit schedule` with the run's kitchen, options and entry) and `stdcheck-durations-at-start.txt` (the number of durations that `tools/stdcheck` checks).
- P0-3 turns the code block below into `goal_G_LR_*` functions in `scripts/goals.sh`.

### 5.1 Structure and data

| ID | What it decides | Pass condition |
| --- | --- | --- |
| `G-LR-DECISIONS` | D156–D192 decided | decided 37, open 0, decision lines 37 |
| `G-LR-COVERAGE` | every S item has a row; every §8 item has a reason | empty diff, then 0 |
| `G-LR-PLAN-NAMES` | test names in the coverage table exist | `plan-tests: <n> names, 0 missing` |
| `G-LR-PLAN-TESTS` | one mutation record per row with a way to break it | `mutations: <m> rows, <m> recorded` |
| `G-LR-RANGES` | D158, D159 | `rc-end` and `lr-start` exist; `G-RC-SCOPE`, `G-RC-GOLDEN-SAME`, `G-RC-STD-SAME`, `G-RC-DIAG`, `G-RC-VERSION`, `G-FB-PRELUDE`, `G-RF-GOLDEN-COUNT`, `G-QC-GOLDEN-ARGS`, `G-PLAN-TESTS-EXIST` exit 0; §9 has at least 26 records of goals that D158 and D159 changed |
| `G-LR-GOLDEN` | the goldens of this plan pass | `golden: <n> passed, 0 failed, 0 timed out` for each new folder that exists, with n at least the number of its names in §5.3 that belong to tasks already done |
| `G-LR-SILENT` | S1379 | `silent: 80 rows, 75 goldens, 5 CLI tests, 0 missing, 0 goldens without the codes or texts of their row`; self-test ends with `0 failed` |
| `G-LR-REMOVED` | S1237, S1369 | 14 goldens `tests/golden/removed/word-*`, one per word of the table; 0 tracked `.ozen` files outside that folder and `tests/golden/silent/` that give `SYN018`; self-test ends with `0 failed` |
| `G-LR-GRAMMAR` | S1240, S1262 | `G-CORE-GRAMMAR` exits 0; 0 of the twelve removed rule names in `core/grammar.ebnf` and `core/src/rules.def` (from P1-8 on; before that, the names of the constructs already removed); the alternatives of the rule `decl` equal the list of S1262; 0 dictionary entries for removed words in `core/fuzz/ozen.dict` |
| `G-LR-LANG-ITEMS` | S1278, S1279, S1282 | `lang-items: <n> rows, 0 not declared, 0 literals outside the table and the allow list`; every line of `scripts/lang-items-allow.txt` has a reason; the table of §4.15 equals the file; self-test ends with `0 failed` |
| `G-LR-FIELDS` | S1265, S1269 | the table of §4.15 equals `ozen debug fields` (empty diff of the lines `kind field`); every field appears in backticks in `reference/language.md` (0 missing) |
| `G-LR-ANNOTATIONS` | S1270, S1271, S1276 | the table of §4.15 equals `ozen debug annotations` in names and in targets (empty diff); `annotations: <n> files, <n> checked, 0 with NAM022`, n the number of tracked `.ozen` files outside the tests of unknown annotations; self-test ends with `0 failed` |
| `G-LR-DIAG` | S1360, S1361 | the eleven lines after `REC007` equal the expected list; 0 deleted lines; `core/tests/diag-retired.txt` equals the seven codes; 0 golden outputs show a retired code; 0 uses of a retired `OZNI_D_*` name in `core/src` and `cli/src`; `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND`, `G-STD-PHRASES`, `G-TYPE-SEVERITY-TABLE` exit 0 |
| `G-LR-STD` | S1364, S1395, S1396, S1397, S1374 | `ozen debug std-check` ends with `result ok errors=0 warnings=0 infos=0`; 0 old forms and 0 removed vocabulary in `stdlib/`; `Tofu` and `Banana` have `prep`; the `provenance:` line of `G-STD-PROVENANCE` equals `tests/lr/stdcheck-durations-at-start.txt`; self-test ends with `0 failed` |
| `G-LR-STD-SAME` | S1365, S1297 | `std-same: 33 actions, 0 differences` between `tests/lr/definitions-at-start.json` and the current definitions, after the forms are made equal (the one output written differently, `boilWater`'s, is compared as its effect); `Mixture` and `Assembly` have no axes; self-test ends with `0 failed` |
| `G-LR-SAMPLES` | S1367, S1368 | `G-SAMPLE-CHECK` exits 0; 0 `servings:` inside a `choose` in `samples/`; 0 old forms in `samples/`; 0 lines removed from an `expect.yaml` since `lr-start` that are not in `tests/lr/changed-expect.txt` |
| `G-LR-SAMPLES-SCHEDULE` | S1366 | `schedules: <n> runs, 0 differ`, n the number of runs of the samples without a `choose`; self-test ends with `0 failed` |
| `G-LR-GOLDEN-ACCOUNTED` | S1380 | `accounted: <n> changed outputs, <n> listed`: each expected output of a golden of `lr-start` that differs now is a line of `tests/lr/changed-outputs.txt` with one of the reasons `syntax-dump`, `composite-type`, `dish-label`, `choice`, `conversion`, `new-diagnostic`, `entry-dishes`, `make-trail`, `registry-list`, `level`, `schema-version`, `input-changed`; the file has no line for an output that did not change, and a deleted golden is in `scripts/retired-tests.txt`; self-test ends with `0 failed` |
| `G-LR-FORMATS` | S1356 | `formats: <n> inputs, 0 differ`, n at least the number of goldens and sample runs; for the sample entries, `bundle` gives the same diagnostics too; self-test ends with `0 failed` |
| `G-LR-IR-INVARIANT` | S1377, S1378 | `ir-invariant: <n> results, 0 problems`, n at least 300; self-test ends with `0 failed` |
| `G-LR-CLI` | the CLI cases of §5.2 pass | `cli: 9 cases, 0 failed` |
| `G-LR-REND` | the renderer tests of §5.2 pass | `# fail 0` |
| `G-LR-SCHEMA` | S1399, S1400 | `G-API-SCHEMA` exits 0; the schema and an output both say version 2; the input of a plate in the schema defines `dish` and `choice`, and needs `node` and `part` or `choice` (`inputs: 6 checked, 0 wrong`); `schema: <n> results, 0 invalid` over the goldens and samples that print JSON |
| `G-LR-NO-OLD-FORMS` | S1369, S1373 | 0 matches of the old forms (`: T<`, `-> T`, `uses ... for`, `kitchen X : Options`, `Person {`, `people: [`) in tracked `.ozen` files and in the `ozen` code blocks of the documents, outside `tests/golden/removed/`, `tests/golden/silent/`, the two goldens that check that `Person` is not defined (`people/diner-type`, `people/allergy-undefined-record-fields`) and the plans; `Person {` counts only where `Person` is a whole word, not in `perPerson {` |
| `G-LR-DOCS` | S1370, S1371, S1372 | `G-DS-REFGEN` and `G-DS-REFERENCE` exit 0; every word of the table of S1237 is in the section of removed syntax of `reference/language.md` (0 missing); each count at least 1; 0 removed constructs in `docs/concept.md` outside its section on removed syntax |
| `G-LR-REPLACED` | D188 | the table of replaced items in §9 has a row for each of the 14 items that D188 names |
| `G-LR-SCOPE` | only the files of §4.17 change | 0 files outside `scripts/lr-scope.txt` in the commits of `LR`; the file has no line that matches every path; every line of the file starts with a path that §4.17 names |
| `G-LR-SELFTESTS` | new checkers have self-tests | each count 1; `G-REPO-SELFTESTS` exits 0 |
| `G-LR-VERSION` | S1376 | `G-REPO-VERSION` exits 0; `VERSION` holds D190's value |
| `G-LR-AUDIT` | P7-3 | at least 1 audit record |

```bash
# G-LR-DECISIONS (37, 0, 37)
grep -c '^### D[0-9]*\. .*\[decided\]' $PLAN_LR
grep -c '^### D[0-9]*\. .*\[open\]' $PLAN_LR
grep -c '^- \*\*Decision:\*\*' $PLAN_LR

# G-LR-COVERAGE (empty output, then 0)
diff <(sed -n '/^## 4\./,/^## 5\./p' $PLAN_LR | grep -oE '\*\*S[0-9]+\*\*' | tr -d '*' | sort -u) \
     <(sed -n '/^### 5\.3/,/^## 6\./p' $PLAN_LR | grep -oE '^\| S[0-9]+' | tr -d '| ' | sort -u)
sed -n '/^## 8\./,/^## 9\./p' $PLAN_LR | grep '^- ' | grep -vc 'Reason a command cannot decide:'

# G-LR-PLAN-NAMES, G-LR-PLAN-TESTS
scripts/check-plan-tests.sh $PLAN_LR
scripts/check-plan-tests.sh --mutations $PLAN_LR

# G-LR-RANGES
git rev-parse --verify rc-end && git rev-parse --verify lr-start
for g in G-RC-SCOPE G-RC-GOLDEN-SAME G-RC-STD-SAME G-RC-DIAG G-RC-VERSION G-FB-PRELUDE G-RF-GOLDEN-COUNT G-QC-GOLDEN-ARGS G-PLAN-TESTS-EXIST; do
  scripts/goals.sh $g > /dev/null 2>&1; echo "$g exit $?"; done
grep -cE '^- Earlier goal: G-[A-Z0-9-]+ — (rule [123]|D158)' $PLAN_LR     # at least 26

# G-LR-GOLDEN
for d in removed actiondef defs langitems argcheck composite result config people control stages silent; do
  [ -d tests/golden/$d ] && scripts/run-golden.sh $OZ tests/golden/$d | tail -n 1; done

# G-LR-SILENT
scripts/check-silent-cases.py --plan $PLAN_LR tests/golden/silent tests/cli     # reads the table of §4.18: each code and each text of a row must be in its golden's output; a CLI test named by a row must exist
scripts/test-check-silent-cases.sh | tail -n 1

# G-LR-REMOVED
scripts/check-removed.sh $OZ --plan $PLAN_LR       # one golden per word of the table; then every tracked .ozen file through check
scripts/test-check-removed.sh | tail -n 1

# G-LR-GRAMMAR (exit 0, 0, empty, 0)
scripts/goals.sh G-CORE-GRAMMAR > /dev/null 2>&1; echo "exit $?"
grep -cwE 'parallel|branch|for|macro|quote|splice|where|where_item|requires|tool|resource|link' <(grep -oE '^[a-z_]+ +:=' core/grammar.ebnf; grep -oE 'OZNI_RULE\([a-z_]+\)' core/src/rules.def)
diff <(sed -n '/^decl  *:=/,/;/p' core/grammar.ebnf | grep -oE '\b[a-z_]+\b' | grep -vx decl | sort -u) \
     <(printf '%s\n' dimension unit axis enum trait ingredient kind vessel dirt alias rule property source action extend recipe menu kitchen options type_decl | sort -u)
grep -cE '^"(parallel|branch|macro|quote|for|where|requires|tool|resource|<->)"' core/fuzz/ozen.dict

# G-LR-LANG-ITEMS
scripts/check-lang-items.py --table core/src/lang_items.def --std stdlib --core core/src --allow scripts/lang-items-allow.txt
grep -vcE '^[A-Za-z]+ +# .+' scripts/lang-items-allow.txt        # 0: each line is a word and a reason
diff <(sed -n '/^\*\*Compiler-known names\*\*/,/^### 4\.16/p' $PLAN_LR | grep '^| ' | sed 1,2d | cut -d'|' -f3 | grep -oE '`[A-Za-z]+`' | tr -d '`' | sort -u) \
     <(grep -oE '^OZNI_LANG\([A-Za-z]+' core/src/lang_items.def | cut -d'(' -f2 | sort -u)
scripts/test-check-lang-items.sh | tail -n 1

# G-LR-FIELDS (empty, 0)
diff <(scripts/plan-tables.py fields $PLAN_LR) <($OZ debug fields | awk '{print $1, $2}' | sort)
$OZ debug fields | awk '{print $2}' | sort -u | while read -r f; do grep -qF -- "\`$f\`" reference/language.md || echo "$f"; done | wc -l

# G-LR-ANNOTATIONS
diff <(scripts/plan-tables.py annotations $PLAN_LR) <($OZ debug annotations | sort)       # lines "name: target, target"
scripts/check-annotations.sh $OZ          # every tracked .ozen file through check, without --record
scripts/test-check-annotations.sh | tail -n 1

# G-LR-DIAG
diff <(sed -n '/REC007/,$p' core/src/diag_codes.def | sed 1d | tr -d ' ') <(printf 'OZNI_DIAG(%s)\n' SYN018,SYN,removedSyntax,ERROR NAM023,NAM,unknownField,ERROR NAM024,NAM,reservedName,ERROR TYP027,TYP,effectLost,ERROR TYP028,TYP,effectForm,ERROR TYP029,TYP,declarationKind,ERROR TYP030,TYP,peopleCount,ERROR TYP031,TYP,pickUnmatched,ERROR TYP032,TYP,durationMissing,ERROR KIT005,KIT,vesselMissing,ERROR ASM009,ASM,notEvaluated,INFO)
git diff lr-start -- core/src/diag_codes.def | grep -c '^-OZNI_DIAG'
diff <(sort core/tests/diag-retired.txt) <(printf '%s\n' LIN004 NAM016 SYN012 SYN013 SYN014 TYP010 TYP016)
grep -rlE '(LIN004 parallelConsume|SYN012 quotePlacement|SYN013 spliceOutsideQuote|SYN014 macroBody|NAM016 undefinedInMacro|TYP016 spliceNotName|TYP010 whereUnsatisfied)' tests/golden --include='*.out' | wc -l
grep -cE 'OZNI_D_(LIN_parallelConsume|SYN_quotePlacement|SYN_spliceOutsideQuote|SYN_macroBody|NAM_undefinedInMacro|TYP_spliceNotName|TYP_whereUnsatisfied)' core/src/*.c cli/src/*.c | awk -F: '{n+=$2} END {print n}'
for g in G-CORE-DIAG-REGISTRY G-CORE-DIAG-APPEND G-STD-PHRASES G-TYPE-SEVERITY-TABLE; do scripts/goals.sh $g > /dev/null 2>&1; echo "$g exit $?"; done

# G-LR-STD
$OZ debug std-check | tail -n 1
git grep -cE ': T[<,)]|-> T\b|uses .* for |^resource |steps \{ *boil|^enum FatLevel|before dessert|@info' -- stdlib | wc -l
$OZ debug definitions | python3 -c 'import json,sys; d=json.load(sys.stdin); print(sum("prep" in i.get("axes", []) for i in d["ingredients"] if i["name"] in ("Tofu", "Banana")))'    # 2
scripts/goals.sh G-STD-PROVENANCE 2>&1 | grep -oE 'provenance: [0-9]+ values' | diff - tests/lr/stdcheck-durations-at-start.txt
scripts/test-stdcheck-takes.sh | tail -n 1

# G-LR-STD-SAME
scripts/check-std-same.py --before tests/lr/definitions-at-start.json --ozen $OZ --composite-axes
scripts/test-check-std-same.sh | tail -n 1

# G-LR-SAMPLES (exit 0, 0, 0)
scripts/goals.sh G-SAMPLE-CHECK > /dev/null 2>&1; echo "exit $?"
grep -rnE 'choose .*servings:' samples | wc -l
git grep -cE 'kitchen [A-Za-z]+ *: *Options|Person \{|people: \[' -- samples | wc -l
git diff lr-start -- 'samples/*/expect.yaml' | grep -E '^-[^-]' | sed 's/^-//' | grep -vxFf tests/lr/changed-expect.txt | wc -l

# G-LR-SAMPLES-SCHEDULE
scripts/check-sample-schedules.py --before tests/lr/schedules-at-start --ozen $OZ samples
scripts/test-check-sample-schedules.sh | tail -n 1

# G-LR-GOLDEN-ACCOUNTED
scripts/check-golden-accounted.py --base lr-start --list tests/lr/changed-outputs.txt tests/golden
scripts/test-check-golden-accounted.sh | tail -n 1

# G-LR-FORMATS
scripts/check-format-same.py --ozen $OZ tests/golden samples      # each input: check as text, as JSON and as SARIF; compares code, span and arguments
scripts/test-check-format-same.sh | tail -n 1

# G-LR-IR-INVARIANT
scripts/check-ir-invariant.py --ozen $OZ --schema schemas/result.schema.json tests/golden samples
scripts/test-check-ir-invariant.sh | tail -n 1

# G-LR-CLI
d=$(mktemp -d); cp tests/cli/lib.sh tests/cli/lr-*.sh "$d"; scripts/run-cli-tests.sh $OZ "$d" 2>&1 | tail -n 1; rm -rf "$d"

# G-LR-REND
node --test --test-reporter=tap 'renderers/test/lr-*.test.mjs' 2>&1 | grep -E '^# (pass|fail)'

# G-LR-SCHEMA
scripts/goals.sh G-API-SCHEMA > /dev/null 2>&1; echo "exit $?"
grep -c '"const": 2' schemas/result.schema.json
(cd samples/curryRice && $OZ check --format json | grep -c '"schemaVersion":2')
python3 -c 'import json; p=json.load(open("schemas/result.schema.json"))["$defs"]["irnode"]["properties"]["inputs"]["items"]["properties"]; print(sum(k in p for k in ("dish", "choice")))'   # 2
python3 -c '
import json, jsonschema
d = json.load(open("schemas/result.schema.json"))["$defs"]
v = jsonschema.Draft202012Validator({"$defs": d, "$ref": "#/$defs/irnode/properties/inputs/items"})
cases = [({"node": 1, "part": None}, True), ({"node": 1, "part": None, "dish": "rice"}, True), ({"choice": 0}, True),
         ({"dish": "rice"}, False), ({"node": 1, "part": None, "choice": 0}, False), ({"choice": -1}, False)]
print("inputs: %d checked, %d wrong" % (len(cases), sum(v.is_valid(i) != ok for i, ok in cases)))'
scripts/check-ir-invariant.py --validate-only --ozen $OZ --schema schemas/result.schema.json tests/golden samples | tail -n 1

# G-LR-NO-OLD-FORMS (0)
git grep -nE ': T[<,)]|-> T\b|uses [^\n]* for |kitchen [A-Za-z]+ *: *Options|(^|[^A-Za-z])Person \{|people: \[' -- '*.ozen' 'README.md' 'cli/README.md' 'reference/*.md' 'docs/concept.md' 'site/index.html' \
  ':!tests/golden/removed' ':!tests/golden/silent' ':!tests/golden/people/diner-type.ozen' \
  ':!tests/golden/people/allergy-undefined-record-fields.ozen' | wc -l

# G-LR-DOCS
for g in G-DS-REFGEN G-DS-REFERENCE; do scripts/goals.sh $g > /dev/null 2>&1; echo "$g exit $?"; done
sed -n '/^- \*\*S[0-9]*\*\* Each construct of this table/,/^- \*\*S/p' $PLAN_LR | grep '^  | `' | cut -d'|' -f3 | sed 's/^ *`//; s/` *$//' |
  while read -r w; do sed -n '/^## Removed syntax/,/^## /p' reference/language.md | grep -qF -- "$w" || echo "$w"; done | wc -l
for w in 'options ' 'diners' 'Food<' 'takes ' 'meta {' 'removedSyntax'; do grep -cF -- "$w" reference/language.md; done
for w in 'Food<' 'options ' 'diners' 'takes ' 'effectLost'; do grep -cF -- "$w" docs/concept.md; done
awk '/^### 4\.8 Removed/{skip=1} /^### 4\.9|^## 5\./{skip=0} !skip' docs/concept.md |
  grep -cE 'parallel \{|branch [a-zA-Z]+ \{|^ *macro |quote \{|(^|[^{ ])\$[a-z]|[(,=] +\$[a-z]|for [a-z]+ in |\) *(-> *[A-Za-z<>:, ()]+)? *where |\) *requires |^ *tool |^ *resource |<->|before any use|uses [^\n]* for |steps \{ *[a-z]+;|kitchen [A-Za-z]+ *: *Options'

# G-LR-REPLACED (at least 14)
sed -n '/^## 9\./,/^## 10\./p' $PLAN_LR | grep -cE '^\| S[0-9]+ \|'

# G-LR-SCOPE (0, 0)
for c in $(git rev-list --no-merges $LR); do git diff-tree --no-commit-id --name-only -r $c; done | sort -u | grep -vxEf scripts/lr-scope.txt | wc -l
grep -cxE '\.\*|\.\+' scripts/lr-scope.txt
scripts/plan-tables.py scope-check $PLAN_LR scripts/lr-scope.txt | tail -n 1       # scope: <n> lines, 0 outside 4.17

# G-LR-SELFTESTS
for s in check-silent-cases.py check-removed.sh check-lang-items.py check-annotations.sh check-std-same.py check-sample-schedules.py check-golden-accounted.py check-format-same.py check-ir-invariant.py plan-tables.py; do
  grep -c "^scripts/$s scripts/test-" scripts/selftests.txt; done
scripts/goals.sh G-REPO-SELFTESTS > /dev/null 2>&1; echo "exit $?"

# G-LR-VERSION
scripts/goals.sh G-REPO-VERSION > /dev/null 2>&1; echo "exit $?"
cat VERSION

# G-LR-AUDIT (at least 1)
grep -cE '^- Coverage audit: [0-9]+ findings, [0-9]+ taken' $PLAN_LR
```

New checkers come with a self-test that feeds a broken input and expects a failure. `scripts/plan-tables.py` prints the tables of §4.15 of this plan in the form of the `ozen debug` outputs, and checks the scope file against §4.17. `scripts/check-annotations.sh` replaces `scripts/check-record-annotations.sh`, which D159 retires with its goal. `scripts/check-std-same.py` reads the two definition outputs and makes the forms equal before it compares: a parameter type `T<...>` and `Food<...>`, an output `T<...>` and the first food parameter's name, and a duration in `uses ... for` and in `takes`. `scripts/check-golden-accounted.py` looks at each golden whose input is byte-for-byte the input of `lr-start` and whose output differs.

### 5.2 Tests

- Every test input is written new for this plan, with the vocabulary of `std` and small definitions of its own.
- Expected values come from the spec in §4, written by hand. The checkers read the outputs and the schema and share no code with the core.
- A golden is `tests/golden/<dir>/<name>.ozen` with `// args:` on its first line, and `<name>.out`. New goldens go in new folders only, because earlier plans fixed the number of files of some existing folders (§3.7).
- The golden of a silent case holds the smallest input that showed the case in the review, and expects the codes or the texts of its row. The six rows that need two runs are CLI tests.
- A golden for "no diagnostic here" (a no-effect or boundary row that already passes at `lr-start`) cannot be seen failing first; each is listed in `scripts/red-first-exceptions.txt` with the row it belongs to.

| Test | What it decides | Main task |
| --- | --- | --- |
| `cgolden/removed/*` | S1237 to S1239, S1362: one file for each word, recovery, the reserved words | P1-1 to P1-6 |
| `cgolden/actiondef/*` | §4.2: one behaviour each, by the diagnostics, `debug ir` or `debug schedule` | P1-4, P1-5 |
| `cgolden/defs/*` | §4.3 and §4.4: one file for each position of a name, each row of the kinds, the fields, `meta`, the annotations | P2-2 to P2-5 |
| `cgolden/langitems/*` | S1280 | P2-1 |
| `cgolden/argcheck/*` | §4.6 | P3-1 |
| `cgolden/composite/*` | §4.7, by `debug steps` (types) and the diagnostics | P3-2 to P3-4 |
| `cgolden/result/*` | §4.8 | P3-5 |
| `cgolden/config/*` | §4.9 | P1-6, P2-6, P4-1 |
| `cgolden/people/*` | §4.10, by `debug ir`, the JSON and the diagnostics | P4-1 to P4-3 |
| `cgolden/control/*` | §4.11 | P5-1 |
| `cgolden/stages/*` | §4.12 | P5-2 |
| `cgolden/silent/*` | S1379: the 80 rows of §4.18 | the task of each row's item |
| `cli/lr-config-lookup`, `cli/lr-config-options`, `cli/lr-config-flags` | S1324, S1320, S1325, S1329 | P1-6, P4-1 |
| `cli/lr-formats-same`, `cli/lr-emits-same` | S1356, S1357 | P5-2 |
| `cli/lr-debug-fields`, `cli/lr-levels-unknown-flag`, `cli/lr-retired-select` | S1269, S1277, S1362 | P2-4, P2-5, P1-1 |
| `cli/lr-stdlib-check` | S1364: `ozen check stdlib` | P1-7 |
| `rtest/lr-diag-text` | S1363: each of the eleven diagnostics in `ja` and `en` | P6-1 |
| `rtest/lr-dish-label-text`, `rtest/lr-choice-text` | S1316, S1341 in the recipe text and the schedule text | P6-1 |
| the nine `sh/test-check-*.sh` of `G-LR-SELFTESTS`, and `sh/test-stdcheck-takes.sh` | each checker fails on an input broken in the way it is meant to catch | with each checker |

The new goldens number about 300 (74 silent cases, 14 removed constructs, and about 210 in the other folders; §5.3 names each). The CLI cases are 9, the renderer tests 3. The goldens that this plan deletes are those that test a removed construct and nothing else (about 50); the tasks that delete them list them in `scripts/retired-tests.txt`.

Commands decide everything in §4. §8 holds what reads well and what a writer would expect, which no command decides.
### 5.3 Coverage table

Aspects: Normal, Boundary, No-effect condition, Side effects, Time and order, Persistence, Real path, Data completeness, Platform path, Docs match, Fixed premise. "Persistence" does not apply (nothing is stored between runs). "Platform path": the core is one code base for every platform and `G-PLAT-CI` runs the goldens on each; the rows marked so are the ones where the CLI and the public API reach the core by different code. A test named `cgolden/<dir>/<name>` is `tests/golden/<dir>/<name>.ozen` with its `.out`.

| S item | Aspect | Test or goal | How to break it | Main task |
| --- | --- | --- | --- | --- |
| S1237 | Data completeness | `cgolden/removed/word-*` (14 files, one for each row; `G-LR-REMOVED` counts them against the table) | accept the construct | P1-2, P1-3, P1-5, P1-6 |
| S1237 | Normal | `cgolden/silent/branch-binding` | keep `parallel` and drop the names | P1-2 |
| S1237 | Docs match | `G-LR-DOCS` (the reference lists every row) | leave a row out of the reference | P6-2 |
| S1238 | Normal | `cgolden/removed/recover-block`, `cgolden/removed/recover-line`, and a second, independent error after the construct in each `cgolden/removed/word-*` | stop parsing at the first `SYN018` | P1-2 |
| S1239 | No-effect condition | `cgolden/removed/reserved-words` (the seven words as names; `requires:` as a field) | free the words | P1-2 |
| S1240 | Data completeness | `G-LR-GRAMMAR` | leave `macro` in `rules.def` | P1-2, P1-3 |
| S1241 | Fixed premise | `cgolden/control/if-else`, `cgolden/control/repeat-count` | reject `else if` | P5-1 |
| S1242 | Fixed premise | the existing `cgolden/decl/local`, `cgolden/modules/import-forms`, `cgolden/actions/extend-order`, `cgolden/actions/composite-expand` (`G-CORE-GOLDEN`), `cgolden/actiondef/extend-undefined` (P7-3) | remove `extend` | P1-8 |
| S1243 | Normal | `cgolden/actiondef/food-param`, `cgolden/actiondef/ingredient-param` | accept only `Food` | P1-4 |
| S1244 | No-effect condition | `cgolden/actiondef/no-typevar` | keep the one-letter rule | P1-4 |
| S1245 | Normal | `cgolden/actiondef/out-param` | apply the effects to the first argument | P1-4 |
| S1245 | Boundary | `cgolden/actiondef/out-second-param` (the output names the second food parameter) | apply the effects to the first argument | P1-4 |
| S1246 | Normal | `cgolden/actiondef/out-bare` | reset the state of the result | P1-4 |
| S1247 | No-effect condition | `cgolden/actiondef/out-undefined`, `cgolden/silent/output-unbound` | make a new ingredient from the name | P1-4 |
| S1248 | No-effect condition | `cgolden/actiondef/effect-form` (each of the six forms: `>=`, `<=`, `!=`, `|`, `contains`, a trait), `cgolden/silent/effect-form` | ignore the form as today | P1-4 |
| S1249 | No-effect condition | `cgolden/silent/effect-value`, `cgolden/silent/effect-axis` | skip the check when the action is not called | P1-4 |
| S1249 | Normal | `cgolden/actiondef/effect-parameter-value` (`shape: cut(style, size)`) | reject a parameter as a value | P1-4 |
| S1250 | Normal | `cgolden/actiondef/out-tuple` | give one value | P1-4 |
| S1251 | No-effect condition | `cgolden/actiondef/out-tuple-part` | make the part on any ingredient | P1-4 |
| S1252 | Normal | `cgolden/actiondef/takes-range`, `cgolden/actiondef/takes-parameter`, `cgolden/actiondef/takes-call` | read only literal ranges | P1-5 |
| S1252 | Time and order | `cgolden/actiondef/takes-variant` (each variant its own time, seen in `debug schedule`) | use the first variant's time for all | P1-5 |
| S1253 | No-effect condition | `cgolden/silent/takes-undefined` | check at the call only | P1-5 |
| S1254 | No-effect condition | `cgolden/silent/duration-name`, `cgolden/actiondef/takes-missing-variant`, `cgolden/defs/fields-false` (P7-3) | default to 0 s | P1-5 |
| S1254 | Boundary | `cgolden/actiondef/takes-not-needed` (`combine: true`, `steps`, `clean`, `wipe`) | ask every action for `takes` | P1-5 |
| S1255 | No-effect condition | `cgolden/actiondef/time-name` | keep reading a parameter named `time` | P1-5 |
| S1256 | Normal | the existing `cgolden/until/*` (`G-CORE-GOLDEN`), `cgolden/actiondef/takes-until` | give 0 s when the argument is left out | P1-5 |
| S1257 | Normal | `cgolden/actiondef/unattended-takes` | read it on the action only | P1-5 |
| S1257 | No-effect condition | `cgolden/actiondef/unattended-uses` | keep reading it on `uses` | P1-5 |
| S1257 | Data completeness | `cgolden/actiondef/unattended-variant`, `cgolden/actiondef/unattended-action` | read it on the `takes` line only | P1-5 |
| S1382 | Normal | `cgolden/actiondef/source-takes` (`ASM007` for a provisional duration) | drop the mark | P1-5 |
| S1382 | No-effect condition | `cgolden/actiondef/source-uses` | keep reading it on `uses` | P1-5 |
| S1383 | Boundary | `cgolden/actiondef/takes-zero` | reject 0 s | P1-5 |
| S1384 | No-effect condition | `cgolden/actiondef/convert-no-args` | apply the arguments to the new value | P1-4 |
| S1384 | Fixed premise | `G-LR-STD-SAME` (`boilWater` still gives `doneness: done`) | return `Water` in its initial state | P1-7 |
| S1385 | Normal | `cgolden/actiondef/equipment-param`, `cgolden/argcheck/sorts` | read a bare trait as a food requirement | P1-4 |
| S1258 | Data completeness | `cgolden/defs/name-*` (21 files, one for each position), `cgolden/defs/name-builtins` (each built-in function and constructor of §4.15 resolves) | leave field expressions unresolved | P2-2 |
| S1258 | Normal | `cgolden/silent/leaves-undefined`, `cgolden/silent/takes-undefined`, `cgolden/silent/rule-unknown`, `cgolden/silent/check-undefined` | leave field expressions unresolved | P2-2 |
| S1259 | No-effect condition | `cgolden/defs/unused-definition` | check a definition when it is called | P2-2 |
| S1260 | No-effect condition | `cgolden/silent/local-unchecked`, `cgolden/defs/local-same` | skip the wrapped declaration | P2-2 |
| S1261 | Data completeness | `cgolden/defs/kind-*` (20 files, one for each row, each with a wrong kind and, where a row allows several, each allowed kind), `cgolden/defs/uses-args-inherited` (P7-3) | match a parent by its text | P2-3 |
| S1261 | Normal | `cgolden/silent/parent-kind`, `cgolden/silent/uses-kind`, `cgolden/silent/ingredient-type-kind`, `cgolden/silent/plate-on-kind`, `cgolden/silent/unit-dim` | match a parent by its text | P2-3 |
| S1262 | Data completeness | `G-LR-GRAMMAR` (the declaration rules of the grammar equal the list) | keep `tool` | P1-3 |
| S1263 | Normal | `cgolden/defs/hands-builtin` (no `resource` in `std`; `uses hands` works) | look `hands` up as a definition | P1-3 |
| S1264 | No-effect condition | `cgolden/silent/unit-dim` | take the dimension of the expression | P2-3 |
| S1265 | Data completeness | `cgolden/defs/fields-known` (one declaration of each kind with every field of §4.15: no diagnostic), `cgolden/defs/fields-unknown` (one unknown field in each kind); `G-LR-FIELDS` compares the table with `ozen debug fields` | ignore unknown fields | P2-4 |
| S1265 | Normal | `cgolden/silent/field-typo` | ignore unknown fields | P2-4 |
| S1266 | No-effect condition | `cgolden/silent/props-dim`, `cgolden/silent/props-enum`, `cgolden/defs/fields-sort` (a quantity where a name is wanted: `TYP015`) | read a value without checking | P2-4 |
| S1267 | No-effect condition | `cgolden/silent/props-typo` | ignore unknown keys | P2-4 |
| S1386 | No-effect condition | `cgolden/silent/heating-keys` | read the keys it knows | P2-4 |
| S1386 | Normal | `G-LR-STD` (the `heating` sections of `std` pass) | reject `par` as a key | P2-4 |
| S1387 | No-effect condition | `cgolden/silent/body-marker`, `cgolden/defs/marker-in-parts` (a bare part name passes) | ignore bare words | P2-4 |
| S1388 | No-effect condition | `cgolden/silent/uses-args`, `cgolden/defs/uses-args-known` (`HeatSource<stovetop>`, `FryingPan<heated: heat>` pass) | check at level 2 only | P2-3 |
| S1268 | Normal | `cgolden/defs/meta-ignored` (`debug ir` and `debug schedule` equal with and without `meta`) | reject `meta` | P2-4 |
| S1268 | Boundary | `cgolden/defs/meta-syntax-error` | skip the content unparsed | P2-4 |
| S1269 | Docs match | `G-LR-FIELDS`, `cli/lr-debug-fields` | print a field that is not in the table | P2-4 |
| S1270 | No-effect condition | `cgolden/silent/annotation-typo`, `cgolden/defs/annotation-property` (a `property` name passes) | diagnose with the record checks only | P2-5 |
| S1270 | Real path | `G-LR-ANNOTATIONS` (every tracked `.ozen` outside the tests of this item: 0 `NAM022`) | leave `chilled` out of the table | P2-5 |
| S1271 | Data completeness | `cgolden/defs/annotation-targets` (each annotation on each allowed target and on one other target), `cgolden/defs/annotation-record-off` (a record annotation on a wrong target, with the record checks off: no diagnostic, as the record plan's `marks-off`), `G-LR-ANNOTATIONS` (the table equals `ozen debug annotations` in names and targets) | allow every target | P2-5 |
| S1271 | Normal | `cgolden/silent/annotation-target` | allow every target | P2-5 |
| S1272 | No-effect condition | `cgolden/silent/annotation-dim`, `cgolden/silent/annotation-keepwarm-name`, `cgolden/defs/annotation-args` | read the number without its unit | P2-5 |
| S1273 | No-effect condition | `cgolden/defs/annotation-info` | keep `info` in the table | P2-5 |
| S1274 | No-effect condition | `cgolden/silent/annotation-two-timings` | take the first and ignore the second | P2-5 |
| S1275 | No-effect condition | `cgolden/silent/annotation-target` | accept it with no effect | P2-5 |
| S1276 | Docs match | `G-LR-ANNOTATIONS` | print names only | P2-5 |
| S1277 | No-effect condition | `cgolden/silent/levels-unknown`, `cli/lr-levels-unknown-flag` | accept any three capital letters | P2-5 |
| S1278 | Fixed premise | `G-LR-LANG-ITEMS` | add `str_is(name, "Hazard")` in `sema.c` | P2-1 |
| S1279 | Data completeness | `G-LR-LANG-ITEMS` | remove `Assembly` from `stdlib/` | P2-1 |
| S1280 | No-effect condition | `cgolden/silent/std-replaced`, `cgolden/langitems/reserved-each-kind`, `cgolden/config/kitchen-reserved-name` (P7-3) | keep the info `NAM006` | P2-1 |
| S1280 | Boundary | `cgolden/langitems/non-definition-names` (a `let`, a parameter and a kitchen entry named `plate`; `extend action plate`: no `NAM024`) | reserve the word everywhere | P2-1 |
| S1280 | Boundary | `cgolden/langitems/other-name-override` (a name of `std` that is not in the table can still be overridden, with `NAM006`) | reserve every name of `std` | P2-1 |
| S1281 | Normal | `G-LR-LANG-ITEMS` (the row `Assembly` is declared), `cgolden/composite/assembly-type` | leave `Assembly` undeclared | P2-1, P3-4 |
| S1282 | Fixed premise | `G-LR-LANG-ITEMS` (the value rows equal the declared values) | add a value to `enum Preference` in `std` only | P2-1 |
| S1283 | Normal | `cgolden/silent/positional-swap`, `cgolden/silent/food-for-time`, `cgolden/silent/quantity-for-food`, `cgolden/silent/string-for-food`, `cgolden/silent/enum-quantity` | check food and quantity parameters only | P3-1 |
| S1283 | Data completeness | `cgolden/argcheck/sorts` (each of the four sorts passed for each other sort) | check food and quantity parameters only | P3-1 |
| S1283 | Boundary | `cgolden/argcheck/list-for-food` (a list for a food parameter passes and is combined; a single food for `[Food]` is `TYP015`) | reject a list for a food parameter | P3-1 |
| S1284 | No-effect condition | `cgolden/silent/enum-other`, `cgolden/argcheck/enum-other-enum` (a value of another enum) | accept any defined name | P3-1 |
| S1285 | No-effect condition | `cgolden/silent/default-enum`, `cgolden/silent/default-dim` | check a default when it is used | P3-1 |
| S1286 | Boundary | `cgolden/argcheck/too-many`, `cgolden/silent/make-args` | drop the extra arguments | P3-1 |
| S1287 | No-effect condition | `cgolden/silent/make-args`, `cgolden/silent/make-not-recipe`, `cgolden/argcheck/make-sort` (`servings: "four"`: `TYP015`) | drop unknown named arguments | P3-1 |
| S1288 | No-effect condition | `cgolden/silent/list-non-food` | skip the whole call | P3-1 |
| S1289 | Side effects | `cgolden/argcheck/error-once` (one diagnostic for an undefined argument, none at the call) | report `TYP015` for the error value | P3-1 |
| S1290 | No-effect condition | `cgolden/silent/buy-dim`, `cgolden/argcheck/assemble-amount` | take any known quantity | P3-1 |
| S1291 | No-effect condition | `cgolden/silent/serve-after`, `cgolden/argcheck/serve-duplicate` | read the number without its unit | P3-1 |
| S1292 | No-effect condition | `cgolden/silent/plate-word`, `cgolden/argcheck/choose-word` | treat every word but `shared` as `perPerson` | P3-1 |
| S1293 | No-effect condition | `cgolden/silent/builtin-args` | return unknown | P3-1 |
| S1294 | No-effect condition | `cgolden/silent/definition-as-value`, `cgolden/silent/record-as-value` | bind unknown | P3-1 |
| S1294 | Fixed premise | the existing `cgolden/egg/list-bound` (a bound list stays allowed; `G-CORE-GOLDEN`) | reject a list as a value | P3-1 |
| S1295 | Boundary | `cgolden/silent/tuple-fewer`, `cgolden/argcheck/tuple-more` | bind what there is | P3-1 |
| S1296 | Normal | `cgolden/composite/display` | print the mixture's own `doneness` | P3-2 |
| S1297 | Fixed premise | `G-LR-STD-SAME` (the declared axes of `Mixture` and `Assembly` are empty) | keep `axes: doneness, prep` | P3-2 |
| S1298 | Normal | `cgolden/composite/requirement-leaves` | read the mixture's own axes | P3-2 |
| S1299 | Normal | `cgolden/silent/mixture-shell`, `cgolden/composite/bound-equals-list` (four requirements, each in both forms, the same output) | read the mixture's own axes for a bound value | P3-2 |
| S1300 | Boundary | `cgolden/composite/leaf-without-axis`, `cgolden/composite/leaf-without-axis-below` (P7-3) | let a missing axis satisfy `:` | P3-2 |
| S1301 | Data completeness | `cgolden/composite/traits` (a requirement `Food<Meat>` on two meats and on meat with a vegetable; `whip([cream, sugar])`; the safety, liquid and allergen checks on a composite with one such leaf) | test a required trait on any leaf | P3-2 |
| S1302 | Fixed premise | `cgolden/composite/contains-leaves` (one leaf of the type that fails, among two) | match `contains` against one leaf | P3-2 |
| S1303 | Normal | `cgolden/silent/mixture-effects`, `cgolden/composite/effect-each-axis` (`browning`, `shape`, `prep`) | raise `doneness` only | P3-2 |
| S1304 | Boundary | `cgolden/composite/effect-raise` (a leaf at `done` simmered with `until: doneness >= par` stays `done`) | set every leaf to the value | P3-2 |
| S1305 | No-effect condition | `cgolden/silent/lettuce-fry`, `cgolden/composite/effect-lost-mixture` (a mixture of salt and oil, fried) | keep the type and say nothing | P3-3 |
| S1306 | Boundary | `cgolden/composite/effect-partial` (a fried egg; a pot with sugar: no `TYP027`) | report when any effect misses | P3-3 |
| S1306 | Boundary | `cgolden/composite/effect-none-declared` (`season`, which has no effect: no `TYP027`) | report for an action without effects | P3-3 |
| S1307 | Fixed premise | the existing `cgolden/until/*` on mixtures (`G-CORE-GOLDEN`) | raise the mixture only | P3-2 |
| S1308 | Normal | `cgolden/composite/assembly-type` | make a value without leaves | P3-4 |
| S1308 | Time and order | `cgolden/composite/assembly-order` (the leaves in the order written) | sort the leaves | P3-4 |
| S1309 | No-effect condition | `cgolden/silent/assemble-raw` | skip the check for `Assembly` | P3-4 |
| S1310 | Normal | `cgolden/composite/convert-state` | keep the input's state | P3-4 |
| S1311 | Side effects | `cgolden/silent/convert-allergen`, `cgolden/composite/convert-allergens-each` (P7-3) | start with no allergens | P3-4 |
| S1312 | Side effects | `cgolden/silent/convert-hazard` | start without `Hazard` | P3-4 |
| S1312 | Boundary | `cgolden/composite/convert-cooked` (rice cooked from soaked rice and served: no `SAF001`) | mark every conversion `Hazard` | P3-4 |
| S1313 | Boundary | `cgolden/silent/part-over`, `cgolden/composite/part-exact` (parts that add to the whole: no diagnostic) | keep two counts | P3-4 |
| S1314 | No-effect condition | `cgolden/silent/result-typo`, `cgolden/result/alias-type`, `cgolden/result/declaration-kind` (P7-3) | make a new name | P3-5 |
| S1315 | Normal | `cgolden/result/no-dish-type` (`debug ir` of a menu shows the body's type) | rename the result | P3-5 |
| S1316 | Normal | `cgolden/result/label-ir`, `cgolden/result/label-json` | leave the label out | P3-5 |
| S1389 | Normal | `cgolden/result/label-kept` (a made dish warmed and plated keeps its label; combined with another it has none) | drop the label at the first action | P3-5 |
| S1316 | Real path | `rtest/lr-dish-label-text` (the recipe text and the schedule name the dish as before) | read the type name in the renderer | P6-1 |
| S1317 | Real path | `cgolden/result/checked-in-make` | check the standalone evaluation only | P3-5 |
| S1318 | Boundary | `cgolden/silent/result-tuple`, `cgolden/result/shape` (the three shapes) | compare the first value only | P3-5 |
| S1319 | Normal | `cgolden/result/label-distinct` (two `-> Mixture` recipes in a `choose`, no `SAF004` for the diner who picked the other) | match picks by type | P4-2 |
| S1320 | Normal | `cgolden/config/options-decl`, `cgolden/config/options-bad-field`, `cgolden/config/options-bad-value`, `cgolden/config/options-sort-scalars`, `cgolden/config/options-sort-names`, `cgolden/config/options-sort-lists`, `cgolden/config/options-sort-diner-items`, `cgolden/config/options-kitchen-same-name` (P7-3) | skip the type check | P1-6 |
| S1320 | Platform path | `cli/lr-config-options` (through `--options`, text and JSON) | read the block in the CLI | P1-6 |
| S1321 | No-effect condition | `cgolden/silent/kitchen-section` | read any section | P2-6 |
| S1322 | No-effect condition | `cgolden/silent/kitchen-entry` | drop an entry that is not a kind | P2-6 |
| S1401 | No-effect condition | `cgolden/silent/calibration-keys`, `cgolden/config/calibration-known` (`oven: 1.1` passes and scales the time) | read the keys it knows | P2-6 |
| S1323 | Boundary | `cgolden/config/kitchen-annotation` (`: Kitchen` passes; another type is `TYP015`) | read `:` as "options" | P2-6 |
| S1324 | Platform path | `cli/lr-config-lookup` (a `local` kitchen; `kitchen` in a comment and in a string; a kitchen after other text on the line) | scan the text for `kitchen NAME` | P1-6 |
| S1325 | Normal | `cli/lr-config-flags` (each flag against the same field of the block; `--strict` against `strict: off`) | let the block win | P4-1 |
| S1326 | No-effect condition | `cli/lr-config-options` (two blocks in one file) | merge every block | P4-1 |
| S1327 | Boundary | `cgolden/silent/level-diners`, `cgolden/config/level` (no options, an empty block, a flag, a kitchen) | ask for `servings` or `cooks` | P4-1 |
| S1328 | No-effect condition | `cgolden/config/options-no-bind` (a recipe parameter named `cooks` keeps its default) | bind every same-named parameter | P4-1 |
| S1329 | Time and order | `cgolden/config/severity-order` (the four sources set against each other in pairs), `cli/lr-config-flags`, `cgolden/config/severity-saf-block` (P7-3) | let the block win over the flag | P4-1 |
| S1330 | No-effect condition | `cgolden/config/severity-conflict` | let `deny` win | P4-1 |
| S1331 | Normal | `cgolden/people/count-menu`, `cgolden/people/count-recipe`, `cgolden/people/count-option` | read the options' list | P4-1 |
| S1332 | Normal | `cgolden/people/make-default` | use the recipe's default | P4-1 |
| S1333 | No-effect condition | `cgolden/people/make-explicit` (no diagnostic) | compare with `N` | P4-1 |
| S1334 | Boundary | `cgolden/silent/people-mismatch`, `cgolden/people/diners-count` (one fewer, equal, one more, and with `-s`) | skip the comparison | P4-2 |
| S1335 | Fixed premise | the existing `cgolden/menus/choose-even*` (`G-CORE-GOLDEN`) | give no `ASM001` | P4-2 |
| S1336 | Normal | `cgolden/people/picks-make`, `cgolden/people/picks-buy` | name an alternative by its type | P4-2 |
| S1337 | No-effect condition | `cgolden/silent/picks-unmatched`, `cgolden/silent/picks-undefined`, `cgolden/people/picks-two` | count for the first alternative | P4-2 |
| S1338 | Normal | `cgolden/people/choose-servings` (the amounts in `debug ir` follow the assignment) | use the recipe's default | P4-2 |
| S1339 | No-effect condition | `cgolden/silent/servings-mismatch` | take the written number | P4-2 |
| S1340 | Boundary | `cgolden/people/choose-zero` | make it for 0 servings | P4-2 |
| S1390 | Fixed premise | `cgolden/people/choose-buy-amount` | scale the amount by the diners | P4-2 |
| S1341 | Normal | `cgolden/silent/choose-plate`, `cgolden/people/choice-json` | return unknown | P4-2 |
| S1391 | No-effect condition | `cgolden/people/choice-use` (a choice passed to an action, to `assemble`, to `plate shared`) | return unknown | P4-2 |
| S1341 | Real path | `rtest/lr-choice-text` (the schedule text plates both alternatives) | drop the choice in the renderer | P6-1 |
| S1342 | Boundary | `cgolden/silent/vessels-with-diners`, `cgolden/people/plate-count` | fall back to 1 | P4-3 |
| S1343 | No-effect condition | `cgolden/silent/allergy-plain`, `cgolden/silent/convert-allergen`, `cgolden/people/allergy-shared`, `cgolden/people/allergy-choice` (the diner who picked the other alternative: no `SAF004`) | check the alternatives of a `choose` only | P4-3 |
| S1344 | No-effect condition | `cgolden/people/diner-type` (`people:`, `avoids:`, `Person`), `cgolden/people/diner-allergies-not-list`, `cgolden/people/diner-picks-sorts` (P7-3) | keep `avoids` | P4-3 |
| S1345 | No-effect condition | `cgolden/silent/menu-no-serve` | say nothing | P4-3 |
| S1346 | No-effect condition | `cgolden/silent/plate-no-vessel`, `cgolden/people/plate-default-vessel` (a dish with `@vessel`: no diagnostic) | plate without a vessel | P4-3 |
| S1347 | No-effect condition | `cgolden/silent/if-enum`, the existing `cgolden/eval/runtime-value-in-if` | drop both branches | P5-1 |
| S1348 | No-effect condition | `cgolden/silent/repeat-no-kitchen`, `cgolden/control/if-no-kitchen`, `cgolden/control/argument-no-kitchen` | skip without a diagnostic | P5-1 |
| S1348 | Normal | the existing `cgolden/kitchen/capacity-compile-time`, `cgolden/kitchen/kitchen-has-branch` (`G-CORE-GOLDEN`) | give `ASM009` with a kitchen | P5-1 |
| S1349 | No-effect condition | `cgolden/silent/if-unknown` | drop both branches | P5-1 |
| S1350 | No-effect condition | `cgolden/control/untaken-undefined`, `cgolden/control/untaken-arity`, `cgolden/control/untaken-argument-name`, `cgolden/control/untaken-sort`, `cgolden/control/untaken-dimension`, `cgolden/control/repeat-zero-body` | check the taken branch only | P5-1 |
| S1351 | Boundary | `cgolden/control/repeat-count` (0, 3, 2.5, -1, a time) | skip the body | P5-1 |
| S1352 | No-effect condition | `cgolden/silent/repeat-kitchen-typo`, `cgolden/control/kitchen-no-entry` | return unknown | P5-1 |
| S1353 | Time and order | `cgolden/stages/definitions-first` (a wrong definition that no dish uses, with an entry) | check definitions when a dish reaches them | P5-2 |
| S1354 | No-effect condition | `cli/lr-formats-same` (the row `text-json` of §4.18), `cgolden/stages/entry-only` | evaluate every dish as text | P5-2 |
| S1355 | Normal | `cgolden/stages/no-entry-all` | evaluate the first dish only | P5-2 |
| S1356 | Platform path | `G-LR-FORMATS` (every golden input and every sample run, as text and as JSON), `cli/lr-formats-same` (SARIF too) | keep the two paths | P5-2, P5-3 |
| S1357 | Side effects | `cli/lr-emits-same` (`check`, `debug ir`, `debug steps`, `--emit ir`) | allocate vessels only when the IR is on | P5-2 |
| S1358 | Normal | `cgolden/silent/make-inner`, `cgolden/stages/make-trail-json` (the related location) | keep `quiet` | P5-2 |
| S1359 | Fixed premise | `cli/lr-config-flags` (the row `flag-hides` of §4.18), `cgolden/silent/vessels-with-diners`, `G-CORE-PROPS` (the property test also adds `servings` and a `diners` list) | let a flag replace the block's type | P5-2 |
| S1392 | No-effect condition | `cgolden/stages/make-entry-only` (a menu that makes a recipe without a vessel: no `ASM002`, `ASM003`, `ASM005` from inside) | report every diagnostic of the made recipe | P5-2 |
| S1393 | Side effects | `cgolden/stages/make-once` (the same recipe made twice with the same arguments: its warning once) | report once per `make` | P5-2 |
| S1394 | Real path | `cli/lr-formats-same` (`bundle` of the entry), `G-LR-FORMATS` | leave the bundle path evaluating every dish | P5-2 |
| S1360 | Data completeness | `G-LR-DIAG` | add a line before `REC007` | P1-1 and each task that first gives one |
| S1361 | Data completeness | `G-LR-DIAG` (seven codes in the list; `G-CORE-DIAG-REGISTRY` passes; no golden output shows a retired code; no code refers to one) | delete a retired line | P1-1, P1-2, P1-3 |
| S1362 | No-effect condition | `cgolden/removed/retired-select`, `cli/lr-retired-select` | answer `NAM017` | P1-1 |
| S1363 | Data completeness | `rtest/lr-diag-text` (each of the eleven, `ja` and `en`), `G-STD-PHRASES` | leave one phrase out | P6-1 |
| S1364 | Data completeness | `G-LR-STD` (0 old forms) | leave one `uses ... for` | P1-7 |
| S1395 | Normal | `G-LR-STD`, `cli/lr-stdlib-check` (the command, and a build whose `std` has an unknown field prints the diagnostic) | skip the modules of `std` | P2-6 |
| S1395 | Boundary | `cli/lr-stdlib-check` (the unreachable values `surface`, `dark`, `charred`, `salted`, `marinated` give no `TYP008`) | apply the reachability check to `std` | P2-6 |
| S1396 | Data completeness | `G-LR-STD` (0 removed vocabulary), `G-STD-LISTS` | keep `enum FatLevel` | P1-7 |
| S1397 | Normal | `G-LR-STD`, `cgolden/composite/wash-tofu` (`tofu \|> wash` passes; `milk \|> wash` is `TYP027`) | leave `Tofu` without `prep` | P1-7, P3-3 |
| S1365 | Fixed premise | `G-LR-STD-SAME` | change the default heat of `simmer` | P1-7 |
| S1366 | Fixed premise | `G-LR-SAMPLES-SCHEDULE` | change a duration | every phase gate |
| S1367 | Normal | `G-LR-SAMPLES` | keep `servings: 3` | P3-5, P4-4 |
| S1368 | Real path | `G-SAMPLE-CHECK` | give `SAF004` in `T2` | every phase gate |
| S1368 | Fixed premise | `G-LR-SAMPLES` (no expectation dropped) | delete the `choices` line of `T2` | P4-4 |
| S1369 | Data completeness | `G-LR-REMOVED` | leave a `parallel` in a golden | P1-8 |
| S1370 | Docs match | `G-LR-DOCS` (`G-DS-REFERENCE` runs the examples) | leave `options` out | P6-2 |
| S1371 | Docs match | `G-LR-DOCS` (`G-DS-REFGEN`) | do not regenerate | P6-2 |
| S1372 | Docs match | `G-LR-DOCS` | leave `parallel` in §4.2 of the concept | P6-3 |
| S1373 | Docs match | `G-RD-EXAMPLE`, `G-RD-DOC-EXAMPLES`, `G-RD-DOC-CONTENT`, `G-DS-SITE`, `G-LR-NO-OLD-FORMS` | leave `kitchen x : Options` in `cli/README.md` | P6-3 |
| S1398 | Docs match | `G-LR-DOCS` (each count at least 1) | leave `debug fields` out | P6-3 |
| S1399 | Data completeness | `G-LR-SCHEMA` | print version 1 | P4-2 |
| S1400 | Data completeness | `G-LR-SCHEMA`, `cgolden/people/choice-json`, `cgolden/result/label-json` | print the key without defining it | P4-2 |
| S1374 | Fixed premise | `G-LR-STD` (the count of checked durations equals the recorded one), `sh/test-stdcheck-takes.sh` | read `uses ... for` only | P1-5 |
| S1375 | Real path | the existing `rtest/settings-form-roundtrip` and `cli/options-to-ozen`, with their expectations in the new form | write `kitchen today : Options` | P1-6 |
| S1376 | Docs match | `G-LR-VERSION` | bump one of the version files only | P7-2 |
| S1377 | Fixed premise | `G-LR-IR-INVARIANT` | emit an op for a call whose argument is in error | P3-6, P5-3 |
| S1378 | Fixed premise | `G-LR-IR-INVARIANT` | return unknown from `choose` | P4-5, P5-3 |
| S1379 | Data completeness | `G-LR-SILENT` (80 rows, each with a golden whose output has the codes or texts of the row, or with its CLI test) | delete a golden of §4.18 | P5-3 |
| S1380 | Side effects | `G-LR-GOLDEN-ACCOUNTED` | change the text of `TYP006` | every phase gate |
| S1381 | Fixed premise | `G-PLAT-CI` (the digests of the golden outputs on Linux, WebAssembly, iOS and Android are equal) | iterate a table in address order | every push |

Coverage check (run after P0 and in P7-3; empty output, then 0): the two commands of `G-LR-COVERAGE`.

Findings of the independent audit that were not taken, with reasons:

The audit of the written plan (2026-12-03) had 33 findings. 32 were taken in full: new items S1382–S1401, four more rows in §4.18, the tables of §4.15 completed, the order of tasks and the pass conditions of §5.1 corrected, and the new decision D192.

- `G-CORE-DETERMINISM` runs neither here nor in CI, so the row of S1381 should name a goal that runs — taken in part: the row now names `G-PLAT-CI`, which compares the digests of the outputs across four platforms on every push. Running `G-CORE-DETERMINISM` itself needs the four build configurations, which this machine cannot build (D191); adding a CI job for it is left to the user (§8).


The coverage audit of P7-3 (2026-12-04) had 23 findings; 13 were taken (the tests are named in the rows above with "(P7-3)", and the phrase of `NAM022` changed). These were not taken:

- S1238: after `SYN018`, a semantic error later in the file (`NAM023`, `NAM001`) is not reported in the same run — not taken: S1238 is about the parser's recovery, and its second error is a parse error, as the `removed/recover-*` goldens show; the semantic stages run only on a file that parses, as at `lr-start`. A writer of a 0.2.0 file sees the syntax to change first and the rest on the next run (reported to the user).
- S1395: the row should name the unit test `std_check_other_std` — not taken: unit tests are listed with `ctest`, which needs `cmake`, so a `cunit/` name in the plan would keep `G-LR-PLAN-NAMES` from passing on a machine without it; §9 (P2-6) names the test.
- S1281: nothing checks that `Assembly` is `structural` — not taken: the core reads `structural` nowhere, so a check would pin a field without effect (§9, P6-2).
- P2-2: `ozen bundle` of a qualified `make` (the fixed segfault) has no test — not taken: `G-LR-FORMATS` runs `bundle` for every entry of the samples, none of which has a qualified `make`; a case belongs with the tests of `bundle` (reported to the user).
- P1-5: a second `takes` line in one action is silently ignored — not taken: no item of §4 gives it a rule, and a new diagnostic is the user's decision (reported).
- P2-4: `refuse: 0.2` read as dimensionless, and `abstract: false` — not taken: recorded in §9 as choices of P2-4; `combine: false` is pinned (`defs/fields-false`).
- P2-5, P3-1: the behaviors that §9 records as not pinned by a golden stay so, with the reasons written there.
- §8: an old and a new example for each of the 14 rows of the removed syntax — not taken: two rows cannot show the old form in the reference without failing `G-LR-NO-OLD-FORMS`; the reading stays a check of the user.
- §8: diagnostics of the `lr-start` files on unchanged lines, and the goals that run nowhere — not taken: the first is a heuristic (a changed `std` definition rightly reports on an unchanged line), and the facts of the second are in §3.8; both stay with the user.

---

## 6. Phases and tasks

Notation:

- **Completion conditions** are goal IDs from §5 or commands with one result. The prerequisite goals are implied in every task.
- Status is reported per area and per level of D191. Example: "removals: goldens pass locally (gcc release). values: not started. CI: last push passed."
- Commits are per task or smaller logical units. For each new golden: first the `.ozen` and `.out` (failing), then the implementation, never together. A change of form follows D186: the outputs that print syntax first, then the parser with the inputs.
- A golden named `cgolden/silent/<id>` is written by the task that owns the item of its row in §4.18.
- Each task's completion condition includes the mutation checks of the coverage rows it owns. Break the implementation as the row says, see the test fail, restore it, see it pass, and record the result in §9 as `- Mutation check: <test> — <S item>, <how>: <what failed>. Restored: pass`.
- An existing golden that a new rule makes wrong, without using a removed construct, is rewritten by hand in the task of that rule and listed in `tests/lr/changed-outputs.txt` with the reason `input-changed`; the number per task is recorded in §9.
- A golden that expects no diagnostic and already passes cannot fail first; it is listed in `scripts/red-first-exceptions.txt` with its row of §5.3.
- Pushes happen at the phase gates only (D157). Between a red commit and the commit that makes it green there is no push.

### Phase 0 — Decisions and preparation (no change to features)

| ID | Task | Completion condition |
| --- | --- | --- |
| P0-1 | Decide D156–D192 with the user and write the decisions into this file. Rewrite the §4 items that a decision changes | `G-LR-DECISIONS`, `G-LR-COVERAGE` |
| P0-2 | Tag `rc-end` (D158) and `lr-start`. Rebuild `build/core-gcc-release/ozen` (D191). Record in §9: the build command, the goals that pass and fail at `lr-start` on this machine, the golden count. Write `tests/lr/definitions-at-start.json`, `tests/lr/schedules-at-start/` (one file for each run of each sample) and `tests/lr/stdcheck-durations-at-start.txt` (the `provenance:` line of `G-STD-PROVENANCE`) | `git rev-parse --verify lr-start` succeeds; `$OZ --version` prints the version of `VERSION`; the three paths of `tests/lr/` exist and are not empty; §9 has the three records |
| P0-3 | Add `PLAN_LR`, `LR` and the `goal_G_LR_*` functions to `scripts/goals.sh`. Close `RC` and apply D159 to the earlier goals, with `--tree TAG` in `scripts/check-plan-tests.sh` (and its self-test). Add this plan's line to `.rulesync/rules/overview.md` and generate. Write `scripts/lr-scope.txt` from §4.17. Write the checkers that every phase gate needs, each with its self-test: `scripts/check-golden-accounted.py`, `scripts/check-std-same.py`, `scripts/check-sample-schedules.py` and `scripts/plan-tables.py`, and the empty lists `tests/lr/changed-outputs.txt` and `tests/lr/changed-expect.txt` | `G-LR-COVERAGE`, `G-LR-RANGES`, `G-DS-RULESYNC`, `G-LR-SAMPLES-SCHEDULE`, `G-LR-GOLDEN-ACCOUNTED`, `G-LR-STD-SAME` (all three pass at `lr-start` with nothing changed); `scripts/goals.sh --list` names every `G-LR-*` of §5.1; `scripts/test-check-plan-tests.sh` and the four new self-tests end with `0 failed` |

### Phase 1 — Removals and new forms

| ID | Task | Completion condition |
| --- | --- | --- |
| P1-1 | Registry: `--retired` in `scripts/check-diag-registry.sh` with its self-test, `core/tests/diag-retired.txt` (empty at first), the diagnostic `SYN018`, the selectors of retired names, and `scripts/check-removed.sh` with its self-test | `cgolden/removed/retired-select`, `cli/lr-retired-select`, `G-CORE-DIAG-REGISTRY`, `scripts/test-check-diag-registry.sh` ends with `0 failed` |
| P1-2 | Remove `parallel`, macros and `for`: the parser, the evaluator, the fuzz target, their tests (listed in `scripts/retired-tests.txt`), the retired codes. Recovery after `SYN018`; the reserved words | the `removed/word-*` goldens of `parallel`, `macro`, `quote`, `$` and `for`, the `removed/recover-*` and `removed/reserved-words` goldens, `cgolden/silent/branch-binding`, `G-CORE-GRAMMAR`, `G-CORE-FUZZ` |
| P1-3 | Remove `where`, a recipe's `requires`, `tool`, `resource` (with `hands` built in), `<->`, `before any use`, `steps` in a variant | the `removed/word-*` goldens of `where`, `requires`, `tool`, `resource`, `<->`, `before any use` and `steps in variant`, `cgolden/defs/hands-builtin`, `G-CORE-GRAMMAR` |
| P1-4 | The form of actions: `Food`, outputs that name a parameter, the form and the names of effects, outputs that are an ingredient type, equipment parameters. `scripts/migrate-0.3.py`, first run (D186) | the `actiondef/food-param` to `out-tuple-part` goldens of §5.3, `actiondef/convert-no-args`, `actiondef/equipment-param`, `cgolden/silent/effect-*`, `cgolden/silent/output-unbound`, `G-LR-GOLDEN-ACCOUNTED` |
| P1-5 | `takes`: first `tools/stdcheck` and `tools/refgen` read `takes` (with `sh/test-stdcheck-takes.sh`), then the parser, `TYP032`, the name `time`, `until`, the place of `@unattended`. Second run of the script | the `actiondef/takes-*`, `time-name`, `unattended-*`, `source-*` goldens, the `removed/word-*` golden of `uses for`, `cgolden/silent/takes-undefined`, `cgolden/silent/duration-name`, `G-LR-GOLDEN-ACCOUNTED`, `G-STD-PROVENANCE` |
| P1-6 | `options` as a declaration; `Diner` and `diners` as names; the lookup of kitchens and options in the core; the renderer's settings form. Third run of the script | the `removed/word-*` golden of `kitchen : Options`, the `config/options-*` goldens, `cli/lr-config-lookup`, `cli/lr-config-options`, `rtest/settings-form-roundtrip`, `cli/options-to-ozen` |
| P1-7 | The standard library in the new forms. Remove `FatLevel`, `rinse before dessert` and `@info`, with their rows in `spec/vocab/` and `spec/coverage/` (D187). Give `Tofu` and `Banana` the axis `prep` (D192) | the checks of `G-LR-STD` for old forms, removed vocabulary and `prep`; `G-LR-STD-SAME`, `G-STD-LISTS`, `G-VOCAB-LISTS`, `G-STD-STATIC`, `G-QC-PRELUDE` |
| P1-8 | Phase gate, then one push (D157) | every prerequisite goal, `G-LR-GOLDEN`, `G-LR-REMOVED`, `G-LR-GRAMMAR`, `G-LR-NO-OLD-FORMS` (for `.ozen` files), `G-LR-SAMPLES-SCHEDULE`, `G-LR-GOLDEN-ACCOUNTED`, `G-SAMPLE-CHECK`; before the push, `G-REPO-NOREPLY` |

### Phase 2 — The definition stage

| ID | Task | Completion condition |
| --- | --- | --- |
| P2-1 | `core/src/lang_items.def`: complete the list from the code, update the table of §4.15 and record the change in §9; write `scripts/lang-items-allow.txt`; route every lookup through it; `NAM024`; declare `Assembly`; read `cleaning`, `Cleanup` and `Preference` from their declarations. `scripts/check-lang-items.py` and its self-test | `G-LR-LANG-ITEMS`, `cgolden/silent/std-replaced`, the `langitems/*` goldens |
| P2-2 | `core/src/defcheck.c`: names in the bodies of definitions; definitions that nothing uses; `local` as a mark | the `defs/name-*`, `unused-definition`, `local-same` goldens, `cgolden/silent/leaves-undefined`, `takes-undefined`, `rule-unknown`, `check-undefined`, `local-unchecked` |
| P2-3 | Kinds of declaration (`TYP029`), the dimension of a unit, the arguments of `uses` | the `defs/kind-*` and `defs/uses-args-known` goldens, `cgolden/silent/uses-args`, `cgolden/silent/parent-kind`, `uses-kind`, `ingredient-type-kind`, `plate-on-kind`, `unit-dim` |
| P2-4 | `core/src/fields.def`: unknown fields (`NAM023`), typed fields, `props`, the keys of `heating`, bare words, `meta`, `ozen debug fields` | the `defs/fields-*`, `meta-*`, `marker-in-parts` goldens, `cgolden/silent/heating-keys`, `body-marker`, `field-typo`, `props-typo`, `props-dim`, `props-enum`, `cli/lr-debug-fields`, `G-LR-FIELDS` (the first check) |
| P2-5 | `core/src/annotations.def`: unknown annotations always, targets, arguments, `info`, two timings, `@unattended` on a statement, the selectors of levels. `scripts/check-annotations.sh` and its self-test | the `defs/annotation-*` goldens, the five `cgolden/silent/annotation-*` and `levels-unknown`, `cli/lr-levels-unknown-flag`, `G-LR-ANNOTATIONS` |
| P2-6 | Kitchens: sections, entries, the keys of `calibration`, the annotation. `ozen debug std-check`, and `std` free of every diagnostic of this phase | `cgolden/silent/kitchen-section`, `kitchen-entry`, `calibration-keys`, `cgolden/config/kitchen-annotation`, `cgolden/config/calibration-known`, `cli/lr-stdlib-check`, `G-LR-STD` |
| P2-7 | Phase gate, then one push | as P1-8, and `G-LR-LANG-ITEMS`, `G-LR-ANNOTATIONS`; `G-PLAT-CI` for the previous push |

### Phase 3 — Arguments, values and effects

| ID | Task | Completion condition |
| --- | --- | --- |
| P3-1 | Sorts of arguments, enum arguments, defaults, counts, `make`, lists, errors that are reported once, built-in functions, the sorts of values, tuple bindings, amounts, `serve ... after`, the words of `plate` and `choose` | the `argcheck/*` goldens and the silent goldens of §4.6's items |
| P3-2 | Composites: no axes of their own, leaf by leaf, bound and list alike, traits, the display, effects on leaves, `until` | the `composite/display` to `effect-raise` goldens of §5.3, `cgolden/silent/mixture-shell`, `mixture-effects`, `G-LR-STD-SAME` (the axes of `Mixture`) |
| P3-3 | `TYP027` | `cgolden/silent/lettuce-fry`, the `composite/effect-lost-mixture`, `effect-partial`, `effect-none-declared`, `wash-tofu` goldens |
| P3-4 | Assemblies, conversions, the count of parts | the `composite/assembly-*`, `convert-*`, `part-exact` goldens, `cgolden/silent/assemble-raw`, `convert-hazard`, `part-over` |
| P3-5 | Result types and labels. `picks` are matched by label from here on, so the `picks` of the samples and of the existing goldens are rewritten to name recipes | the `result/*` goldens except `label-distinct`, `cgolden/silent/result-typo`, `result-tuple`, `G-SAMPLE-CHECK` |
| P3-6 | `scripts/check-ir-invariant.py` and its self-test. Phase gate, then one push | as P2-7, and `G-LR-IR-INVARIANT`, `G-CORE-PROPS` |

### Phase 4 — Menus and people

| ID | Task | Completion condition |
| --- | --- | --- |
| P4-1 | The number of people, `make` without `servings`, options that bind nothing, the level, flags against the block, one block, the order of severities | the `people/count-*`, `make-*` goldens, the `config/level`, `options-no-bind`, `severity-*` goldens, `cli/lr-config-flags`, `cgolden/silent/strict-flag`, `options-two-blocks`, `level-diners` |
| P4-2 | Diners and choices: the count, the assignment, picks, servings inside a `choose`, an alternative with no diner, the choice as a value; the schema (D185) | the `people/diners-count`, `picks-*`, `choose-*`, `choice-*` goldens, `cgolden/result/label-distinct`, `cgolden/silent/people-mismatch`, `servings-mismatch`, `picks-*`, `choose-plate`, `G-LR-SCHEMA` |
| P4-3 | Plates: the number of vessels, allergies on every plate, `Diner`, a menu without `serve`, a plate without a vessel | the `people/plate-*`, `allergy-*`, `diner-type` goldens, `cgolden/silent/vessels-with-diners`, `allergy-plain`, `convert-allergen`, `menu-no-serve`, `plate-no-vessel` |
| P4-4 | The samples: `T2` and `menuD` without `servings` in their choices; every `expect.yaml`, with each dropped line in `tests/lr/changed-expect.txt` | `G-LR-SAMPLES`, `G-LR-SAMPLES-SCHEDULE`, `G-FB-SAMPLE-OYAKODON` |
| P4-5 | Phase gate, then one push | as P3-6 |

### Phase 5 — Stages and outputs

| ID | Task | Completion condition |
| --- | --- | --- |
| P5-1 | `if` and `repeat`: conditions, a missing kitchen (`ASM009`), missing servings, the static check of every branch, counts, kitchen paths | the `control/*` goldens, `cgolden/silent/if-unknown`, `if-enum`, `repeat-kitchen-typo`, `repeat-no-kitchen` |
| P5-2 | Definitions first; the dishes of an entry; one path for text and JSON; diagnostics that do not depend on the outputs asked; the trail of `make`, what a made recipe does not report, each diagnostic once; `bundle` on the same path; the two cases of monotonicity | the `stages/*` goldens, `cgolden/silent/make-inner`, `G-CORE-PROPS`, `cli/lr-formats-same`, `cli/lr-emits-same` |
| P5-3 | `scripts/check-format-same.py`, `scripts/check-silent-cases.py`, each with its self-test | `G-LR-FORMATS`, `G-LR-SILENT`, `G-LR-REMOVED`, `G-LR-IR-INVARIANT`, `G-LR-SELFTESTS` |
| P5-4 | Phase gate, then one push | as P4-5, and `G-LR-GOLDEN`, `G-LR-CLI`, `G-LR-DIAG` |

### Phase 6 — Renderer and documents

| ID | Task | Completion condition |
| --- | --- | --- |
| P6-1 | Renderer: the label of a dish, choices, the text of the eleven diagnostics | `rtest/lr-diag-text`, `rtest/lr-dish-label-text`, `rtest/lr-choice-text`, `G-LR-REND`, `G-REND-TESTS`, `G-STD-PHRASES` |
| P6-2 | `reference/language.md` with its section "Removed syntax", the generated reference, `reference/ai-guide.md` | `G-LR-DOCS` (the reference checks), `G-LR-FIELDS`, `G-DS-REFERENCE`, `G-DS-REFGEN`, `G-RC-SYNTAX-LIST` |
| P6-3 | `docs/concept.md` (D189), `README.md`, `cli/README.md` (with `debug fields`, `debug std-check` and `--options`), `stdlib/README.md`, `site/index.html` | `G-LR-DOCS`, `G-LR-NO-OLD-FORMS`, `G-RD-EXAMPLE`, `G-RD-DOC-EXAMPLES`, `G-RD-DOC-CONTENT`, `G-RD-FACTS`, `G-DS-SITE`, `G-DS-CONCEPT16`, `G-RC-DOCS` |

### Phase 7 — Finish

| ID | Task | Completion condition |
| --- | --- | --- |
| P7-1 | Check `scripts/lr-scope.txt` against the files changed. Delete `scripts/migrate-0.3.py`. Write the table of replaced items (D188) in §9 | `G-LR-SCOPE`, `G-LR-REPLACED`; `test ! -e scripts/migrate-0.3.py` |
| P7-2 | The version, as D190 decides | `G-LR-VERSION` |
| P7-3 | Coverage audit. Add the facts found in §9 to the coverage table, and check each §8 item again. Ask an independent subagent to list claims without a test and §8 items that a command can decide; give it §1, §4, §8, the coverage table and the test sources. Take each finding, or write why not at the end of §5.3 | `G-LR-COVERAGE`, `G-LR-PLAN-NAMES`, `G-LR-PLAN-TESTS`, `G-LR-AUDIT` |
| P7-4 | Final gate. Push (D157), wait for CI and read it. Hand §8 and the report of §7.1 to the user | every prerequisite goal except `G-DS-RELEASE-PUBLISHED`, which waits for the release (D190), and every `G-LR-*` goal; `G-PLAT-CI` for the previous push before this push, and `G-PLAT-CI` after it |

---

## 7. Dependencies between phases

- Phase 0 comes first. P0-3 must come before any `G-LR-*` goal is run, and before the first deletion of a test (D159).
- P1-1 comes before P1-2 and P1-3, which retire diagnostics and give `SYN018`. Each task that first gives a new diagnostic registers it; its completion condition then includes `G-CORE-DIAG-REGISTRY`, `G-CORE-DIAG-APPEND` and `G-STD-PHRASES`. `G-LR-DIAG` passes in full from P5-1 on, and `G-LR-STD` from P2-6 on.
- P1-4, P1-5 and P1-6 each run the migration script once; they are done in this order, because each rewrites files that the next one reads. Within P1-5 the tools come before the prelude, so that no check loses its target while the form changes.
- P1-7 needs P1-2 to P1-6. Phase 2 needs Phase 1: the definition stage checks the new forms only.
- P2-1 comes before P3-4 (`Assembly`) and before every task that names a compiler-known name. P2-4 and P2-5 are independent of each other.
- Phase 3 needs P2-2 and P2-3. P3-2 comes before P3-3, P3-4 and P3-5. P3-5 changes how `picks` are matched and rewrites them in the same task, so that the samples pass at the P3-6 gate. Phase 4 needs P3-5 (labels) and P1-6 (`options`).
- P5-1 needs Phase 3. P5-2 needs Phases 2 to 4, because it compares the diagnostics that those phases add. All of these edit `core/src/sema.c`, so they are done one task at a time.
- Phase 6 needs Phase 5. P6-1 needs P5-1, the last task that registers a diagnostic.

### 7.1 What the final report holds

- The decisions D156–D192 in one line each.
- Per goal of §5.1: pass or fail, with the numbers its pass condition names. Per level of D191: run here, read from CI, or not run, with the reason.
- The numbers: goldens before and after, deleted, added; the silent cases (80 of 80); the changed outputs by reason (`tests/lr/changed-outputs.txt`).
- The goals of earlier plans that D159 changed, with the rule applied to each.
- What a writer of 0.2.0 files must change, as the table of S1237 and the other changes of form.
- The hand-over list of §8.

---

## 8. Checks handed to the user

Claude covers the machine-checked goals. The user checks these:

- Rewrite two or three recipes and one menu of your own in the new forms, and see whether the diagnostics you meet name what you would want to change — Reason a command cannot decide: the tests prove that each rule gives its diagnostic, not that the rules match how a cook writes a recipe.
- Read the phrases of the eleven new diagnostics in Japanese and English — Reason a command cannot decide: the tests check that each phrase exists and takes its arguments, not that the wording is natural.
- Read `reference/language.md`, above all the sections on action definitions and on removed syntax, as someone who has 0.2.0 files — Reason a command cannot decide: `G-LR-DOCS` proves that every item is named and every example runs, not that the explanation is enough to migrate a file.
- Read the rewritten parts of `docs/concept.md` and decide whether the reasons given for the removals are the ones you hold — Reason a command cannot decide: the goals check which constructs the text names, not whether its argument is yours.
- Look at the type of a mixture in a real recipe's diagnostics and decide whether a type without the mixture's own `doneness` reads well — Reason a command cannot decide: the tests fix what is printed, not whether it helps a reader.

Decisions that wait for the user (not checks of this plan's work):

- Whether storage should follow the traits `Refrigerated` and `Frozen`, and whether the capacities of pans, pots and counters should reach the scheduler (§3.6, D187) — Reason a command cannot decide: these are new behaviors with more than one design, left out of this plan.
- Whether to publish the release `v0.3.0` — Reason a command cannot decide: `G-DS-RELEASE-PUBLISHED` tells whether the release exists, not whether the user wants one now; publishing is an outward step.
- How a writer's own type of options is written after P2-6 (found in P1-6, 2026-12-04): today `type MyOptions : Options { check bigCrew: cooks <= 2 else warn }` with `kitchen today : MyOptions { ... }` adds a writer's checks to the options (`cgolden/diag/check-codes`, `cgolden/kitchen/check-fuel`). S1320 checks an `options` block against `type Options` and gives it no `:`, and S1323 makes `kitchen today : MyOptions` a `TYP015`, so the two goldens would have no form. Until the decision, a `kitchen` with a type other than `Kitchen` and `Options` is read as options, as before — Reason a command cannot decide: it is a choice of syntax (`options today : MyOptions { ... }`, or checks written in the block, or dropping checks on options).
- Whether to add a CI job for the goals that run nowhere today (`G-CORE-DETERMINISM`, `G-CORE-FLAGS`, `G-CORE-NOGLOBAL`; §3.8) — Reason a command cannot decide: it costs CI time on every push, which the user weighs.

---

## 9. Facts to record during the work

(Append results here with dates.)

- Base values at `lr-start` (P0-2): the build command, the goals that pass and fail on this machine, the golden count
- Tags (P0-2, 2026-12-03): `rc-end` is `05c6825`; `lr-start` is `ea6b099`, the commit that adds this plan. `a9b997e`, the fix to `scripts/bump-version.sh` that made `G-RC-SCOPE` fail, lies between the two and belongs to neither range
- Build (P0-2, 2026-12-03): `sh build/manual-build.sh`, a hand build of the gcc release configuration (gcc 16.2.1). It writes `build/core-gcc-release/gen/std_embedded.c` from `stdlib/` and `build/core-gcc-release/cli/gen/agents_template.h` from `reference/agents-template.md`, then runs `gcc -std=c23 -O3 -DNDEBUG -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wstrict-prototypes -Wswitch-enum -Werror -DOZEN_VERSION="\"$(head -n 1 VERSION)\"" -Icore/src -Ibuild/core-gcc-release/cli/gen core/src/*.c build/core-gcc-release/gen/std_embedded.c cli/src/main.c cli/src/sarif.c -o build/core-gcc-release/ozen`. The binary says `ozen 0.2.0`. The goals run with `~/.local/opt/ozen-venv/bin` (PyYAML 6.0.1, jsonschema 4.10.3; D191) and node 22 first in `PATH`
- Golden count at `lr-start` (P0-2, 2026-12-03): 796 entries (`scripts/golden-entries.sh tests/golden | wc -l`; 879 `.ozen` files and 796 `.out` files), all passing with the gcc release build
- Records of `lr-start` (P0-2, 2026-12-03): `tests/lr/definitions-at-start.json` (the bytes of `ozen debug definitions`; 33 actions of `std`), `tests/lr/schedules-at-start/` (26 files `<sample>--<run>.json`, one for each run of each `expect.yaml`; each holds the `entry`, the `level` and the `schedules` of `ozen check --format json --emit schedule` with the run's kitchen, options, cooks and entry, run in the sample's folder as `tests/samples/check.py` runs it, with sorted keys), and `tests/lr/stdcheck-durations-at-start.txt` (`provenance: 119 values`)
- Goals at `lr-start` on this machine (P0-2, 2026-12-04; `scripts/goals.sh --summary <goal>` for each of the 230 goals, 300 s each, results in `build/lr-goals-start.txt`): 186 pass, 41 fail, 3 time out. Every failure is a limit of this machine or one of the two failures that §3.7 names; none is a failure of the tree:
  - No `cmake`, `ctest` or clang, so only the gcc release configuration exists: `G-CORE-BUILD`, `G-CORE-UNIT`, `G-CORE-GOLDEN` (the gcc release run passes 796 of 796; the other three configurations are missing), `G-CORE-OOM`, `G-CORE-FLAGS`, `G-CORE-NOGLOBAL`, `G-CORE-DETERMINISM`, `G-CORE-FUZZ`, `G-API-EXPORTS`, `G-RD-BUILD-RUN`; `G-CLI-TESTS` and `G-DS-INIT` (38 of 39 cases pass; `init-rebuild` calls `cmake`); `G-DS-VERSION` (its self-test builds with `scripts/build-core.sh`); `G-RF-EQUIVALENCE`, `G-RF-SAMPLES-SAME`, `G-FB-REVIEW-SAME`, `G-FB-SAMPLES-SAME` (they build earlier commits with `scripts/build-core.sh`)
  - No `emcc`, `swift`, JNI build or Chrome: `G-PLAT-LINUX`, `G-PLAT-WASM`, `G-DS-RELEASE-LOCAL`, `G-REND-BROWSER-SAFE`
  - Tool versions differ from `toolchain.txt` (7 of 9): `G-REPO-TOOLS`, `G-DS-TOOLCHAIN`
  - `scripts/check-plan-tests.sh` stops without output when `ctest` is missing: `G-PLAN-TESTS-EXIST`, `G-RF-PLAN-TESTS`, `G-RD-PLAN-TESTS`, `G-QC-PLAN-NAMES`, `G-QC-PLAN-TESTS`, `G-FB-PLAN-NAMES`, `G-FB-PLAN-TESTS`, `G-DS-PLAN-NAMES`, `G-DS-PLAN-TESTS`, `G-RC-PLAN-NAMES`, `G-RC-PLAN-TESTS`, and `G-DS-LABELS`, which runs the feedback plan's goals
  - No `openpyxl`: `G-VOCAB-FCT`, `G-VOCAB-FCT-STABLE`, `G-VOCAB-TESTS`
  - The Japanese locale: `G-DS-RELEASE-PUBLISHED` counts lines of `sha256sum -c` that end in `: OK`; its other three checks pass, and `v0.2.0` is published
  - Named in §3.7: `G-RC-SCOPE` (3 files of `a9b997e`), `G-DS-GOALS-SAME` (untracked files under `build/`)
  - Time out: `G-REPO-SELFTESTS`, `G-DS-SELFTESTS`, `G-RC-SELFTESTS`. They run every self-test, among them the bridge and browser builds that this machine lacks (the limit that the record plan's §9 accepts for `G-RC-SELFTESTS`)
  - `G-REND-PHRASES-RENDER` and `G-REND-SELFCONTAINED` failed in the first pass and pass when run after the goals that write `build/results/json` (the order dependence that §3.6 of the record plan notes); they are counted as passing
- Earlier goals changed by D159 (P0-3), one line each: `- Earlier goal: <goal> — rule <1|2|3>: <reason>`
- Earlier goal: G-RC-SCOPE — D158: `RC` is `rc-start..rc-end`, so the commits of this plan and `a9b997e` are outside the record plan's range
- Earlier goal: G-RC-GOLDEN-SAME — D158: compares `mixture-end` with `rc-end` instead of the working tree; this plan rewrites and deletes goldens
- Earlier goal: G-RC-STD-SAME — D158: compares `rc-start` with `rc-end`; this plan rewrites `stdlib/`
- Earlier goal: G-RC-DIAG — D158: reads the registry and `renderers/lib/names.mjs` of `rc-end`; this plan adds eleven lines after `REC007`
- Earlier goal: G-RC-VERSION — D158: reads `VERSION` of `rc-end`; this plan raises it to `0.3.0`
- Earlier goal: G-QC-GOLDEN-ARGS — rule 1: the 22 entries of `tests/golden/args` are counted in the tree of `lr-start`, where two of them are macro tests; the run of the folder as it is now must still pass
- Earlier goal: G-QC-GOLDEN-BOUNDS — rule 1: the number of entries of `tests/golden/bounds` is counted in the tree of `lr-start`; the run of the folder as it is now must still pass
- Earlier goal: G-FB-GOLDEN-EGG — rule 1: the number of entries of `tests/golden/egg` is counted in the tree of `lr-start`; the run of the folder as it is now must still pass
- Earlier goal: G-FB-GOLDEN-UNTIL — rule 1: the number of entries of `tests/golden/until` is counted in the tree of `lr-start`; the run of the folder as it is now must still pass
- Earlier goal: G-FB-GOLDEN-PAN — rule 1: the number of entries of `tests/golden/pan` is counted in the tree of `lr-start`; the run of the folder as it is now must still pass
- Earlier goal: G-FB-GOLDEN-SAMEPOT — rule 1: the number of entries of `tests/golden/samepot` is counted in the tree of `lr-start`; the run of the folder as it is now must still pass
- Earlier goal: G-FB-GOLDEN-CUE — rule 1: the number of entries of `tests/golden/cue` is counted in the tree of `lr-start`; the run of the folder as it is now must still pass
- Earlier goal: G-FB-GOLDEN-DEEPFRY — rule 1: the number of entries of `tests/golden/deepfry` is counted in the tree of `lr-start`; the run of the folder as it is now must still pass
- Earlier goal: G-RC-GOLDEN — rule 1: the entries of `tests/golden/record` are counted in the tree of `lr-start` against the names of the record plan's §5.3; the run of the folder as it is now must still pass
- Earlier goal: G-RC-CLI — rule 1: the six `tests/cli/record-*.sh` are counted in the tree of `lr-start`; the cases that exist now must still pass
- Earlier goal: G-RF-GOLDEN-COUNT — rule 1: each golden of `readme-start` is looked for in the tree of `lr-start`; 38 of them use a removed construct and are deleted by this plan
- Earlier goal: G-QC-RF-COUNT — rule 1: it checks that `G-RF-GOLDEN-COUNT` reads `lr-start`, in place of counting the same goldens in the working tree
- Earlier goal: G-PLAN-TESTS-EXIST — rule 1: the test names of the roadmap's coverage table resolve in the tree of `lr-start` (`scripts/check-plan-tests.sh --tree lr-start`)
- Earlier goal: G-RF-PLAN-TESTS — rule 1: the test names of the refresh plan's coverage table resolve in the tree of `lr-start`; the mutation records are read as before
- Earlier goal: G-QC-PLAN-NAMES — rule 1: the test names of the quantity plan's coverage table resolve in the tree of `lr-start`
- Earlier goal: G-FB-PLAN-NAMES — rule 1: the test names of the feedback plan's coverage table resolve in the tree of `lr-start`
- Earlier goal: G-RC-PLAN-NAMES — rule 1: the test names of the record plan's coverage table resolve in the tree of `lr-start`
- Earlier goal: G-FB-REVIEW-ANNOT — rule 1: the goldens that the review named are searched for `@sameVessel` and `@newVessel` in the tree of `lr-start`
- Earlier goal: G-FB-PRELUDE — rule 1: the literal lines are read in `stdlib/prelude.ozen` of `lr-start`; this plan rewrites `uses ... for` and `T<...>` in the prelude
- Earlier goal: G-RC-ANNOTATIONS — rule 3: it compared `ozen debug annotations` with the list of the record plan, which this plan changes on purpose; `G-LR-ANNOTATIONS` replaces it, and `scripts/check-record-annotations.sh` stays until P2-5 writes `scripts/check-annotations.sh`
- Earlier goal: G-DS-GOALS-SAME — rule 3: it read untracked files under `build/` and failed already at `a9b997e`
- P0-3 (2026-12-04): the 26 records above. Every other goal of the earlier plans is under rule 2 and is unchanged. `scripts/check-plan-tests.sh` gains `--tree TAG` (it reads the plan from the working tree and looks for the names in `git archive TAG`; its self-test has five new cases, 21 in all) and no longer stops when `ctest` is missing: the names of unit tests are then reported as missing, so on this machine `G-PLAN-TESTS-EXIST` (8 `cunit` names) and `G-RF-PLAN-TESTS` (1) still fail, and `G-LR-RANGES`, which lists `G-PLAN-TESTS-EXIST`, passes only where `ctest` runs
- Differences from the text of the plan, found in P0-3 (2026-12-04, to report to the user):
  - `G-LR-STD-SAME` cannot pass at `lr-start` as §5.1 words it, because `Mixture` declares axes until P3-2 and `Assembly` is declared in P2-1. `scripts/check-std-same.py` checks the two composites only with `--composite-axes`, and the goal adds the flag in P3-2 (the task whose completion condition names it)
  - `G-LR-GOLDEN` asks that each folder that exists pass with at least one golden; the number of names of §5.3 per task is checked by `G-LR-PLAN-NAMES`
  - §4.17 gained the row of `core/src/`, `core/include/ozen.h` and `cli/src/`, and names the README files, the generated agent files and the files that repeat the version, because `scripts/plan-tables.py scope-check` accepts a line of `scripts/lr-scope.txt` only when it starts with a path that the table names in backticks. `core/src/defs.c`, which prints `debug definitions`, was in no row
  - `scripts/check-sample-schedules.py` compares, per task, `kind`, `op`, `start`, `endLo`, `endHi`, `cook`, `unattended`, `wave`, `uses` and the dependencies by position, and per schedule the cooks and the waves; it leaves out the ids, the food and dish names, the leaves and the resources, which later phases change on purpose (D168, D175). It skips the samples whose files contain `choose` (`T2`, `menuD`): 22 of the 26 runs are compared
- Gate after Phase 0 (2026-12-04, `build/lr-gate-p0.txt`): of the 186 goals that pass at `lr-start`, 182 pass. `G-PLAT-CI`, `G-PLAT-IOS` and `G-PLAT-ANDROID` read the CI run of `HEAD`, which has none between pushes. `G-DS-CONCEPT-GOALS` runs every goal whose function names `docs/concept.md`, and so runs `G-LR-DOCS` from P0-3 on; it fails until P6-3 writes the concept document. Of the `G-LR-*` goals, `G-LR-DECISIONS`, `G-LR-COVERAGE`, `G-LR-SCOPE`, `G-LR-SAMPLES-SCHEDULE`, `G-LR-GOLDEN-ACCOUNTED` and `G-LR-STD-SAME` pass
- P1-1 (2026-12-04): `scripts/check-diag-registry.sh` reads `core/tests/diag-retired.txt` (or `--retired FILE`); a listed code needs no golden, and a listed code that a golden shows, that is listed twice or that the registry lacks counts as a bad code, so the line that `G-CORE-DIAG-REGISTRY` reads keeps its form (self-test: 14 cases, 0 failed). `scripts/check-removed.sh` reads the table of S1237 from this plan, wants one `tests/golden/removed/word-*` golden for each row with the word and the replacement as the arguments of `SYN018` and a second diagnostic of another code (S1238), and runs the 959 other tracked `.ozen` files through `check` (self-test: 12 cases, 0 failed). The core needs no change for S1362: a retired diagnostic keeps its line in the registry, and `known` in `core/src/levels.c` accepts every registered name. The two tests of S1362 therefore pass when they are added (`dd22e2e`, listed in `scripts/red-first-exceptions.txt`)
- Difference from the text of P1-1 (2026-12-04, to report to the user): the line of `SYN018` is added to the registry by P1-2, the first task that gives it, as §7 says for every new diagnostic. Registered in P1-1 with no golden that shows it, it would make `G-CORE-DIAG-REGISTRY`, a completion condition of P1-1, fail
- Mutation check: `cgolden/removed/retired-select`, `cli/lr-retired-select` — S1362, `known` in `core/src/levels.c` skips the seven retired names: the golden failed with `NAM017` (`golden: 0 passed, 1 failed`) and the CLI case failed at `--allow parallelConsume status: got '1', want '0'`. Restored: pass
- P1-2 (2026-12-04): `parallel`, `branch`, macros (`macro`, `quote`, `$`) and `for ... in` are removed from the parser, the resolver and the evaluator. The parser gives `SYN018 removedSyntax` at the first token of the construct with the word and the replacement of the table of S1237, does not mark the item as failed, and skips a block construct to its closing brace without reading its contents; after `$` it skips only the `$` and reads the name. The fuzz target `fuzz_expand` is deleted with the macros. 24 goldens that tested only a removed construct are deleted and listed in `scripts/retired-tests.txt` (22 of macros, 2 of `parallel`); `LIN004`, `NAM016`, `SYN012`, `SYN013`, `SYN014` and `TYP016` are listed in `core/tests/diag-retired.txt`. The goldens number 782.
- Existing goldens rewritten by hand in P1-2: 20 inputs, 19 expected outputs (`input-changed` in `tests/lr/changed-outputs.txt`). Rule: S1237 — they used `parallel`, `for` or a macro only as a tool to reach what they test. The order that `parallel` fixed is now fixed by data flow: the actions of the test take an optional second food parameter, and the schedules are the same.
- `MAC003 nodeLimit` stays (confirmed in P1-2): the limit is checked where the parser makes a node (`node` in `core/src/parse.c`), so a large source file still reaches it. No `MAC` diagnostic became impossible to give, and D184's list does not grow.
- Differences from the text of P1-2 (2026-12-04, to report to the user):
  - the skip after a removed block construct also stops at a closing `)` or `]` that it did not open, so that `quote { ... }` written as an argument gives no second error at the parenthesis of the call
  - `$` gives `SYN018` where a splice could be written (the start of a primary expression and the name of a `let`); elsewhere the lexer's token gives `SYN003` as before
  - the JSON of the intermediate representation keeps `"after":[]` for each node until P5 changes the schema; the field has no source any more
  - `"$"` stays in `core/fuzz/ozen.dict`, because the lexer still reads the token
- Coverage that P1-2 loses until P5-2: a non-empty `related` in the JSON of a diagnostic (`cgolden/api/diag-json-fields`) and `relatedLocations` in SARIF (`cgolden/api/sarif-mapping`) were shown only by macro trails. `cgolden/stages/make-trail-json` of P5-2 shows `related` again; a SARIF golden with a trail is to be added in P5-2.
- For the table of replaced items (P7-1): S1087 of the record plan (the count of places, fifteen, falls to fourteen without the macro body) and S1180 of the record plan (the row `definition` of a macro body).
- Mutation check: `cgolden/removed/word-*` — S1237, `removed` in `core/src/parse.c` gives no diagnostic (the construct is skipped and accepted): after P1-2 `word-for`, `word-macro`, `word-parallel`, `word-quote` and `word-splice` failed (`golden: 2 passed, 7 failed` in `tests/golden/removed`); after P1-3 the twelve `word-*` goldens failed (`golden: 2 passed, 14 failed`). After P1-6, with the 14 words in place, each of the 14 `word-*` goldens failed (its `SYN018` line was missing), with `recover-block`, `recover-line` and `silent/branch-binding`. Restored: pass
- Mutation check: `cgolden/silent/branch-binding` — S1237, the same mutation, so `parallel` is accepted and the names of its branch are dropped: the golden failed with `NAM001 undefined` for `onionCut` in place of `SYN018`. Restored: pass
- Mutation check: `cgolden/removed/recover-block`, `cgolden/removed/recover-line`, each `cgolden/removed/word-*` — S1238, the parser moves to the end of the input after the first `SYN018`: both recovery goldens and the five `word-*` goldens failed (the later errors were missing or replaced by `SYN003` at the end of input). Restored: pass
- Mutation check: `cgolden/removed/reserved-words` — S1239, `branch`, `for`, `macro`, `parallel` and `quote` leave the list of reserved words in `core/src/lex.c`: the golden failed (the five `SYN009` lines were missing). Restored: pass
- P1-3 (2026-12-04): `where`, a recipe's `requires`, the declarations `tool` and `resource`, `<->`, `before any use` and `steps` in a variant are removed and give `SYN018`. After `where` and `requires` the parser skips to the `{`, the `@` or the end of the line; after `<->` it reads the right side and drops it; after `before any use` it keeps the case as one without a condition. `hands` is a built-in name of the resolver and is told by its name where `uses` is read, so `resource hands` leaves the prelude; `cookRice`'s pot variant loses its `steps`. `TYP010` is listed in `core/tests/diag-retired.txt` (seven codes, the list of S1361). `KIT002 requiresUnmet` stays: the `uses` of an action still gives it. Three goldens are deleted (`actions/where-constraint`, `decl/resource`, `decl/tool`) and listed in `scripts/retired-tests.txt`. The goldens number 787.
- Existing goldens rewritten by hand in P1-3: 5 inputs and their outputs (`input-changed`; rule S1237: `decl/rule`, `decl/action`, `decl/recipe`, `actions/requires-auto` drop the construct, and `kitchen/requires-unmet` takes its requirement from the `uses` of an action), and 3 outputs of unchanged inputs: `api/local-not-listed` (`registry-list`: the list of definitions has no `hands` and no `steps` of a variant), `pipe/ast-rules` and `record/unstated-ast` (`syntax-dump`: the rule `link` is gone).
- `cgolden/defs/hands-builtin` passed when it was added (commit `b01fa50`), because the prelude still declared the resource; the mutation below shows that it reads the built-in name.
- Notes on P1-3 (2026-12-04, to report to the user): the skip after `where` and `requires` also stops at a closing bracket it did not open, as in P1-2. `SYN018` for `requires` is given on a recipe only; a menu never took `requires` and gives `SYN009` as before. A `kind hands` that a writer declares does not change `uses hands`, which is read by its name; `NAM024` of P2-1 makes such a declaration an error. `spec/vocab/actions.yaml` keeps `steps: [boil, simmer, rest]` for the pot variant (§4.17 leaves `spec/vocab/` unchanged; `tools/std-from-vocab/convert.py` is called by no goal).
- Mutation check: `cgolden/defs/hands-builtin` — S1263, `hands` leaves the built-in names of `core/src/resolve.c`, so it is looked up as a definition: the golden failed with `NAM001 undefined` for `hands` in the prelude. Restored: pass
- P1-4 (2026-12-04): a food parameter is `x: Food<...>` or an ingredient or alias type, an output names a food parameter (`-> x<...>`), and a one-letter type name has no meaning. `Food` is a known name where a type is written. The effects of an output are checked where the action is defined, for the modules of the writer (the prelude is left out, as for the other checks of definitions). `TYP028 effectForm` is registered after `SYN018`. The goldens number 804 (13 in `actiondef/`, 4 more in `silent/`).
- Choices made in P1-4, where §4.2 leaves the detail open:
  - `TYP028` has the arguments [action, the text that cannot be written]. Its position is the argument (a comparison, `contains`, a trait); for alternatives it is the whole `<...>`, once; for an ingredient type with arguments (S1384) it is the `<...>`
  - an unknown axis of an effect is `NAM001` at the argument, with the axis; a value that the axis lacks is `TYP013` at the value, with [axis, value]. The value may be the name of any parameter of the action (see the note on a parameter written as a value), or a call whose callee is a value of the axis
  - `TYP009` for a tuple output is given at the call, once for each part that the ingredient lacks, and the call then has no value
  - an output may name an ingredient, and no alias, trait or `Food`; a parameter whose type is a list or optional cannot be named
  - a parameter whose type is undefined gives `NAM001` at its type, and an output that names it gives no second error
  - S1385: an equipment parameter is not a food parameter, so an output that names it is `NAM001`. A food passed to it is still checked as before P1-4 (a trait as a condition on the food, a kind as `TYP006`) until P3-1 gives `TYP015`
- Migration, first run (`scripts/migrate-0.3.py --step actions`, P1-4): 182 files. `stdlib` 1; under `tests/golden`: `actions` 6, `api` 4, `args` 4, `bounds` 11, `cleanup` 6, `decl` 2, `defs` 1, `egg` 11, `kitchen` 2, `linear` 1, `menus` 4, `modules` 9, `names` 2, `parts` 6, `record` 19, `samepot` 1, `sched` 39, `serve` 28, `state` 5, `typeargs` 2, `until` 3, `vessels` 5, `wash` 10. By hand after the script: `boilWater` returns `x<doneness: done>` (S1384); `menus/output-contains` names its parameter (`-> soup`, where `-> T` was bound to nothing); `decl/action` reads `x.simmer` for `T.simmer`; `decl/local` returns `x`; the input inside `tests/cli/project-scope.sh`.
- Expected outputs changed in P1-4, before the implementation (commit `16afdc4`): 6 that print syntax (`decl/action`, `decl/local`, `record/continuation-decl`, `typeargs/alternatives`, `typeargs/state-compare`, `api/signatures-json`: `syntax-dump`), `api/local-not-listed` (`registry-list`), and 8 whose positions follow a signature that grew by three letters (`actions/no-overload`, `bounds/exclusive-range-lower`, `bounds/exclusive-space`, `names/duplicate-definition`, `record/marks-wrong-place`, `record/unstated-place`, `record/unstated-place-off`, `state/axis-contradiction`: `input-changed`). No other output changed.
- Correction of a new test (P1-4): `cgolden/actiondef/out-tuple-part` was written with the two `TYP009` in the order of the output (`head`, `collar`). Diagnostics at one position are shown sorted by their arguments (`cmp_diag` in `core/src/render.c`), which S1251 does not change, so the expected order is `collar`, `head`. The codes, positions and arguments are as written.
- The shape of an action's output in `ozen debug definitions` (confirmed in P1-4): unchanged. Only the values change (`params[].type.name` is `Food`, `output.name` is the parameter), so `tests/lr/changed-outputs.txt` needs no `schema-version` line for it; `tools/stdcheck/lists.py` reads `Food` where it read `T`.
- Old forms that stay until a later task (found in P1-4): `docs/concept.md` and `site/index.html` (P6), the inputs inside `scripts/test-check-std-same.sh` and `scripts/test-refgen.sh` (they test the reading of old forms), and `tools/std-from-vocab/convert.py`, which no goal calls.
- A parameter written as the value of an effect (P1-4, 2026-12-04, to report to the user): S1249 lets the value be a parameter of the action, and no input wrote it (`std`, the samples and the goldens only write parameters inside a call of an axis value, as in `cut(style, size)`). Before commit `3d9c774` the definition passed and a call gave the name of the parameter as the state (`Potato<shape: to>`). Now a call gives the value passed for the parameter, also for `axis has p`. S1249 does not say what a passed value that the axis lacks gives: it is `TYP013` at the argument (at the call when the default is used), with [axis, the value as printed], and the call has no value. For `TYP008 unreachable` such an effect reaches every value of its axis. `until:` still reads the value of such an effect as a name.
- Goldens strengthened after the mutation checks of P1-4 (commits `71ee55c`, `24acad3`): `cgolden/actiondef/out-param` had one parameter, so the mutation of its row gave the same result (it gains `torch(time: Time, x: Food)`); `cgolden/silent/effect-value` called every action it defined, so a check made only at a call passed (it gains `shave`, which no recipe calls); `cgolden/actiondef/effect-parameter-value` wrote no parameter as a value by itself (it gains `mash(x: Food, to: Mash) -> x<shape: to>`, red when added). The first two pass when changed.
- Correction of a new test (P1-4): `cgolden/actiondef/effect-parameter-value` expected `LIN005` for `m`. Its last statement gives no value, so `m` is the result of the recipe and is not reported; the line was removed (`warnings=1`). The steps and the `TYP013` are as written.
- Mutation check: `cgolden/actiondef/ingredient-param`, `cgolden/actiondef/food-param` — S1243, a parameter typed with an ingredient or an alias is not a food parameter (only `Food` is): `ingredient-param` failed (the results of `sear` and `polish` lost their types). `food-param` does not see that mutation; with `Food` not read as any ingredient it failed with `TYP006`, as did 13 other goldens. Restored: pass
- Mutation check: `cgolden/actiondef/no-typevar` — S1244, a one-letter type that is not defined is not reported and stands for any ingredient: the golden failed (`NAM001` for `T` and `TYP006` for `blanch(onion)` were missing, `result ok`). Restored: pass
- Mutation check: `cgolden/actiondef/out-param` — S1245, the effects are applied to the first argument of the call, whatever the output names: the golden failed (`torch(10 s, %1)` had no value), as did `out-second-param`. Restored: pass
- Mutation check: `cgolden/actiondef/out-second-param` — S1245, the name of the output is not read and the first food parameter gets the effects: the golden failed (`Salt 2 g` in place of `Onion<browning: light> 1 pcs`). Restored: pass
- Mutation check: `cgolden/actiondef/out-bare` — S1246, an output without `<...>` makes the ingredient anew in its initial state: the golden failed (`air(%1)` gave `Onion` in place of `Onion<shape: peeled>`). Restored: pass
- Mutation check: `cgolden/actiondef/out-undefined`, `cgolden/silent/output-unbound` — S1247, the name of an output is not checked and a call makes an ingredient from it: both failed (the three `NAM001` of `out-undefined` and the `NAM001` for `T` of `output-unbound` were missing). Restored: pass
- Mutation check: `cgolden/actiondef/effect-form`, `cgolden/silent/effect-form` — S1248, `check_output` gives no `TYP028` for alternatives and for the other forms: both failed (all six `TYP028` of the first and both of the second were missing). Restored: pass
- Mutation check: `cgolden/silent/effect-value`, `cgolden/silent/effect-axis` — S1249, the axis and the value of an effect are checked when the action is called, not where it is defined: both failed (`TYP013` for `shave` and `NAM001` for `texture` were missing; no recipe calls those actions). Restored: pass
- Mutation check: `cgolden/actiondef/effect-parameter-value` — S1249, the name of a parameter is not accepted as the value of an effect: the golden failed (`result error` at the definition of `mash`). With the arguments inside a call of an axis value rejected as well, it failed with three `TYP013`. Restored: pass
- Mutation check: `cgolden/actiondef/out-tuple` — S1250, a tuple output stops after its first element: the golden failed (`halve(buri)` gave one value and the `combine` line was missing). Restored: pass
- Mutation check: `cgolden/actiondef/out-tuple-part` — S1251, a call makes the part on an ingredient that lacks it: the golden failed (both `TYP009` were missing, `result ok`). Restored: pass
- Mutation check: `cgolden/actiondef/convert-no-args` — S1384, an output that is an ingredient type with `<...>` gives no `TYP028` and the arguments are applied to the new value: the golden failed (`TYP028` was missing, `result ok`). Restored: pass
- Mutation check: `cgolden/actiondef/equipment-param` — S1385, a parameter typed with a trait alone is read as a food parameter: the golden failed (`NAM001` for the output that names `v` was missing). `cgolden/argcheck/sorts` of the same row is added in P3-1 (S1283). Restored: pass
- P1-5 (2026-12-04): the duration of an action is written with `takes`; `uses ... for` is `SYN018`; `TYP032 durationMissing` is registered after `TYP028`. The goldens number 822 (15 more in `actiondef/`, 2 in `silent/`, `removed/word-uses-for`). `tools/stdcheck` checks 119 durations, the number at `lr-start`. `tools/stdcheck` and `tools/refgen` read `takes` only; `reference/` is generated again.
- Choices made in P1-5, where §4.2 leaves the detail open:
  - `SYN018` for `uses ... for` is at `for`; the expression and the annotations after it are read and dropped, and the action gets no `TYP032` on top
  - `TYP032` is at the name of the action with [action], or at the name of a variant with [action/variant] when the action has no `takes` of its own and that variant has none. A variant without `takes` uses the `takes` of the action, with the annotations of that line. The check covers every module, `std` included; `clean` and `wipe` are told by their names, and the exception for `combine` by the field
  - a `takes` that is not a time is `TYP001` at the expression, found from the expression alone where the action is defined (a quantity, a parameter, `+ - * /`, a range, the built-in functions). A factor of `Count` is left out of the comparison, so the existing `takes cups * 1 min` passes. The first argument is the dimension, or the type of a parameter that is no quantity, or the text. The evaluation at a call gives no diagnostic, so one mistake is reported once
  - with `until:`, the parameter that may be left out is one that a `takes` of the action or of one of its variants names by itself. A `takes` that is a call or a constant lets no parameter be left out
  - a `takes` inside `extend` reads the parameters of the action it extends
  - `ozen debug definitions`: a `uses` member has no `for`; a `takes` member is `{"takes": {"text", "annotations"}, "annotations"}`, with `null` for a `takes` without an expression. `schemas/result.schema.json` follows
- Not covered by a rule of this plan, found in P1-5 (to report to the user): two `takes` lines in one action are accepted and the first is used; `takes max(wait, 2 min)` called with `_` for `wait` gives 0 s and no `SCH` diagnostic for an unknown duration (only a `takes` that is a parameter by itself is treated as unknown, as before this plan).
- Migration, second run (`scripts/migrate-0.3.py --step takes`, P1-5): 188 files. `stdlib` 1 (with `--style lines`); under `tests/golden` (with `--style same`, which keeps every line where it is): `actiondef` 13, `actions` 5, `api` 4, `args` 3, `bounds` 10, `bundle` 1, `cleanup` 6, `decl` 3, `defs` 1, `egg` 10, `kitchen` 2, `menus` 3, `modules` 8, `names` 2, `parts` 6, `record` 15, `samepot` 1, `sched` 36, `serve` 28, `silent` 4, `state` 5, `typeargs` 4, `until` 2, `vessels` 5, `wash` 10. Left out: `removed/word-uses-for`, and the two goldens of a missing `takes` (`actiondef/takes-missing-variant`, `silent/duration-name`). By hand after the script: `record/continuation-decl` (its header continues on the next line and the script gave it a second body; the script was corrected in `35e22f0`); `sched/heat-direct-attribute`, `sched/heat-model` and `sched/heat-thickness-by-cut` (`@unattended` moved from the `uses` line to the `takes` line that they already had); `removed/word-variant-steps` and `removed/word-where` (their `uses ... for` rewritten, so that each shows its own word only); the input inside `tests/cli/project-scope.sh`.
- Expected outputs changed in P1-5, before the implementation (commit `988400f`): 8 that print syntax (`decl/action`, `decl/local`, `decl/module`, `record/continuation-decl`, `typeargs/alternatives`, `typeargs/state-compare`, `typeargs/state-exact`, `typeargs/state-has`: a `Takes` node where `For` stood under `Uses`, and a `Takes` node for an action that got `takes 0 s`), `api/local-not-listed` (the `takes` members of the definitions, and `TYP032` in the registry list), 4 whose positions follow a line that grew (`actions/error-in-unused-variant`, `actions/no-overload`, `names/duplicate-definition`, `state/axis-contradiction`), and `bundle/global-effects`, which prints the migrated source. No other output changed.
- New tests of P1-5 that pass when added (commit `38aa1c4`, listed in `scripts/red-first-exceptions.txt`): `takes-range`, `takes-parameter`, `takes-call`, `takes-variant`, `takes-not-needed`, `takes-zero`, `time-name`, `unattended-variant`, `unattended-action`. `takes` was already read for these forms. Correction of a new test: `silent/duration-name` named an action `rest`, which `std` defines, so the output would also carry the info of a local override; the action is named `pause` (`d0faf57`).
- Mutation check: `sh/test-stdcheck-takes.sh` — S1374, `tools/stdcheck/common.py` reads the duration from the `for` of a `uses` member only (its state before `d4add99`): 5 of the 7 cases failed. Restored: pass
- Mutation check: `cgolden/actiondef/takes-parameter`, `cgolden/actiondef/takes-call` — S1252, `takes` reads a literal time or range only: both failed (the tasks lasted 0 s, totals 240 and 420 became 0). `takes-range` is the control of the row and passed. Restored: pass
- Mutation check: `cgolden/actiondef/takes-variant` — S1252, every variant gets the time of the first variant: the golden failed (`cook/pot` lasted 1800 s in place of 600 s). Restored: pass
- Mutation check: `cgolden/silent/takes-undefined` — S1253, the expression of `takes` is checked when the action is called, not where it is defined: the golden failed (`TYP001` for `takes 3 g` was missing). Restored: pass
- Mutation check: `cgolden/silent/duration-name`, `cgolden/actiondef/takes-missing-variant` — S1254, an action without `takes` lasts 0 s and gives no `TYP032`: both failed (their two `TYP032` each were missing, `result ok`). Restored: pass
- Mutation check: `cgolden/actiondef/takes-not-needed` — S1254, each exception is taken away in turn: without the exception for `combine: true` the golden failed with `TYP032` for `gather` (also when the exception is told by the name `combine`); without the one for `steps` it failed with `TYP032` for `washTwice`; without the one for `clean` and `wipe` 723 goldens failed with `TYP032` for the two actions of `std`. Restored: pass
- Mutation check: `cgolden/actiondef/time-name` — S1255, a parameter named `time` gives the duration before `takes`: the golden failed (`sit` lasted 540 s in place of 300 s). With the parameter read only when there is no `takes`, and no `TYP032` then, `cgolden/silent/duration-name` failed (`TYP032` for `pause` was missing). Restored: pass
- Mutation check: `cgolden/actiondef/takes-until`, the existing `cgolden/until/*` — S1256, a call with `until:` that leaves the argument out lasts 0 s: `takes-until` failed (`toast` lasted 0 s), as did 8 goldens of `until/`; with no estimate asked for, 10 of `until/` failed (`no-data` lost its `TYP022`). Restored: pass
- Mutation check: `cgolden/actiondef/unattended-takes` — S1257, `@unattended` on the `takes` line is not read: the golden failed (`proof by cook1` in place of `proof unattended`). Restored: pass
- Mutation check: `cgolden/actiondef/unattended-uses` — S1257, `@unattended` on a `uses` line is read and gives no `TYP017`: the golden failed (`TYP017` was missing, `result ok`). Restored: pass
- Mutation check: `cgolden/actiondef/unattended-variant`, `cgolden/actiondef/unattended-action` — S1257, `@unattended` is read on the `takes` line only: both failed (`by cook1` in place of `unattended`); each failed alone when only the variant, or only the action, was left unread. Restored: pass
- Mutation check: `cgolden/actiondef/source-takes` — S1382, the mark of `@source(provisional)` on a `takes` line is dropped: the golden failed (both `ASM007` were missing). Restored: pass
- Mutation check: `cgolden/actiondef/source-uses` — S1382, `@source` on a `uses` line is read and gives no `TYP017`: the golden failed (`TYP017` was missing, `result ok`). Restored: pass
- Mutation check: `cgolden/actiondef/takes-zero` — S1383, `takes 0 s` is an error where the action is defined: the golden failed (one more error, exit 1). Restored: pass
- P1-6 (2026-12-04): `options NAME { ... }` is a declaration, `kitchen NAME : Options` is `SYN018`, the type of a diner is `Diner` and the list is `diners`, and the core resolves `-k NAME` and `--options NAME`. The goldens number 826 (3 in `config/`, `removed/word-kitchen-options`). `G-LR-REMOVED` (14 words) and `G-LR-GRAMMAR` pass from this task on.
- Choices made in P1-6, where §4.9 leaves the detail open:
  - `options` is read as a keyword at the start of a declaration only, as `kitchen` is, and stays usable as a name. The block takes no `:` and no type; annotations before the block are read. Its node in `ozen debug ast` is `Options`, and its kind in `ozen debug definitions` is `options`
  - an `options` block is a definition of its module: `kitchen today` and `options today` in one module are `NAM004`, a reference from a recipe is `NAM008`, and a bundle leaves it out
  - `SYN018` for `kitchen NAME : Options` is at `kitchen`, and the whole declaration is skipped
  - `core/include/ozen.h` is unchanged. The lookup is `ozni_config_text` and `ozni_config_ref` of `core/src/ozni.h`: they search the parsed declarations (also inside `local`) by kind and name and give the count, the files and the text of the declaration at its own lines and columns. `find_kitchen` and `padded_slice` left `cli/src/main.c`. The JSON path still passes the text as `<kitchen>` and `<options>`
  - when no declaration is found and the sources have a syntax error, the run goes on and shows the syntax error (exit 1) in place of `not found` (exit 2)
  - `-k FILE` measures the size limit of the input on the declaration it takes from the file, as before (`cgolden/limits-shared/kitchen-exact`, `kitchen-over`)
  - the phrase key of the settings form is `field-diners` (it is made from the field name); the English label is `Diners`
- Differences and notes of P1-6 (to report to the user): `kitchen home : Kitchen` is found by `-k home`; before, the CLI read any `:` as "options", so only `--options home` found it (D169 names this as a defect). A `kitchen` whose type is neither `Kitchen` nor `Options` is still read as options until P2-6 (see §8 for the decision that this needs). Not changed, as before this plan: with `--format json` a block found by name is cut out as `<options>`, so a writer's type named after `:` is `NAM001` there and not in the text output; an empty file given to `--options` is `NAM001` in the text output and passes in JSON; `--max-nodes` also counts the nodes of `<kitchen>` and `<options>` in JSON. `tools/std-from-vocab/convert.py`, which no goal calls, still writes `type Person` and `people`.
- Migration, third run (`scripts/migrate-0.3.py --step options`, P1-6): 151 files. `stdlib` 1; `samples` 2 (`T2/options.ozen`, `menuD/options.ozen`); `renderers/test/inputs` 1; under `tests/golden`: `actiondef` 10, `actions` 1, `api` 3, `bounds` 1, `cleanup` 7, `cue` 1, `deepfry` 4, `defs` 1, `ir` 1, `kitchen` 7, `levels` 4, `menus` 2, `pan` 9, `record` 3, `safety` 2, `samepot` 10, `sched` 43, `serve` 25, `until` 1, `vessels` 2, `wash` 10. Left out: `removed/word-kitchen-options`. By hand: `renderers/lib/settings.mjs`, `tests/props/monotonic.py`, `tests/props/ir_invariant.py`, the texts inside `core/tests/unit/test_api.c`, and the expectations of `tests/cli/options-to-ozen.sh` and `tests/cli/short-options.sh`.
- Expected outputs changed in P1-6, before the implementation (commit `b8e3e11`): `api/local-not-listed`, `api/types-json` and `bounds/types-json-exclusive` (`registry-list`: the type `Diner` and the field `diners`), and `kitchen/unknown-field` (`input-changed`: the position on a line that grew shorter, and `Diner` in the arguments). No other output changed.
- Mutation check: `G-LR-GRAMMAR` — S1240, `OZNI_RULE(macro)` is left in `core/src/rules.def`: the goal failed (`removed rule names: got '1', want '0'`). Restored: pass
- Mutation check: `G-LR-GRAMMAR` — S1262, `tool` is kept among the declarations of `decl` in `core/grammar.ebnf`: the goal failed (`declarations` showed `tool` as an extra line). Restored: pass
- Mutation check: `cgolden/config/options-bad-field`, `cgolden/config/options-bad-value` — S1320, the fields of an `options` block are not checked against `type Options`: both failed (`NAM013`, and `TYP001`, `TYP012` and two `TYP013`, were missing, `result ok`); `options-decl` is the control and passed. Restored: pass
- Mutation check: `cli/lr-config-options` — S1320, the block found by name does not reach the core as a declaration, in four parts: not passed on the text path (`by name, text` and the unknown field failed), not passed on the JSON path (the level, `cooks` and the unknown field in JSON failed), a kitchen and options not told apart (`options are not a kitchen` failed; no golden sees this), and a file given to `--options` not read as an `options` declaration (`by path, text` failed). Restored: pass
- Mutation check: `cli/lr-config-lookup` — S1324, the lookup behaves as the text scan did, in three parts: declarations inside `local` are not searched (`a local kitchen` and `local options` failed), only a declaration at the start of a line is found (`a kitchen after other text on the line` failed), and the source text is searched for `kitchen NAME` when no declaration is found (`a kitchen in a comment or a string` failed, for the comment alone and for the string alone). No golden fails with these. Restored: pass
- Mutation check: `rtest/settings-form-roundtrip`, `cli/options-to-ozen` — S1375, the writer goes back to `kitchen today : Options` in `renderers/lib/settings.mjs` (the renderer test failed at the form of the text), and to `kitchen cli : Options` in `cli/src/main.c` (`options-to-ozen` and `short-options` failed, with `cli/render-entry` and 12 goldens that pass condition flags). Restored: pass
- P1-7 (2026-12-04): `std` has no `enum FatLevel`, no rule case `rinse before dessert` and no `@info`; `Tofu` and `Banana` list `prep`. The rows that left the vocabulary: `FatLevel` in `spec/vocab/axes.yaml`, the case for `dessert` in `spec/vocab/dirt.yaml` and in `spec/coverage/concept-relations.yaml`, and `info: true` of `afterStaining` in `spec/vocab/dirt.yaml` (put back at the gate of P1-8; see there). `spec/vocab/ingredients.yaml` keeps the axes of `Tofu` and `Banana` as they were (§4.17); no goal compares them. Expected outputs changed before the change of `std` (commit `683ee59`): `api/local-not-listed` (`registry-list`) and `api/schedule-diags-json` (already listed; its list of rule cases has no `dessert`). The check `std-check` of `G-LR-STD` waits for P2-6; its other four checks pass.
- Mutation check: `G-LR-STD` — S1364, one `uses ... for` is left in `stdlib/prelude.ozen`: the check of old forms and removed vocabulary gave 1 file. Restored: pass
- Mutation check: `G-LR-STD`, `G-STD-LISTS` — S1396, `enum FatLevel` is kept in `std`: the check of `G-LR-STD` gave 1 file. `G-STD-LISTS` does not see an enum that `std` has beyond the lists; it failed (`relations: 47 listed, 1 mismatched`) when the row of the removed case for `dessert` was kept in `spec/coverage/concept-relations.yaml`. Restored: pass
- Mutation check: `G-LR-STD` — S1397, `Tofu` is left without `prep`: the check counted 1 of the 2 ingredients. `cgolden/composite/wash-tofu` of the same row is added in P3-3. Also `cgolden/composite/wash-tofu` — S1397, `prep` removed from `Tofu`: the golden failed. Restored: pass
- Mutation check: `G-LR-STD-SAME` — S1365, the default heat of `simmer` is `medium`: `std-same: 33 actions, 1 differences`. Restored: pass
- Mutation check: `G-LR-STD-SAME` — S1384, `boilWater` returns `Water` in its initial state (`-> Water`): `std-same: 33 actions, 1 differences`. Restored: pass
- Gate after Phase 1 (P1-8, 2026-12-04, `build/lr-gate-p1b.txt`, at `0407399`): of the 186 goals that pass at `lr-start`, 181 pass. The five that do not: `G-PLAT-CI`, `G-PLAT-IOS` and `G-PLAT-ANDROID` (no CI run between pushes), `G-DS-SITE` (its check `pages run` reads the run of the Pages workflow, and `site/index.html` changed since the last push) and `G-DS-CONCEPT-GOALS` (until P6-3, as at the gate of Phase 0). Of the `G-LR-*` goals, these pass: `G-LR-DECISIONS`, `G-LR-COVERAGE`, `G-LR-SCOPE`, `G-LR-GOLDEN`, `G-LR-GOLDEN-ACCOUNTED`, `G-LR-GRAMMAR`, `G-LR-REMOVED`, `G-LR-SAMPLES-SCHEDULE`, `G-LR-STD-SAME`. `G-LR-NO-OLD-FORMS` counts 0 for `.ozen` files and 4 lines of `docs/concept.md`, which P6-3 rewrites. `G-SAMPLE-CHECK` and `G-REPO-NOREPLY` pass. The goldens number 826.
- Corrections at the gate of P1-8 (2026-12-04, to report to the user). The first run of the gate (`build/lr-gate-p1.txt`) showed three goals that this plan had broken:
  - `G-RF-NAMES`: 42 goldens added by P1-2 to P1-6 named a recipe or a binding with one letter (76 names). They have longer names now (commit `d5452f3`); the expected outputs changed in the names and the columns only.
  - `G-LR-NO-OLD-FORMS` for `.ozen` files: `cgolden/actiondef/no-typevar` wrote the example of S1244, `x: T<shape: peeled>`, which the goal counts as an old form outside `removed/` and `silent/`. The golden uses the one-letter name `Q` (the same commit); `T` as a name that is not defined stays in `cgolden/silent/output-unbound`. The core has no rule for a letter, so the two inputs take the same path.
  - `G-FB-SITE`: five examples of `site/index.html` used `kitchen twoCooks : Options`, `x: T` and `uses ... for`, and the checker runs them. They are in the new forms (commit `aadbff7`), ahead of P6-3, which rewrites the rest of the page's text.
  - `info: true` of `afterStaining` is back in `spec/vocab/dirt.yaml` (commit `0407399`): §4.17 changes only the rows of `FatLevel` and of the case for `dessert` there, and no goal reads the key. `std` has no `@info`.
- P2-1 (2026-12-04): `core/src/lang_items.def` holds 78 rows `OZNI_LANG(name, kind, owner, "use")`, and the core names a definition or a value of `std` only by the identifier that the table generates (`core/src/lang.h`, `core/src/lang.c`). `scripts/check-lang-items.py` (self-test: 35 cases, 0 failed) prints `lang-items: 78 rows, 0 not declared, 0 literals outside the table and the allow list`; `scripts/lang-items-allow.txt` has 9 words. `NAM024 reservedName` is registered after `SYN018`. `std` declares `ingredient Assembly` as a structural ingredient. The goldens number 830 (`langitems/` 3, `silent/std-replaced`). `G-LR-LANG-ITEMS` passes.
  - The completed list (the table of §4.15 is rewritten from the file): built in `Food`, `hands`, `sameFoodSameState`, `sameTool`, `allergicPerson`; 5 dimensions; 14 traits; the kinds `Sink`, `Dishwasher`; the axes `doneness`, `shape`, `cleaning`; the enums `Cue`, `Hardness`, `Cleanup`, `Preference`, `StrictMode`; the ingredients `Mixture`, `Assembly`; 6 actions; 13 types; 16 values; 6 properties; the source `provisional`.
  - Changes of the list against the plan as written. Added, because the code names them: the axis `shape` (the thickness of a cut), the enum `StrictMode` with its value `on` (the option `strict`), the source `provisional` (the mark of a provisional value), and each `...Spec` type of `std` as a row of its own (the core finds the type of a kitchen entry by the suffix `Spec`). Removed, because no code names them: `Length`, `Washing`, `Heat`, `AllergenKind`, `Diner`. The values of `cleaning`, `Cleanup` and `Preference` are 11 rows.
  - The table of built-in functions and constructors stands before the table of compiler-known names in §4.15, because the third command of `G-LR-LANG-ITEMS` reads every table from that heading to §4.16 and those functions are not rows.
  - Beyond S1282, the checker also asks that the value rows of `cleaning`, `Cleanup` and `Preference` stand in the order of their declarations (the core takes the order of the cleaning levels from the rows), and that every `type` of `std` whose name ends in `Spec` has a row. The core fails to compile when the rows of one of the three change in number or order without the code that reads them.
- How S1280 is read (2026-12-04, to report to the user):
  - Every declaration that enters the names of a module is a definition here, a `recipe`, a `menu`, a `kitchen` and an `options` block included: at `lr-start` each of them replaced a name of `std` with the info `NAM006`, and `recipe plate` took the place of the action `plate`.
  - A row that is a value reserves nothing: `enum Finish { done, wash, none }` gives no diagnostic, because a value is not a definition.
  - The definition that gets `NAM024` is left out of the names of its module, and its body is not checked. `std`, or the built-in meaning, stays in effect, so a later use of the name is read as the name of `std`.
  - `property strict = diagnostics(...)` outside `std` gives no `NAM024`: it adds diagnostics to the group `strict` (the roadmap's S191, `cgolden/dim/strict-group-extended`) and replaces nothing, like `extend action`. Any other compiler-known property written with `diagnostics(...)` is `NAM024`.
  - `-k NAME` and `--options NAME` still find a kitchen or an options block whose name is reserved, so that the run shows `NAM024` instead of the CLI's "not found".
  - Five existing goldens of `tests/golden/decl/` declare names of `std` to test the syntax through `debug ast`; they pass, and `check` on them would give `NAM024`.
- "Read `cleaning`, `Cleanup` and `Preference` from their declarations" (P2-1) is met by the rows and the checker: the meaning of each value is code, so the core cannot take a new value from a declaration, and the goal fails when `std` and the table differ. An options field is already checked against the declared enum (`config/options-bad-value`). A level of a rule case that is not a value of `cleaning` is still read as the default without a diagnostic; P2-2 makes it `NAM001` (`cgolden/silent/rule-unknown`).
- Mutation check: `G-LR-LANG-ITEMS` — S1278, `str_is(name, "Hazard")` is added in `core/src/sema.c`: `lang-items: 78 rows, 0 not declared, 1 literals outside the table and the allow list`. Restored: pass
- Mutation check: `G-LR-LANG-ITEMS` — S1279, `Assembly` is removed from `stdlib/prelude.ozen`: `not declared: Assembly (ingredient)`, `lang-items: 78 rows, 1 not declared, 0 literals outside the table and the allow list`. Restored: pass
- Mutation check: `cgolden/silent/std-replaced`, `cgolden/langitems/reserved-each-kind` — S1280, a reserved name keeps the info `NAM006`: both goldens failed. Restored: pass
- Mutation check: `cgolden/langitems/non-definition-names` — S1280, the word is reserved everywhere, tried as four changes (a `let` and a parameter; `extend action`; a kitchen entry; a value of an enum): the golden failed with each, and with the first `cgolden/linear/unused-non-food` and `cgolden/menus/make-buy-swap` failed too. Reserving `strict` for a property made with `diagnostics(...)` made it and `cgolden/dim/strict-group-extended` fail; freeing every such property made `cgolden/langitems/reserved-each-kind` fail. Restored: pass
- Mutation check: `cgolden/langitems/other-name-override` — S1280, every name of `std` is reserved: the golden failed, with five others that override a name of `std` (`modules/import-shadows-axis`, `modules/local-overrides-import`, `safety/allergen-bowl`, `safety/allergen-in-portion`, `serve/use-within-kakiage`). Restored: pass
- Mutation check: `G-LR-LANG-ITEMS` — S1281, `Assembly` is left undeclared in `std` (the same change as for S1279): the row is reported as not declared. `cgolden/composite/assembly-type` of the same row is added in P3-4. Restored: pass
- Mutation check: `G-LR-LANG-ITEMS` — S1282, `enum Preference` gains the value `quietKitchen` in `std` only: `not declared: the value quietKitchen of Preference has no row`. Restored: pass
- P2-2 (2026-12-04): `core/src/defcheck.c` visits each declaration of the writer's modules once, used or not, and resolves the names of S1258 that were read without a check: the entries of `axes`, the key and the value of `initial`, both sides of `leaves`, a default of a quantity parameter, the value of a `property`, the expression of a `check`, the cases and the target of a `rule`, `traits` and `extends` of a part, and the kinds of the entries of a kitchen. The eight other positions were already resolved. `local` is a mark on the declaration (`OZNI_N_Local` is gone); `debug ast` prints `local` before the kind of the declaration (`decl/local`, `decl/module`, both `syntax-dump`). The goldens number 858 (`defs/` 24, and `silent/rule-unknown`, `check-undefined`, `leaves-undefined`, `local-unchecked`). The same check over `std` (the switch that P2-6 uses) gives no diagnostic today. No existing golden and no sample gained a diagnostic.
- Choices in P2-2 that the spec leaves open (2026-12-04, to report to the user):
  - The value of `initial` is resolved as a value of the key's axis, and is `NAM001` otherwise; the value is not looked at when the key is not an axis. The arguments of a value written as a call are not checked.
  - A default is checked for a parameter whose type is a dimension, in an action and in a field of a `type`. The default of an enum parameter waits for P3-1 (`cgolden/silent/default-enum`, `TYP013`). A default that names another parameter is `NAM001`: the evaluator reads a default in the scope of the caller, where the parameters are not visible.
  - In the value of a `property`, the names inside a constructor, an expression or a list are resolved; the arguments of `diagnostics(...)` wait for P2-5, and the keys of a record value (`{ roughChop: 30 mm }`) are not resolved.
  - In a `check`, the fields of the type and of its parents are known names; a path that starts with `kitchen.` is left to the run with a kitchen, and the kind in `kitchen.has(KIND)` is resolved.
  - `extends` of a part is checked for an ingredient (its own parts and those of its traits); for a part of a `trait` it cannot be decided where the trait is defined.
  - Every `kitchen` declaration is checked, chosen with `-k` or not. A kitchen that reaches the API as a copy of a declaration of the project is checked at the original only, so that a diagnostic is given once.
  - A declaration marked `local` now takes every path of the same declaration without the mark. Before, a `local rule`, a `local extend action`, the codes of the checks of a `local type` and `local property strict = diagnostics(...)` were read past without effect.
- Found in P2-2 and not changed (2026-12-04, to report to the user):
  - `ozen bundle main.ozen` in `tests/golden/modules/qualified-make` ends with a segmentation fault (`lookup_local` reads a table that is null, from `dish_makes`); the same at `lr-start`. No test runs that command.
  - The name after `extend action` is not resolved: an extension of an action that is not defined gives no diagnostic of its own. S1258 does not list the position.
  - A default that names a `property` (`minutes: Time = longWait`) resolves, and `takes minutes` is then 0 s without a diagnostic.
- Mutation check: `cgolden/defs/name-*`, `cgolden/defs/name-builtins` — S1258, the field expressions are left unresolved (the definition stage is not run): the 13 goldens of the positions that were silent failed, with `defs/unused-definition` and `defs/local-same`; without the earlier resolution of `takes`, `defs/name-takes` failed. With the constructors of a `property` or the built-in functions taken out of the known names, `defs/name-builtins` failed. Also `cgolden/defs/name-param-requirement`, `cgolden/defs/name-param-requirement-forms` — S1258, the axis of a requirement is not looked at: `NAM001` for `donenes` left the first golden; the values are not looked at: its seven `TYP013` left (only under `!=`, under `has`, under `>=`, inside `contains`, in an ingredient type, in the second alternative: one line each); a definition that nothing uses is skipped (S1259): its nine new lines left; a name of a part is refused: `parts/inherit-trait` failed. A `local` definition skipped, the parameters of a recipe skipped, the list type skipped, and `TYP029` not given were seen by no test before the second golden was added; it expects each. Restored: pass
- Mutation check: `cgolden/silent/leaves-undefined`, `cgolden/silent/takes-undefined`, `cgolden/silent/rule-unknown`, `cgolden/silent/check-undefined` — S1258, the same two changes: `leaves-undefined`, `rule-unknown` and `check-undefined` failed with the first, and `takes-undefined` with the second (it rests on the resolution of `takes` of P1-5). Restored: pass
- Mutation check: `cgolden/defs/unused-definition` — S1259, an action or an ingredient is checked only when its name is used: the golden failed, with ten others whose definitions nothing uses. Restored: pass
- Mutation check: `cgolden/silent/local-unchecked`, `cgolden/defs/local-same` — S1260, a declaration with the mark is skipped: `defs/local-same` failed when the definition stage skipped it, and `silent/local-unchecked` when the check of `takes` skipped it. Restored: pass
- P2-3 (2026-12-04): a reference names a declaration of a kind that its position allows, or it is `TYP029 declarationKind` (registered after `TYP028`) with the name, the kinds allowed joined by `, ` in the order of the table of S1261, and the word of the kind found. The table of positions is `OZNI_REF_PLACES` in `core/src/resolve.h` (20 rows); the definition stage (`core/src/defcheck.c`) checks parents, `axes`, parameter types, `uses`, `leaves`, the `traits` and `extends` of a part, the type after `after` of a `rule`, the dimension of a `unit`, the parameters of an axis value and the entries of a kitchen, and the resolver checks the ingredient lines, `buy` and `plate ... on`. A name with no declaration (`Food`, `hands`, a value, an undefined name) is not a wrong kind; an undefined name stays `NAM001`. In `unit u : D = EXPR` a quantity of another dimension is `TYP001` at the expression (S1264), and the unit keeps the dimension `D` where it is used. In `uses K<...>` a bare argument that `K` does not declare in its own `modes` is `NAM001`, and a named argument other than `heated` is `NAM013`, at the definition and without a kitchen (S1388). The goldens number 892 (`defs/kind-*` 27, `defs/uses-args-known`, and `silent/parent-kind`, `uses-kind`, `ingredient-type-kind`, `plate-on-kind`, `unit-dim`, `uses-args`). The same check over `std` gives no diagnostic. No sample gained a diagnostic.
- Existing goldens rewritten by hand in P2-3: 1 input, `parts/aibiki-contains` (rule S1261: `ingredient Aibiki : Mixture` names an ingredient as a parent; the parent is dropped and the expected output is the same, so the file is not in `tests/lr/changed-outputs.txt`), and 1 output of an unchanged input, `api/local-not-listed` (`registry-list`, already listed).
- Choices in P2-3 that the spec leaves open (2026-12-04, to report to the user):
  - `ingredient X : Mixture` is `TYP029`, as the table of S1261 says (the parent of an ingredient is a trait). The parent had no effect: the result of `parts/aibiki-contains` is the same without it. `docs/concept.md` (its example of `Aibiki`) and the input of `decl/ingredient` (a syntax dump) still write the form; the document is rewritten in P6-3.
  - An ingredient line without a type (`pot: 2 pcs`) is checked like a line with one, at the name of the line: `["Pot", "ingredient, alias", "kind"]`. Before, the kind `Pot` became a food without a word.
  - The row "type of a parameter" covers the parameters of an action, an `extend action`, a trait, a recipe and a menu, and the types inside a list, an optional, a union and a ranged type. A `type` named as the type of a parameter is `TYP029` (found: `type`). The types of the fields of a `type` are not checked.
  - In `leaves: p on K`, a parameter `p` that is not a food is `TYP029` with the found kind `a parameter that is not a food`.
  - A wrong kind gives one diagnostic: an entry of `uses` of a wrong kind or with a wrong argument is not asked of the kitchen (no `KIT002`, `KIT001` on top), a vessel of a wrong kind is left out of the allocation and of the liquid check (no `KIT003`, `TYP014`), and a line of a wrong kind gives no `TYP002` when it is combined (`defs/kind-follow-uses`, `kind-follow-vessel`, `kind-follow-unit`).
  - The mode of `uses K<mode>` is looked up in the `modes` of `K` itself. A kind that inherits `HeatSource` declares none, and `uses IHStove<stovetop>` is `NAM001`; the scheduler never met such a requirement. The arguments written as a comparison (`>=`, `<=`, `has`) and the argument of a parent (`kind X : HeatSource<stovetpo>`) are not checked: S1388 names `uses`.
  - An entry of a kitchen written with a module (`pkg.Kind`) is not checked for its kind.
  - The name resolution of `leaves` of P2-2 read the first `leaves` line of a definition only; every line is read now (no expected output changed).
- Mutation check: `cgolden/defs/kind-*` — S1261, the parents are accepted by their text: `defs/kind-ingredient-parent`, `kind-trait-parent`, `kind-kind-parent`, `kind-vessel-parent`, `kind-dirt-parent` and `silent/parent-kind` failed. Each of the 20 rows of the table switched off in turn: the golden of the row failed each time. Also `cgolden/defs/kind-leaves-lines`, `kind-variant`, `kind-untyped-line`, `kind-params`, `kind-follow-uses`, `kind-follow-vessel`, `kind-follow-unit` — S1261, S1264, S1388, thirteen changes that no golden caught before these seven were added (only the first `leaves` line read; `uses` and `leaves` of a variant, a line without a type, the parameters of a recipe and of a trait and a type inside a list left unchecked; a non-food parameter accepted in `leaves`; each of the five places that keep a wrong kind to one diagnostic): each made at least one of the seven fail. Restored: pass
- Mutation check: `cgolden/silent/parent-kind`, `cgolden/silent/uses-kind`, `cgolden/silent/ingredient-type-kind`, `cgolden/silent/plate-on-kind` — S1261, the row of each position switched off (the parent of an ingredient, `uses`, the type of an ingredient line, the vessel of `plate ... on`): the golden of that position failed, the three others passed. Restored: pass
- Mutation check: `cgolden/silent/unit-dim` — S1264, the dimension of the unit is taken from the expression: the golden failed (no `TYP001`). Restored: pass
- Mutation check: `cgolden/silent/uses-args`, `cgolden/defs/uses-args-known` — S1388, the arguments are checked only when a kitchen is given: `silent/uses-args` failed; `heated` refused: `defs/uses-args-known` and 20 others (`sched/preheat-*`) failed. Restored: pass
- P2-4 (2026-12-04): `core/src/fields.def` holds 63 rows `OZNI_FIELD(owner, name, sort, type, inside)`, and the definition stage checks the body of an `ingredient`, a `trait`, a `kind`, a `vessel`, a `dirt`, a `source`, an `action` and an `extend action` against it. A field, a section or a bare word that is not a row is `NAM023 unknownField` (registered after `SYN018`) at its name, with the kind of declaration as `ozen debug fields` prints it (`ingredient.props`, `part`, `variant`, ...; `dirt` has no row) and the name; its value or content is not looked at. A value is checked against the type of the row: `TYP001` with the dimension found and the dimension wanted, `TYP013` for a name that is not a value of the enum or axis, `TYP015` with the sort wanted and the sort found, and `NAM011` for an unknown unit. Inside `heating` a key that is not an action is `NAM001`, and the keys inside it are the four rows and the values of `doneness` read from `std`. `meta { }` is a row of the five declarations of S1268 and nothing inside it is resolved or checked. `ozen debug fields` prints the rows, `kind field type`. The rows of `kitchen` are printed and are checked from P2-6; the rows of `package` are printed, and `PKG004` stays its diagnostic. The goldens number 906 (`defs/fields-known`, `fields-unknown`, `fields-sort`, `fields-forms`, `marker-in-parts`, `meta-ignored`, `meta-ignored-schedule`, `meta-syntax-error`, and `silent/field-typo`, `props-typo`, `props-dim`, `props-enum`, `heating-keys`, `body-marker`); `cli/lr-debug-fields` passes, and so does the first check of `G-LR-FIELDS`. The second check (each field in backticks in `reference/language.md`) waits for P6-2.
- The table of fields of §4.15 gained five rows in P2-4 (2026-12-04, to report to the user): `density` and `unitWeight` in the `props` of a part, which the core reads (`parts/alias-widest-range` writes them), and `retrieved`, `location` and `quote` of a `source`, which `tools/stdcheck` and `tools/vocabcheck` require and every source of `std` writes (D178: a field that a tool reads is a row). Without them the existing golden and 30 lines of `std` were `NAM023`.
- A mistaken input corrected in P2-4: `silent/props-dim` wrote `preheatTime: 1..2 l`, and `std` has no unit `l` (the litre is `L`), so the line was `NAM011` and not the `TYP001` that the row is about. The input says `L`; the expected output is unchanged.
- Existing goldens in P2-4: 1 output of an unchanged input, `api/local-not-listed` (`registry-list`, already listed). No sample gained a diagnostic.
- Choices in P2-4 that the spec leaves open (2026-12-04, to report to the user):
  - A field written in the form of a section (`axes { }`), a section written as a field (`props: 3`) and a field directly in `parts` (`skin: 3`) are `TYP015` (`Names` or `Section` wanted). A line of an action written with a colon (`takes: 5 min`) and a known field written as a bare word (`structural`) are `NAM023`.
  - A field of names takes names or the empty list (`axes: []`, as `std` writes); a value written as a call (`refuse: fct(...)`) is not checked; the `kind` of a `source` is not checked (the core does not read it).
  - Inside `heating`, a key that names a declaration that is not an action (`Onion { }`) is `NAM001`, as S1386 words it.
  - `abstract`, `discard` and `combine` are off when the field is absent or its value is `false`, and on otherwise. Before, `abstract: false` and `combine: false` were read as true. No golden pins the reading of `false`.
  - A number without a unit in `props` (`refuse: 0.2`, `yield: 0.25`) is read as a dimensionless quantity. Before, it was not read. No golden pins it.
  - A field written twice gives no diagnostic: the first one is used (`uses` and `leaves` lines add up), as before.
  - `core/src/sema.c` and `core/src/defs.c` changed for the reading of the Bool fields and of the bare numbers.
- Mutation check: `cgolden/defs/fields-known`, `cgolden/defs/fields-unknown` — S1265, unknown fields are ignored: `defs/fields-unknown` and `silent/field-typo` failed. Each of the 63 rows taken out in turn: a golden failed for each row of a checked declaration, and `cli/lr-debug-fields` with `G-LR-FIELDS` for the rows of `kitchen` and `package`. Restored: pass
- Mutation check: `cgolden/silent/field-typo` — S1265, the same change: the golden failed (no `NAM023`). Restored: pass
- Mutation check: `cgolden/silent/props-dim`, `cgolden/silent/props-enum`, `cgolden/defs/fields-sort` — S1266, a value is read without a check: the three failed. Restored: pass
- Mutation check: `cgolden/silent/props-typo` — S1267, unknown keys of `props` are ignored: the golden and `defs/fields-unknown` failed. Restored: pass
- Mutation check: `cgolden/silent/heating-keys` — S1386, only the keys it knows are read: the golden and `defs/fields-unknown` failed. Restored: pass
- Mutation check: `G-LR-STD` — S1386, `par` is refused as a key: the definition stage over `std` gave five more diagnostics (the goal's command arrives with P2-6), and `defs/fields-known` failed with five other goldens. Restored: pass
- Mutation check: `cgolden/silent/body-marker`, `cgolden/defs/marker-in-parts` — S1387, bare words are ignored: `silent/body-marker` failed; a bare part name refused: `defs/marker-in-parts` and `defs/fields-known` failed. Restored: pass
- Mutation check: `cgolden/defs/meta-ignored` — S1268, `meta` is refused: `defs/meta-ignored`, `defs/meta-ignored-schedule` and `defs/fields-known` failed. Restored: pass
- Mutation check: `cgolden/defs/meta-syntax-error` — S1268, the content of `meta` is skipped without parsing: the golden and `decl/ingredient` failed. Restored: pass
- Mutation check: `G-LR-FIELDS`, `cli/lr-debug-fields` — S1269, a field that is not in the table is printed: the CLI case failed at the number of fields and the goal at its diff. Restored: pass
- The checker of unknown annotations (P2-5, 2026-12-04): `scripts/check-annotations.sh` runs `check` without `--record` over every tracked `.ozen` file whose expected output has no `NAM022` (the tests of the item are told by their own expectation). `scripts/check-record-annotations.sh` and its self-test stay: `G-RC-SELFTESTS` of the record plan names them in `scripts/selftests.txt`.
- P2-5 (2026-12-04): `core/src/annotations.def` holds 22 annotations with their targets and arguments (17 kinds of target), and both the checks of the definition stage and `ozen debug annotations` (lines `name: target, target`) are made from it; the list of names in `core/src/sema.c` is gone, and so is `info`. An annotation that is neither a row nor a `property` whose value is a call of an annotation of serving time is `NAM022`, with the record checks on or off. A row on a target it does not list is `TYP017`; a second annotation of serving time on one item is `TYP017` at the second; `@unattended` on a statement is `TYP017`. Arguments: `TYP001` for a quantity of another dimension, `NAM013` for an unknown named argument, `NAM012` for a missing or an extra one, `NAM014` for a named argument written twice, `NAM001` for an undefined name, `TYP015` where a name is wanted and an expression is written. `supplied`, `lines`, `notRecorded`, `cue` and a `@source` that gives a position are looked at only with `--record`, as the record plan says. In `@allow`, `@warn`, `@deny`, `@expect`, in the CLI options and in `diagnostics(...)` of a `property` of the writer, a name that is not a diagnostic, a category with a diagnostic (or with a declared `check` code) or a group is `NAM017`; no argument is `NAM012`. The goldens number 918 (`defs/annotation-targets`, `annotation-info`, `annotation-args`, `annotation-forms`, `annotation-property`, `annotation-record-off`, and `silent/annotation-typo`, `annotation-dim`, `annotation-target`, `annotation-two-timings`, `annotation-keepwarm-name`, `levels-unknown`); `cli/lr-levels-unknown-flag` and `G-LR-ANNOTATIONS` pass (`annotations: 1074 files, 1074 checked, 0 with NAM022`). `std` and the samples gained no diagnostic; no diagnostic code was added.
- Existing goldens in P2-5: 3 inputs rewritten by hand (`input-changed`, rules S1270, S1273, S1274): `api/plate-notes` (a plate had `@chilled @serveWithin(30 min)`; it keeps `@chilled`, and the note of `serveWithin` leaves the output), `record/continuation` (`@info` becomes `@deny` in the syntax dump), `record/annotation-defined` (the property was `60 degC`; it is `serveWithin(0..10 min)` written on the recipe, and the output is the same). 3 outputs of unchanged inputs (`new-diagnostic`): `pipe/unattended` and `syntax/annotation-target` (`@unattended` on a `let`, S1275), `record/switch-off-marked` (`@fancy` without `--record`, S1270). Seven other inputs of `decl/` and `record/` are syntax dumps that `check` would now diagnose (`TYP017`); their goldens do not run `check`.
- Choices in P2-5 that the spec leaves open (2026-12-04, to report to the user):
  - A `property` gives a new name only to the four annotations of serving time. `property inBowl = vessel(Bowl)` with `@inBowl` is `NAM022`: the core does not read `vessel` through a property, and the name would be accepted without effect. `keepWarm`, `chilled` and `frozen` are now read through a property as `serveWithin` was. S1270 words it as "a call of a built-in annotation".
  - `keepWarm` needs `on`; `max` may be left out. The positional parameters are named `time` (`useWithin`, `serveWithin`), `name` (`allow`, `warn`, `deny`, `expect`, `source`, `group`), `level` (`needs`) and `vessel`. `@vessel` takes names joined by `or`.
  - A quantity argument must be written as a literal: a name or a call there is `TYP015`, because the evaluator reads a literal only.
  - `serve` counts as a statement, `let (a, b) = ...` as a `let`, and a field under `props` at any depth as a field of `props`. Nothing inside `meta` is looked at. An `extend action` takes no annotation in the grammar.
  - `uses hands @source(step: 1)` gives nothing without `--record` (before, `TYP017` always); with `--record` a `@source` that gives a position on a target outside the table is `TYP017`.
  - A group may list a category or another group, and the levels follow it.
  - Not changed: `@group` on an ingredient line is allowed by the table and read by nothing; the text of `NAM022` in `phrases/` still says "nor a definition".
  - Not pinned by a golden: the `@source` position rule with `--record` on a wrong target, the schedule of `keepWarm` through a property, and most wrong targets beyond the one per annotation of `defs/annotation-targets` (the table itself is compared with §4.15 by `G-LR-ANNOTATIONS`).
- Mutation check: `cgolden/silent/annotation-typo`, `cgolden/defs/annotation-property` — S1270, `NAM022` only with the record checks: `silent/annotation-typo`, `defs/annotation-info` and `record/switch-off-marked` failed; every `property` refused as an annotation: `defs/annotation-property` failed. Restored: pass
- Mutation check: `G-LR-ANNOTATIONS` — S1270, `chilled` is left out of the table: `scripts/check-annotations.sh` counted 9 files with `NAM022`, the diff with §4.15 was not empty, and `defs/annotation-targets` failed. Restored: pass
- Mutation check: `cgolden/defs/annotation-targets`, `cgolden/defs/annotation-record-off`, `G-LR-ANNOTATIONS` — S1271, every target is allowed: `defs/annotation-targets` and `silent/annotation-target` failed with 6 others; the record annotations checked without `--record`: `defs/annotation-record-off` failed with 63 others; a row or a target taken out of the table: the diff of the goal was not empty each time. Restored: pass
- Mutation check: `cgolden/silent/annotation-target` — S1271, the same change: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/annotation-target` — S1275, `@unattended` on a statement accepted without effect: the golden failed, with `pipe/unattended`. Restored: pass
- Mutation check: `cgolden/silent/annotation-dim`, `cgolden/silent/annotation-keepwarm-name`, `cgolden/defs/annotation-args` — S1272, the number is read without its unit: `silent/annotation-dim` and `defs/annotation-args` failed; the name of `on` is not resolved: `silent/annotation-keepwarm-name` failed. Restored: pass
- Mutation check: `cgolden/defs/annotation-info` — S1273, `info` is kept in the table: the golden failed, and so did the diff of `G-LR-ANNOTATIONS`. Restored: pass
- Mutation check: `cgolden/silent/annotation-two-timings` — S1274, the first is taken and the second ignored: the golden failed. Restored: pass
- Mutation check: `G-LR-ANNOTATIONS` — S1276, `debug annotations` prints names only: the diff with the table of §4.15 was not empty. Restored: pass
- Mutation check: `cgolden/silent/levels-unknown`, `cli/lr-levels-unknown-flag` — S1277, any three capital letters are accepted: the golden failed (no `NAM017` for `XYZ` and `QQQ`) and the CLI case failed at `--allow QQQ: status`. Restored: pass
- P2-6 (2026-12-04): the body of a `kitchen` is checked from the `kitchen` rows of `core/src/fields.def`. Another section, a field written directly in the kitchen, a bare word and a `meta` block are `NAM023`; the content of an unknown section is not read, by the checks or by the scheduler (`plcaes { oven: Oven }` with `-k` now also gives `KIT002`). Two entries of one kitchen with the same name, in one section or in two, are `NAM004` at the name of the later one. A key of `calibration` is looked up in the `modes` of `HeatSource` (`NAM001` otherwise) and its value is dimensionless (`TYP001` otherwise; `110 %` passes). `kitchen k : Kitchen` passes and any other type but `Options` is `TYP015` with `Kitchen` and the name; an undefined type stays `NAM001` alone. The `{ fields }` of an entry are checked in every kitchen of the target, with and without `-k` (before, only in the chosen kitchen), and the copy of a kitchen chosen by name is checked once. `ozen debug std-check` runs the definition stage over the embedded `std` (the mode `OZNI_MODE_STD_CHECK`): the load diagnostics, the kinds, fields and annotations, the units, the checks of definitions (outputs, effects, durations, part names) and the names of diagnostics in the level annotations and in `diagnostics(...)`. It leaves out the reachability of axis values (S1395), and with it the rest of the check of axes (the contradictions between effects, which is outside §4.2 to §4.5 and gives nothing on `std`), the check codes of a package (`PKG013`, `PKG014`: `std` declares `SCH101` itself), the levels and `NAM018`, and the checks of a chosen kitchen, options and rules. The goldens number 924 (`silent/kitchen-section`, `kitchen-entry`, `calibration-keys`, `config/calibration-known`, `config/kitchen-annotation`, `defs/kitchen-forms`); `cli/lr-stdlib-check` and `G-LR-STD` pass; no existing golden changed; no diagnostic code was added. `std` and the samples gained no diagnostic.
- Choices in P2-6 that the spec leaves open (2026-12-04, to report to the user):
  - Forms: a bare word or a section inside `places`, `tools` or `tableware` is `TYP015` with `Entry` and `Name` or `Section`; an entry whose value is not a name is `TYP015` with `Name` (a qualified `lib.Pot` was skipped without a diagnostic before); a section written as a field (`places: 3`) is `TYP015` with `Section`; a bare mode or a call in `calibration` is `TYP015` with `Quantity`.
  - `kitchen k : T` where `T` is a type derived from `Options` is still read as options, until the user decides the open point of §8 on a writer's own options type.
  - The case of S1395 "a build whose `std` has an unknown field" is a unit test of the core (`core/tests/unit/stdcheck/stdcheck_test.c`, the CMake test `std_check_other_std`), not a part of `cli/lr-stdlib-check`: the CLI test has one binary, whose `std` is the real one. The unit test links the core with a small `std` of its own and expects 15 diagnostics, each with `std/prelude.ozen` and its position, and no `TYP008` for an axis value that nothing makes. `cli/lr-stdlib-check` checks the command on the real `std` (the result line, the status, no argument, the usage); S1364's `ozen check stdlib` of §5.2 cannot be run, because a definition of a known name outside `std` is `NAM024`.
  - Three checks that are outside §4.2 to §4.5 run over `std` with the others, because they share the pass: `NAM015 partTraitClash`, `TYP005 baseUnitChanged` and the placing of `?`. They give nothing on `std`, and no test fixes them for `std`.
  - Not changed: a key or a section of a kitchen written twice (the first is read), the values of the fields of an entry that pass without a check (`burners: "x"`, `count: [1]`, `workSpots: nosuch`, a field written twice), the `check`s of a parent options type (not run), and `--options today` with `kitchen today : MyOptions` in the JSON path (`NAM001` with `MyOptions`, as before). `cli/README.md` lists `debug std-check` and `debug fields` in P6-3.
- Mutation check: `cgolden/silent/kitchen-section` — S1321, any section is read: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/kitchen-entry` — S1322, an entry that is not a kind is dropped: the golden failed, with `defs/kind-kitchen-places`, `defs/kind-kitchen-tableware` and `defs/name-kitchen-entry`; two entries of the same name accepted: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/calibration-keys`, `cgolden/config/calibration-known` — S1401, the keys it knows are read and the others passed over: `silent/calibration-keys` failed, with the unit test; the known keys refused: `config/calibration-known` failed, with `defs/fields-known` and `sched/calibration`. Restored: pass
- Mutation check: `cgolden/config/kitchen-annotation` — S1323, the type after `:` is read as options: the golden failed. Restored: pass
- Mutation check: `G-LR-STD`, `cli/lr-stdlib-check` — S1395, the modules of `std` are skipped: the unit test `std_check_other_std` printed none of its 15 diagnostics (each of the three passes skipped alone took its own lines: 6, 7 and 2); the goal and the CLI test cannot see it, because the real `std` has no diagnostic either way. Restored: pass
- Mutation check: `cli/lr-stdlib-check` — S1395, the reachability check is applied to `std`: the CLI test failed with eight `TYP008` (`surface`, `dark`, `charred`, `salted`, `marinated`, and the three values of `cleaning` that only a rule gives), and the unit test gained `TYP008` for `par`. Restored: pass
- The requirement of a parameter (found in P2-6, 2026-12-04; S1258 "a parameter type", S1259): the arguments of a food type (`Food<...>`, an ingredient or an alias) were read only when a call was checked. An axis that is not defined failed every call with `TYP006`, and a value that is not one of the axis passed every food under `!=` (`Food<shape != inShel>` took an egg in its shell). The definition stage now reads each alternative of each argument: the axis is `NAM001` when undefined and `TYP029` (kinds allowed: `axis`) when it is another declaration; the value, or the head of a value with arguments, is `TYP013` with the axis and the name when it is not a value of that axis, for `:`, `!=`, `>=`, `<=` and `has` alike; a bare name is `NAM001` when it is neither a declaration nor the name of a part of some ingredient or trait; the inside of `contains X<...>` follows the same rules. It applies to the parameters of actions, recipes, menus and axis values, inside a list type too, to a `local` definition, and to `std` through `debug std-check`. The name of another parameter written as a value (`Food<shape: style>`) is `TYP013`: the evaluation never replaced it and read it as a value named `style`. The goldens number 926 (`defs/name-param-requirement`, `defs/name-param-requirement-forms`, which make 23 files `defs/name-*`); no existing golden, sample or definition of `std` changed. A definition with such a mistake now gives its diagnostic and, for `:`, `>=` and a bare name, the `TYP006` of each call as before.
  - Not changed (to report to the user): a bare name that is defined and is neither a trait, an ingredient nor a part (`Food<Knife>`) passes the definition and no value satisfies it; a part of another ingredient (`Buri<leaf>`) passes; the arguments of a value (`shape: cut(slicee, 3 mm)`), a value that is not a name, the operator against the kind of axis (`prep: washed`, `doneness has done`), and the arguments of an equipment type (`p: Pot<nosuch>`) are not looked at; the name after `extend action` (P2-2) and the part named in an element of a tuple output (S1251 reads it at the call) stay as they were.
- Gate after Phase 2 (P2-7, 2026-12-04, `build/lr-gate-p2.txt`, at `42c6b61`): of the 186 goals that pass at `lr-start`, 181 pass. The five that do not are those of the gate of Phase 1, for the same reasons: `G-PLAT-CI`, `G-PLAT-IOS`, `G-PLAT-ANDROID`, `G-DS-SITE` and `G-DS-CONCEPT-GOALS`. Nothing was pushed after Phase 1, so there is no CI run of a previous push to read for `G-PLAT-CI`. Of the `G-LR-*` goals, these pass: `G-LR-DECISIONS`, `G-LR-COVERAGE`, `G-LR-SCOPE`, `G-LR-GOLDEN`, `G-LR-GOLDEN-ACCOUNTED`, `G-LR-GRAMMAR`, `G-LR-REMOVED`, `G-LR-SAMPLES-SCHEDULE`, `G-LR-STD-SAME`, `G-LR-LANG-ITEMS`, `G-LR-ANNOTATIONS`, `G-LR-STD`. `G-LR-FIELDS` passes its first check (the table of the core against §4.15) and waits for `reference/language.md` (P6-2) for the second. `G-SAMPLE-CHECK` and `G-REPO-NOREPLY` pass. The goldens number 926.
- P3-1 (2026-12-04): one place of `core/src/sema.c` decides the sort that a parameter wants (`Food`, `Quantity`, the name of the enum, `Equipment`, `List`) and the sort that an argument has (`Food`, `Quantity`, `String`, `List`, `Bool`, `Range`, `Tuple`, `Record`, `Value` for a value of an enum or an axis, `Equipment` for a kind, a trait or a vessel, `Definition` for another definition, `Nothing` for the result of an action without an output), and the calls of actions, `make`, the built-in functions, the values of `let` and the items of `plate`, `assemble` and `choose` use it: `TYP015` with the two words, at the argument. A value of another enum or axis for an enum parameter is `TYP013`. A default is checked once at its definition, used or not, in `std` too. `make` gives `NAM012` for each extra argument, `NAM013` for an unknown named one, `NAM014` for one written twice and `NAM020` for a name that is not a recipe. A tuple binding of another length is `TYP015` with the two counts, at the names. The amount of a `buy` and of an item of `assemble` is `TYP001` unless it is a mass, a volume or a count. `serve b after a + T`, a second `serve` of the same name, and the words after `plate` and `choose` are checked when the definition is read, in every branch. An argument whose own evaluation gave an error adds no diagnostic and puts the result in error. The goldens number 962 (the 28 of `argcheck/` and `silent/` that §5.3 names, and `argcheck/builtin-forms`, `equipment-kind`, `item-sorts`, `item-lists`, `definition-member`, `default-once`, `refused-use`, `defs/name-default-food`); `std` and the samples gained no diagnostic; no diagnostic code was added.
- Existing goldens in P3-1: `args/default-unchecked` expected no diagnostic for `time: Time = 3 ml`; it expects `TYP001` at each of the two defaults (`new-diagnostic`, S1285). Eight inputs of `record/` wrote `plate main { ... }` or `plate side { ... }`, which S1292 refuses; they write `plate perPerson`, and the positions on those lines move by five columns (`input-changed`; the outputs of `plate-supplied` and `position-plate-coverage` are the same). `record/unstated-place` and `unstated-place-off` also lose the `LIN005` of an ingredient that is written in a call with an unstated element. `modules/import-forms` bound a unit as a value (`let usCup = cup`), which S1294 refuses; it writes each unit in a quantity (`1 jp.cup`), with the same output.
- Added beyond the rows of §5.3, because the forms passed without a diagnostic (2026-12-04, to report to the user): the sorts of the arguments of `split`, `volume` and `heating` (S1293 names three functions as examples); the number of arguments of a built-in function (`NAM012` at the call when one is missing and nothing else is wrong, at each extra one otherwise), a named argument of one (`NAM013`), and two quantities of other dimensions in `min` and `max` (`TYP001`); an equipment argument of a kind that is neither the kind or trait of its parameter nor derived from it (`TYP015` with the type of the parameter and the name written, as for `kitchen k : T`); an item of `plate` or `assemble` and an alternative of `choose` that is not one food (`TYP015`; `plate ... { split(x, 100 g) }` plated nothing before); a definition named through a module (`let x = jp.cup`); an undefined default of a food parameter (`NAM001`, S1258).
- Choices in P3-1 that the spec leaves open (2026-12-04, to report to the user):
  - A food written in a call counts as used for `LIN005`, also when the call is refused. A food written where no food is taken (a refused argument, an extra or a named one, an argument of a function that only reads) is not consumed, so a later use is not `LIN001`.
  - Not pinned by a golden: that a refused `split` consumes the food it takes; that a food in an extra or an unknown named argument of an action counts as used; that a part with the mark gives no `LIN003`.
  - A parameter `T?` takes `none`. A trait type is a food parameter in a recipe and an equipment parameter in an action (S1385), so a food passed for an equipment parameter is `TYP015` with `Equipment`, not `TYP006`.
  - S1289 holds for a food or `[Food]` argument in error. A quantity, enum or equipment argument in error is accepted as before, because an unbound parameter of a recipe and `[unstated]` are the same value. A call that reported a wrong sort gives a result in error.
  - A name that already has a diagnostic gets no `TYP015` on top (`let k = home` is `NAM008` alone). `let h = high` is `TYP015` with `Value` twice: the word for what is wanted and the word for an enum value are the same.
  - A value that is one food, one quantity or one list counts as one in a tuple binding; a value in error gives no diagnostic of the count.
  - Not changed: the second argument of `heating` is read as the text of any expression; `fct` is known only in the value of a property; a built-in function inside `takes` or `uses` gives no diagnostic of its arguments; an undefined default of an equipment parameter passes; the arguments of an equipment type (`HeatSource<stovetop>`) are not compared; a name through two modules (`a.b.c`) is not looked up; `make r()` with a parameter left out leaves it unbound; the sorts of the values that `--options` replaces are those of the existing check. The diagnostics inside a `repeat` are given once for each round, as before.
- Mutation check: `cgolden/silent/positional-swap`, `cgolden/silent/food-for-time`, `cgolden/silent/quantity-for-food`, `cgolden/silent/string-for-food`, `cgolden/silent/enum-quantity` — S1283, only food and quantity parameters are checked: `silent/positional-swap` and `silent/enum-quantity` failed, with `argcheck/sorts`, `argcheck/enum-other-enum` and `silent/enum-other`; the other three goldens of the row are about food and quantity parameters, which that change keeps checked; they failed before the checks existed (at `8164045`). Restored: pass
- Mutation check: `cgolden/argcheck/sorts` — S1283, the same change: the golden failed; the word `Equipment` lost: the golden failed. Restored: pass
- Mutation check: `cgolden/argcheck/list-for-food` — S1283, a list is refused for a food parameter: the golden failed with 151 others; one food accepted for `[Food]`: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/enum-other`, `cgolden/argcheck/enum-other-enum` — S1284, any defined name is accepted: both failed. Restored: pass
- Mutation check: `cgolden/silent/default-enum`, `cgolden/silent/default-dim` — S1285, a default is checked when it is used: both failed, with `args/default-unchecked` and the unit test of `std`. Restored: pass
- Mutation check: `cgolden/argcheck/too-many`, `cgolden/silent/make-args` — S1286, the extra arguments are dropped: in an action `argcheck/too-many` failed, in `make` `silent/make-args` failed. Restored: pass
- Mutation check: `cgolden/silent/make-args`, `cgolden/silent/make-not-recipe`, `cgolden/argcheck/make-sort` — S1287, unknown named arguments are dropped: `silent/make-args` failed; the sorts of `make` not looked at: `argcheck/make-sort` failed; a name that is not a recipe accepted: `silent/make-not-recipe` failed. Restored: pass
- Mutation check: `cgolden/silent/list-non-food` — S1288, the whole call is skipped: the golden failed. Restored: pass
- Mutation check: `cgolden/argcheck/error-once` — S1289, `TYP015` is reported for the error value: the golden failed with 42 others; the result is not put in error: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/buy-dim`, `cgolden/argcheck/assemble-amount` — S1290, any known quantity is taken: both failed. Restored: pass
- Mutation check: `cgolden/silent/serve-after`, `cgolden/argcheck/serve-duplicate` — S1291, the number is read without its unit: `silent/serve-after` failed; the name after `after` not looked at: it failed; two `serve` of one name allowed: `argcheck/serve-duplicate` failed. Restored: pass
- Mutation check: `cgolden/silent/plate-word`, `cgolden/argcheck/choose-word` — S1292, every word but `shared` is `perPerson`: both failed; `choose` accepts `shared`: `argcheck/choose-word` failed. Restored: pass
- Mutation check: `cgolden/silent/builtin-args` — S1293, the function returns unknown: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/definition-as-value`, `cgolden/silent/record-as-value` — S1294, the unknown value is bound: both failed. Restored: pass
- Mutation check: `cgolden/egg/list-bound` — S1294, a list is refused as a value: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/tuple-fewer`, `cgolden/argcheck/tuple-more` — S1295, what there is is bound: both failed. Restored: pass
- P3-2 (2026-12-04): requirements, effects, `until:` and the key that the scheduler gives a food read the leaves of a value; a single food is a value with one leaf, and a composite's own axes are neither read nor written. `combine` no longer gives a mixture a `doneness`, and `ingredient Mixture` in `std` declares no axes; `G-LR-STD-SAME` passes `--composite-axes` from here on. The type of a composite shows its leaves only. Every leaf must meet one of the alternatives of a requirement; a leaf without the axis meets `!=` only; a trait is tested on every leaf, while the core's own checks (`Hazard`, `Liquid`, allergens, `RawEdible`) read a composite as before. An effect reaches every leaf that has its axis and raises an ordered axis only. A list argument is matched as the composite it makes, and a diagnostic on a list still points at the element and names it; on a bound value it points at the argument. The goldens number 979 (`composite/display`, `requirement-leaves`, `bound-equals-list`, `leaf-without-axis`, `traits`, `contains-leaves`, `effect-each-axis`, `effect-raise`, `silent/mixture-shell`, `silent/mixture-effects`, and seven of the choices below); the diagnostics of `samples/` did not change, nor did their schedules; `debug ir`, `debug steps` and `debug definitions` of every sample change in three ways only (a composite's own `doneness` leaves the type, `fry` and `blend` mark the leaves, `Mixture` lists no axes). The point to confirm in P3-2 (a requirement that mixes a trait and a state, applied leaf by leaf) changed no sample.
- Existing goldens in P3-2: 23 outputs of unchanged inputs (`composite-type`, S1296, S1297, S1303): 20 show `Mixture<doneness: ..., contains ...>` or a type named after a recipe with the same prefix, `std/prelude-contents` and `state/blend-list` also show the effect on the leaves, `api/local-not-listed` lists `Mixture` without axes (already listed for `registry-list`), and `serve/use-within-missed-json` gives the scheduler's key `Mixture/-` where it was `Mixture/raw`. Two of them, `actiondef/food-param` and `actiondef/out-tuple`, were added in P1-4 and are not in `tests/lr/changed-outputs.txt`; their expectation was the display of that time, and is corrected for S1296.
- Choices in P3-2 that the spec leaves open (2026-12-04, to report to the user; each pinned by a golden of `composite/`):
  - The type of a parameter is matched leaf by leaf too: a bound mixture of two pieces of pork passes `x: Pork<doneness: done>`, of pork and beef passes an alias `Pork | Beef`, of two waters passes `boilWater` (`types-by-leaf`; before, the list passed and the bound value was `TYP006`). A trait used as a type (`base: Meat`, `-> Meat`) asks every leaf: a mixture of two meats passes, of meat and onion does not (`trait-as-type`).
  - A list is matched as the composite it makes, so `contains` and a `Mixture<...>` type see the whole list (`list-as-whole`; before, they were tried on each element and every element failed).
  - A leaf whose type is undefined is not checked against a requirement: its `NAM001` is the only diagnostic (`undefined-leaf`).
  - An empty composite meets every requirement (`empty-and-until`). `until:` that no leaf can reach because no leaf has the axis is `TYP023`, where it was `TYP022`; when every leaf is already past the target it is `TYP023` as before.
  - `TYP007 cutCoarser` is given once for a call, not once per leaf (`coarser-once`).
  - The key of a composite in the schedule is the lowest `doneness` of its leaves, `-` when none has the axis, as for a single food without it.
  - What S1300 changes for a writer (`leaf-without-axis-outputs`): a mixture with sugar, salt or a roux fails `doneness: done` in a result type (`TYP019`) and in the argument of `make` (`TYP006`), where the mixture's own `doneness` passed it before. `--fixes` no longer offers `wash(m)` when a leaf of `m` has no `prep`.
- Mutation check: `cgolden/composite/display` — S1296, the mixture's own `doneness` is printed: the golden failed, with 18 others. Restored: pass
- Mutation check: `G-LR-STD-SAME` — S1297, `axes: doneness, prep` kept on `Mixture`: `std-same: 33 actions, 1 differences` (`Mixture: declares the axes [doneness, prep]`). Restored: pass
- Mutation check: `cgolden/composite/requirement-leaves` — S1298, the mixture's own axes are read: the golden failed, with `bound-equals-list`, `traits`, `silent/mixture-shell` and `menus/output-type-checked`. Restored: pass
- Mutation check: `cgolden/silent/mixture-shell`, `cgolden/composite/bound-equals-list` — S1299, a bound value reads the mixture's own axes: the same five failed. Restored: pass
- Mutation check: `cgolden/composite/leaf-without-axis` — S1300, a missing axis satisfies `:`: the golden failed, with `bound-equals-list` and `args/continues-after`. Restored: pass
- Mutation check: `cgolden/composite/traits` — S1301, a required trait is tested on any leaf: the golden failed, with `egg/list-alt-mixed` and `egg/list-trait-fail`. Restored: pass
- Mutation check: `cgolden/composite/contains-leaves` — S1302, `contains` is matched against one leaf: the golden failed. Restored: pass
- Mutation check: `cgolden/silent/mixture-effects`, `cgolden/composite/effect-each-axis` — S1303, only `doneness` is raised: both failed, with `effect-raise`; the effect given to the first leaf only: seven goldens failed. Restored: pass
- Mutation check: `cgolden/composite/effect-raise` — S1304, every leaf is set to the value: the golden failed, with `egg/mixture-par` and `state/ordered-no-regress`; the same in `until:`: it failed with `until/list-time-and-until`. Restored: pass
- Mutation check: the existing `cgolden/until/*` — S1307, `until:` raises the mixture only: `until/list-time-and-until` and `composite/effect-raise` failed. Restored: pass
- P3-3 (2026-12-04): `TYP027 effectLost [action, type]` is given at the argument whose food the output names when the action's output declares effects on defined axes and no leaf of that food has any of those axes. An argument that already failed its requirement (`TYP006`) and a value that holds a leaf of an undefined type are left alone. The goldens number 988 passing, with the six of P3-4 still failing (`silent/lettuce-fry`, `composite/effect-lost-mixture`, `effect-partial`, `effect-none-declared`, `wash-tofu` and `effect-lost-forms`); `samples/` gave no new diagnostic.
- Existing goldens in P3-3: three inputs used a food without the axis that their action changes, which was not what they test, and now use one that has it (`input-changed`): `mix/explicit-combine` blends strawberries instead of milk, `record/cue-collision` simmers a curry roux instead of sugar until glossy, and `sched/objective-order` makes a carrot done instead of lettuce (its output does not change). `api/local-not-listed` lists `TYP027` (already listed for `registry-list`); `composite/empty-and-until`, added in P3-2, gives `TYP027` for the empty mixture and for `simmer([sugar, salt], until: ...)`, where it gave two `LIN005` and a `TYP023`.
- Choices in P3-3 that the spec leaves open (2026-12-04, to report to the user):
  - A call that gives `TYP027` gives a value in error, so nothing downstream reports on it again (`composite/effect-lost-forms`: `fry` of lettuce then `simmer` gives one `TYP027`, `drain` of the mixture no `TYP006`, and `wash` of the value in `repeat` no `LIN001`).
  - The `until:` of such a call is not read: no `TYP023`, `TYP022` or `SCH012` for it (`composite/empty-and-until`).
  - No `TYP027` after a `TYP006` on the same argument (`args/continues-after`).
  - A composite action is judged by the calls in its steps: `softCook(lettuce)` gives `TYP027` at the parameter inside the steps of `softCook`, and the call no longer gives `TYP019` (`effect-lost-forms`).
  - A variant is judged by the output of its action; a conversion (`-> CookedRice`) and the parts of a tuple output give no `TYP027`, since they put no effect on their input (`effect-lost-forms`).
  - An effect on an undefined axis is not counted, so the `NAM001` of the definition is the only diagnostic (`effect-lost-forms`: `-> x<nosuch: done>`).
  - A value that holds a leaf of an undefined type gives no `TYP027` (`composite/trait-as-type`, `silent/ingredient-type-kind`, `effect-lost-forms`).
  - An empty mixture loses every effect: `simmer([], 5 min)` gives `["simmer", "Mixture"]` (`composite/empty-and-until`).
  - Simmering sugar alone until glossy is now refused, since `Sugar` has no `doneness`; this may be a correct recipe that the language refuses (R2).
- Mutation check: `cgolden/silent/lettuce-fry`, `cgolden/composite/effect-lost-mixture`, `cgolden/composite/wash-tofu` — S1305, the type is kept without a diagnostic: all three failed. Also `cgolden/composite/effect-lost-forms` — S1305, the value is kept after `TYP027`: it failed, with `composite/empty-and-until`; an effect on an undefined axis is counted: it failed. Restored: pass
- Mutation check: `cgolden/composite/effect-partial` — S1306, given when any effect is lost: it failed, with 54 others; given when any leaf misses an effect: it failed, with 53 others. Restored: pass
- Mutation check: `cgolden/composite/effect-none-declared` — S1306, given for an action without effects: it failed, with 245 others. Restored: pass
- P3-4 (2026-12-04): `assemble` gathers the leaves and traits of its items in the order written, the same way as `combine`, so plating checks each leaf (`SAF001` per raw leaf). A conversion takes the allergens and `Hazard` of every food argument, and a converted food whose type has no `doneness` is raw when plated. The parts taken with `/` and `split` and a later use of the whole share one count per food; going past what is left is `LIN002 [name, asked, left]`. The goldens number 998, all passing (`composite/assembly-type`, `assembly-order`, `assembly-traits`, `convert-traits`, `convert-list`, `part-forms`, `silent/assemble-raw`, `convert-hazard`, `convert-allergen`, `part-over`); `samples/` gave no new diagnostic, and `debug ir` and `debug steps` of `samples/menuD` show `with Allergen(milk)` on the whipped cream and the leaves and traits of the assembly.
- Existing goldens in P3-4: `menus/assemble-order` shows the leaves and traits of the assembly (`composite-type`); `composite/traits`, added in P3-2, shows `with Allergen(milk)` on `WhippedCream`.
- Choices in P3-4 that the spec leaves open (2026-12-04, to report to the user):
  - An assembly carries the same traits as a mixture: `Hazard` and liquid when any item has them, allergens of all items, `RawEdible` when every item is. An assembly with milk on a `FlatPlate` is now `TYP014 vesselLiquid` (`composite/assembly-traits`). An action applied to an assembly reaches its leaves, so `fry(assemble { pork, rice })` passes where it was `TYP027`.
  - A conversion is `Hazard` when any food that went in is, read literally: cooked chicken ground into a `Paste` without `doneness` is `SAF001 ["Paste", "raw"]`, and so is raw `Buri` (which is `RawEdible`) ground into one; a result type that declares `RawEdible` lets both pass, and raw chicken with them (`composite/convert-traits`). `RawEdible` is not inherited. This may refuse a correct recipe (R2).
  - The second argument of that `SAF001` is the first value of the axis `doneness` (`raw`).
  - Only a converted food without `doneness` counts as raw: a bought `Hazard` food without the axis, or a sauce that contains egg, passes as before (`convert-traits`).
  - The traits come from every food argument, the items of a `[Food]` argument included; the amount is still the first food argument's (`convert-list`).
  - `/` after the whole was used is `LIN001 doubleUse`; a `/` that goes past what is left gives `LIN002` at the division and keeps its value, and the whole is then used up; a `split` after parts works on what is left and takes all of it when it fits; a use of the whole after the parts took everything is `LIN002` with `0 g` left, not `LIN001` (`composite/part-forms`).
- Gaps found in P3-4 and left as they were at `lr-start` (2026-12-04, to report to the user): a use of the whole through a bound list (`let xs = [rice / 2, rice]`, as `let xs = [rice, rice]`) gives no diagnostic; a user action with a `[Food]` parameter does not use its items, so they get `LIN005 unusedValue` (pinned in `convert-list`); `/` of a food of unknown amount gives a value in error without a diagnostic.
- Mutation check: `cgolden/composite/assembly-type`, `cgolden/composite/assembly-order`, `cgolden/silent/assemble-raw` — S1308, an assembly without leaves: all three failed; the leaves reordered: the first two failed. Restored: pass
- Mutation check: `cgolden/silent/assemble-raw` — S1309, the assembly not checked: it failed. Restored: pass
- Mutation check: `cgolden/composite/convert-state` — S1310, the input's state kept: it failed, with 18 others. Restored: pass
- Mutation check: `cgolden/silent/convert-allergen` — S1311, the conversion starts without allergens: it failed. Restored: pass
- Mutation check: `cgolden/silent/convert-hazard` — S1312, the conversion starts without `Hazard`: it failed. Restored: pass
- Mutation check: `cgolden/composite/convert-cooked` — S1312, every conversion is `Hazard`: it failed, with 18 others. Restored: pass
- Mutation check: `cgolden/silent/part-over` — S1313, two counts kept: it failed. Restored: pass
- Mutation check: `cgolden/composite/assembly-traits`, `cgolden/composite/convert-list` — S1308 and S1311, the assembly without liquid: `assembly-traits` failed; the items of a list argument not read: `convert-list` failed. Restored: pass
- P3-5 (2026-12-04): a result type is resolved as any other type reference, so an undefined name is `NAM001`; `make r` keeps the type that the body of `r` gives and carries the label `r` (the recipe that made the value), which a plated input shows as `dish=r` and the JSON as the key `dish` of that input. A declared result is checked at each `make` with that `make`'s arguments, and its shape (one value, a tuple of the same count, nothing) must match. `picks` name the label of a made alternative and the type of a bought one. The goldens number 1009, all passing; `tests/samples/check.py` passes all 238 expectations.
- Existing goldens and files in P3-5: the picks of `samples/T2`, `samples/menuD` and four goldens named the type that a recipe's name made, and now name the recipe (`input-changed` where the output changed; `api/ir-allergens-choices`, `menus/choose-breakdown`, `safety/allergen-bowl` and `allergen-in-portion` keep their outputs). Three goldens that named a new type as a result (`menus/output-type-explicit`, `output-contains`, `output-type-checked`) declare `Mixture` (`input-changed`, `output-contains` already listed as `composite-type`). The result-type section of `reference/language.md` says that the type is a defined name and that the check runs at each `make`, and its example declares `Mixture`. 22 outputs change: 16 show the body's type where a recipe's name was a type, `api/ir-allergens-choices` and `api/plate-notes` the same in JSON, `api/plate-notes`, `bundle/build-standalone` and `ir/waves-in-ir` the label of a plated dish (14 newly listed as `dish-label`; `composite/trait-as-type` and `leaf-without-axis-outputs` were added in P3-2). `samples/T2/family` loses its `SAF004`: the diner allergic to egg now gets `toriDon`, as the picks say, where the type match gave everyone `oyakodon`.
- Brought forward from P4-2 and P6-1 in P3-5 (2026-12-04), so that the prerequisite goals `G-API-SCHEMA` and `G-REND-TESTS` keep passing: `schemas/result.schema.json` lets a plated input carry a string `dish` (the version and the definitions of D185 stay for P4-2), and the recipe text names a plated dish by that label (`renderers/lib/recipe.mjs`; the rest of the renderer work stays for P6-1).
- Choices in P3-5 that the spec leaves open (2026-12-04, to report to the user):
  - `NAM001` of an undefined result type spans the whole reference, its arguments included, and no `TYP019` follows it.
  - A trait (`-> Meat`) and `Food<...>` are still accepted as a result type, which is wider than "an ingredient or an alias" of S1314; `composite/trait-as-type` and `leaf-without-axis-outputs` use them. Read literally, a trait would be `TYP029 declarationKind`.
  - The result of a recipe is its last food value or tuple; when that value was used up, the recipe makes nothing, so `make` of a recipe whose last step stores its value gives no value, and a recipe that plates its result in its own `serve` and declares a type is `TYP019 [r, ""]`. After a statement in error, "makes nothing" is not reported.
  - A `make` inside a recipe is checked too, and the same diagnostic at the same place with the same arguments is given once (`result/nested-make`); a `make` whose argument failed with `TYP006` is not checked.
  - A tuple of a different count is `TYP019` with the result as `(A, B)` (`result/tuple-count`).
  - The label is on the value made by `make` only: not on the values of a tuple that `make` returns, not on the implicit plate of an entry recipe; a recipe that returns a made dish as it is carries the outer recipe's label; the JSON key `dish` is on plated inputs only, not on the inputs of an action (`result/label-op-input`); a plate of a `choose` shows no label, since the chosen dish is not its input (as at `lr-start`).
  - `picks` match the label of an alternative when it has one, else its type (`samples/menuD` picks a bought `Naan`).
- Found in P3-5 and left as at `lr-start` (2026-12-04, to report to the user): an alias as a result type is `TYP019` even when the result matches it; the name of an enum, an action, a recipe or a unit as a result type is `TYP019`, not `NAM001`; a recipe that makes itself runs until `MAC001` (about 3 s on a small file), and the place of `MAC001` may differ from before.
- Mutation check: `cgolden/silent/result-typo` — S1314, a new name is made: it failed. Restored: pass
- Mutation check: `cgolden/result/no-dish-type` — S1315, the result is renamed: it failed, with `result/label-kept` and `menus/output-type-explicit`. Restored: pass
- Mutation check: `cgolden/result/label-ir`, `cgolden/result/label-json` — S1316, the label left out: both failed, with `result/label-kept`; left out of the text only, or of the JSON only: the golden of that form failed. Also `cgolden/result/label-op-input`, `cgolden/result/nested-make`, `cgolden/result/tuple-count` — S1316, S1317 and S1318, `dish` on the inputs of an action, a nested `make` not checked, the count of a tuple not compared: each failed only the golden added for it (each was unpinned before these goldens). Restored: pass
- Mutation check: `cgolden/result/label-kept` — S1389, the label dropped at the first action: it failed. Restored: pass
- Mutation check: `cgolden/result/checked-in-make` — S1317, the standalone evaluation checked only: it failed. Restored: pass
- Mutation check: `cgolden/result/shape`, `cgolden/silent/result-tuple` — S1318, the first value compared only: both failed, with `menus/output-type-checked`. Restored: pass
- P3-6 (2026-12-04): `scripts/check-ir-invariant.py` runs `check --format json --emit ir,signatures,definitions` on every golden and sample, with the `--entry`, `--options` and `--kitchen` (`-k`) of its arguments and, for a folder golden, the files that its `args` names. In a result without errors, an `op` needs at least as many inputs as its action has parameters of one food (`Food`, an ingredient, a trait or an alias; a `[Food]` parameter and an action without a signature, such as `split`, need none) and, when the action's output is one value, an output type; a tuple output (`fillet`) and no output (`store`) need no type; a plate needs an input. An entry that prints no JSON counts as a problem. With `--validate-only` it validates every result against the schema. It gives `ir-invariant: 1020 results, 0 problems` and `schema: 1020 results, 0 invalid`; its self-test has 19 cases, and breaking the checker in five ways (the plate check, the type exemption, traits as food, results with errors, `Food`) fails the self-test each time.
- Gate after Phase 3 (P3-6, 2026-12-04, `build/lr-gate-p3b.txt`, at `186a883`): of the 186 goals that pass at `lr-start`, 180 pass. Since the merge of the CI changes, the gate runs the goals of `ci/goals.txt` with `--local`. The six that do not pass: `G-PLAT-CI`, `G-PLAT-IOS`, `G-PLAT-ANDROID` and `G-REPO-TOOLS-CI` read a CI run of a pushed commit, and nothing has been pushed since `lr-start`; `G-DS-SITE` and `G-DS-CONCEPT-GOALS` as at the gate of Phase 1. The first run of the gate (`build/lr-gate-p3.txt`, at `a40786e`) also failed `G-RF-NAMES`, because the goldens added in Phases 2 and 3 had 109 one-letter bindings, now renamed (`258c90c`; only the names and the columns of the outputs changed), and `G-CORE-PROPS`, because the property `split_merge` moves the last recipe to a file of its own without importing recipes and `result/nested-make` ended with the recipe that makes another (`186a883` puts the made recipe last). Of the `G-LR-*` goals, these pass: `G-LR-ANNOTATIONS`, `G-LR-COVERAGE`, `G-LR-DECISIONS`, `G-LR-GOLDEN`, `G-LR-GOLDEN-ACCOUNTED`, `G-LR-GRAMMAR`, `G-LR-IR-INVARIANT`, `G-LR-LANG-ITEMS`, `G-LR-REMOVED`, `G-LR-SAMPLES-SCHEDULE`, `G-LR-SCOPE`, `G-LR-STD`, `G-LR-STD-SAME`. `G-SAMPLE-CHECK`, `G-CORE-PROPS`, `G-API-SCHEMA`, `G-REND-TESTS`, `G-DS-REFERENCE` and `G-REPO-NOREPLY` pass. The goldens number 1009.
- P4-1 (2026-12-04): the core reads two blocks only, the one that `--options` names and the block of the flags that the CLI appends; a field of the flags' block replaces the same field of the named block, and the old merge of every block is gone. A file passed by path must hold exactly one `options` block. The level is 1 with a named block, even an empty one, or with a flag among `-s`, `-c`, `-t`, `--cleanup` and `--prefer`. Only `servings` of the options sets a parameter: the `servings` of every recipe as before, and the `people` of the top-level menu (S1331). In a menu, a `make r` without `servings:` passes the menu's `people`; when that number does not fit the type of `r`'s `servings`, the diagnostic is at the recipe's name in that `make`. The severity lists apply in the order block, flags' block, flags of the text path, then annotations. A name in two of a block's lists gets `NAM014 ["Options", name]` at each later string and no list of that block applies to it; the flags and annotations still do. The goldens number 1023 at `9261e58`, all passing (`people/count-option`, `make-default`, `make-unfit`, `config/level`, `options-no-bind`, `options-recipe-people`, `severity-order`, `severity-conflict`, `severity-same-list`, `lists-json`, `silent/level-diners`, with `people/count-menu`, `count-recipe` and `make-explicit` passing since they were added; `config/severity-flag-json` was added after the mutation checks); `tests/cli/lr-config-flags.sh` and `lr-config-options.sh` pass. `api/ir-allergens-choices` has options with only `diners`, and its level becomes 1 (already listed as `dish-label`). `tests/samples/check.py` passes all 238 expectations, and `check`, `debug schedule` and the JSON of every `expect.yaml` run are as before.
- Choices in P4-1 that the spec leaves open (2026-12-04, to report to the user):
  - Read as text, the first `options` block is the named one and, when there are two or more, the last is the flags' block; a lone block named `cli` is read as the flags' block. "The last" keeps the unit test `api_options_merge` (two blocks, the second's `cooks` wins).
  - A file passed by path with two `options` blocks, or none, is refused with exit 2 and `cli: options not found in FILE`, as a kitchen file is (`cli/lr-config-options`).
  - `NAM014` is at the second string (and at the third, when a name is in all three lists); a name written twice in one list is no conflict (`config/severity-same-list`); the flags are not checked against each other (`--allow x --deny x`).
  - `--strict` alone is level 0. The three points left open by the brief stay as before: `N` of a menu without `people` (a plate is for one, a `make` uses the recipe's default), the per-serving amount of a recipe without a `servings` parameter (`TYP020`), and `strict` applied before the lists.
  - A recipe parameter named `people` keeps its default under options with `servings` (`config/options-recipe-people`). A `make` inside a recipe still takes the options' `servings`, or else the made recipe's default.
  - In JSON, the lists of the block and of the flags both apply (`config/lists-json`); at `lr-start` a flag's `deny` replaced the block's whole `deny`.
- Mutation check: `cli/lr-config-flags` — S1325, the block wins: it failed, with `cli/lr-config-options`; the block's `strict: off` wins over `--strict`: it failed. Restored: pass
- Mutation check: `cli/lr-config-options` — S1326, every block merged: it failed; a file without a block read: it failed. Restored: pass
- Mutation check: `cgolden/silent/level-diners`, `cgolden/config/level` — S1327, `servings` or `cooks` asked for: both failed, with `config/lists-json`, `api/ir-allergens-choices` and `cli/lr-config-flags`; a block that needs a field: the same; any flag a condition, flags alone a block, only `-s` and `-c` conditions: `cli/lr-config-flags` failed each time (the last only since `-t`, `--cleanup` and `--prefer` were added to it). Restored: pass
- Mutation check: `cgolden/config/options-no-bind` — S1328, every parameter of the same name bound: it failed. Restored: pass
- Mutation check: `cgolden/config/severity-order` — S1329, the block over the flags: it failed, with `cli/lr-config-flags`; the block over the flags' block: `config/severity-conflict` failed; the flags' block replacing the block's lists: `config/lists-json` failed; the block's lists after the flags in JSON: no committed test failed, so `config/severity-flag-json` was added (`7315071`), and it fails. Restored: pass
- Mutation check: `cgolden/config/severity-conflict` — S1330, `deny` wins: it failed; no diagnostic, the lists still applied, the diagnostic at the first string or at each string: it failed each time; a name twice in one list a conflict: `config/severity-same-list` failed. Restored: pass
- Mutation check: `cgolden/people/count-menu`, `cgolden/people/count-recipe`, `cgolden/people/count-option` — S1331, the options' list read: `count-option` failed, with `menus/plate-overrides-dish`, `vessels/count-exact` and `defs/meta-ignored-schedule`; the menu's `people` not read: `count-menu` failed; not replaced: `count-option` failed; the recipe's `servings` not read: `count-recipe` failed; the `people` of any dish replaced: `config/options-recipe-people` failed. Restored: pass
- Mutation check: `cgolden/people/make-default` — S1332, the recipe's default used: it failed, with `people/make-unfit`; the number not checked against the type: `people/make-unfit` failed. A `make` in a recipe given the number too, or a nested `make`, or made recipes not linked to the options: no test fails, as this behavior is left open. Restored: pass
- Mutation check: `cgolden/people/make-explicit` — S1333, compared with `N`: it failed; `N` replacing `k`: it failed. Restored: pass
- Mutation check over P4-1: the 15 goldens of P4-2, committed before the run, failed in every run as they do at `9261e58`; checking the flags against each other is not pinned, as it is not done.
- Found in P4-1 and left as at `lr-start` (2026-12-04, to report to the user): the order of opposite flags differs between text and JSON (`--deny x --allow x`: the later flag wins in text, `deny` in JSON); a block named `cli` together with flags is `NAM004`; with `--entry`, text checks every dish and JSON only the dishes the entry reaches; `make r(servings: 9)` for `servings: Count(1..4)` passes.
- P4-2 (2026-12-04): `choose` gives a choice value, the alternatives that are made with their numbers of diners. With `diners`, each diner's `picks` are matched against the names of the alternatives (`make r` is `r`, `buy X` is `X`, a local food its label or type) before any alternative is evaluated; a diner who matches none or more than one is `TYP031 pickUnmatched [diner number, alternatives…]` at the `choose` and is not counted, and an undefined name in `picks` is `NAM001` once, where the options are read. An alternative is then made for its diners, `servings:` that differs from them is `TYP030 peopleCount [assigned, k]` at `k`, a `buy` keeps its amount, and an alternative with no diner makes no node. The length of `diners` is compared with `N` after the dish's arguments are read, `TYP030 [length, N]` at the value of `diners`. A choice is plated by `plate perPerson` only (`TYP015 ["Food", "Choice"]` elsewhere); the plate shows it among its inputs as `choice { %2 dish=r: 1, %3: 2 }` in `debug ir` and `{"choice": <index into the dish's choices>}` in JSON. The result JSON says `"schemaVersion":2`, and `schemas/result.schema.json` fixes 2 and needs `node` and `part`, or `choice`, on an input of a plate. The goldens number 1064, all passing but the six of P4-3 committed before it; the schema check gives `schema: 1061 results, 0 invalid`. 38 JSON goldens change only in the version (`schema-version`, 25 newly listed; 9 were listed already and 4 were added by this plan) and `api/local-not-listed` lists the two codes (`registry-list`, as listed already). `tests/samples/check.py` follows a plated choice to its alternatives (`73683d2`). In `samples/T2` the plate now depends on both alternatives, so the main course is served at 4470 s instead of 4350 s and the schedule ends there; the expectations hold.
- `G-LR-SCHEMA` corrected (2026-12-04, `ddd154d`): its fourth command counted `"dish": {` and `"choice": {` over the whole schema, and the record schema has a key `dish` of its own, so the count was 3. It now reads the input of a plate in the schema and checks six inputs against it (`inputs: 6 checked, 0 wrong`), which also fails when the requirement of `node` and `part`, or `choice`, is dropped; validating the goldens could not catch that.
- Choices in P4-2 that the spec leaves open (2026-12-04, to report to the user):
  - `N` of an entry that states none (a menu without `people`, a recipe without `servings`) is the options' `servings` when given, else the length of `diners`, which sets the servings of a `make` and the number of vessels (`people/make-for-the-diners`, `vessels-for-the-diners`); without `diners` it stays as before.
  - Without `--entry`, each menu is compared with its own `N` and recipes are not compared; with `--entry`, only the entry, a recipe included (`people/recipe-entry`); one `TYP030` at the same place with the same arguments is given once (`people/count-once`); `diners: []` is not compared (`people/diners-empty`).
  - `Diner {}` with a `choose` is `TYP031` (`people/diner-without-picks`); a diner with an undefined name and one matching name is counted; after `TYP031` the diner is not counted and no `ASM001` follows.
  - `TYP030` of S1339 compares with the diners assigned, not with `N` (`people/servings-equal-to-people`), and the alternative is still made for the written number. Without `diners`, the even split still makes each `make` for the menu's `N` and lists an alternative with no share as `: 0` (`people/even-split-servings`).
  - The `choice` index counts the choices of one dish (`people/choice-index-per-dish`); `choices[].options[].node` is filled for a local alternative too (`people/local-alternative-json`); plating a choice uses its alternatives up, and plating it twice is one `LIN001` (`people/plated-twice`); after `TYP015` the alternatives are not reported as unused (`people/member-after-an-error`).
  - `TYP030` and `NAM001` in an options block are reported in the options file even when flags make the CLI pass the block as `<options>`; other diagnostics of the options stay at `<options>`.
- Mutation check: `cgolden/silent/people-mismatch`, `cgolden/people/diners-count`, `cgolden/people/diners-count-flag` — S1334, the comparison skipped: all three failed, with `count-once`, `options-servings` and `recipe-entry`; `-s` not compared, or the place in `<options>`: `diners-count-flag` failed; every dish compared: `choose-servings`, `servings-mismatch` and `samples/T2` failed; only the entry, only menus, an empty list compared, each menu reporting again, the options' `servings` not `N`, an unstated `N` of 1: the golden added for each failed. Restored: pass
- Mutation check: `cgolden/people/picks-make`, `cgolden/people/picks-buy` — S1336, an alternative named by its type: `make` or `buy` not named, so `picks-make`, `picks-buy` and others failed, with the samples; a local food not named: `local-alternative` failed. Restored: pass
- Mutation check: `cgolden/result/label-distinct` — S1319, picks matched by type, a made alternative named by its result type: it failed. Restored: pass
- Mutation check: `cgolden/menus/choose-default-even` — S1335, no `ASM001`: it failed, with `people/even-split-servings` and three goldens whose choices split evenly. Restored: pass
- Mutation check: `cgolden/silent/picks-unmatched`, `cgolden/people/picks-two`, `cgolden/silent/picks-undefined` — S1337, the first alternative counted: `picks-two` and `picks-unmatched` failed; an undefined name skipped, or `TYP031` added to `NAM001`: `picks-undefined` failed; no pick silent, an even split or `ASM001` after the error, the diner's number from 0, the diner's names for the alternatives', names defined only in the options' module: each failed. Restored: pass
- Mutation check: `cgolden/people/choose-servings` — S1338, the recipe's default: it failed; made for `N`: it failed, with `servings-mismatch`; the even split made for its share: `even-split-servings` failed. Restored: pass
- Mutation check: `cgolden/silent/servings-mismatch` — S1339, the written number taken: it failed; compared with `N`: `servings-equal-to-people` failed; the arguments swapped or the place of the whole argument: it failed. Restored: pass
- Mutation check: `cgolden/people/choose-zero` — S1340, made for zero servings: it failed; left out without `diners` too: `argcheck/item-lists` failed. Restored: pass
- Mutation check: `cgolden/people/choose-buy-amount` — S1390, the amount scaled by the diners: it failed, with `picks-buy` and `menus/choose-breakdown`. Restored: pass
- Mutation check: `cgolden/silent/choose-plate`, `cgolden/people/choice-json` — S1341, `unknown` returned: both failed, with twelve others; the members as plain inputs in the text or the JSON, the choice after the other inputs, the index from 1 or over all dishes, the members not used up, `choices[].options[].node` for new nodes only, alternatives with no diner listed: the goldens added for them failed; `let` rejecting a choice: 29 goldens and three sample runs failed; `plate shared` taking a choice, `Value` for `Choice`, the members reported unused after `TYP015`: `choice-use` or `member-after-an-error` failed. Restored: pass
- Mutation check: `cgolden/people/choice-use` — S1391, `unknown` returned: it failed, as in the run above; `plate shared` taking a choice: it failed. Restored: pass
- Mutation check: `G-LR-SCHEMA` — S1399, version 1 printed: 42 JSON goldens failed, `people/choice-json` among them. Restored: pass
- Mutation check: `G-LR-SCHEMA`, `cgolden/people/choice-json` — S1400, the key printed without its definition: with the definition of `choice`, or the requirement of `node` and `part`, or `choice`, dropped from a copy of the schema, the inputs check of `G-LR-SCHEMA` gave 1 and 2 wrong, where validating the goldens gave 0 invalid. Restored: pass
- Mutation check over P4-2: 54 changes in all, run at `5cb8176` in a separate worktree; every one failed a committed test but one, which checked a diner whose picks match nothing against the first alternative's allergens; `people/allergy-unmatched` was added for it (`d4990fb`) and fails. The six goldens of P4-3, committed before the run, failed in every run as they do at `b78bc8a`.
- P4-3 (2026-12-04): every plate that is evaluated checks each item that is not a choice against the `allergies` of the diners: an allergen that a diner lists is `SAF004 [allergen, item]` at the `plate` statement, once per plate, item and allergen; a choice is still checked per alternative at its `choose`. `Diner` has `picks` and `allergies` only: `avoids` is gone from `stdlib/prelude.ozen`, from the core and from the scheduler, so `avoids:` is `NAM013 ["Diner", "avoids"]`, and a record whose name is defined nowhere (`Person {}`) is `NAM001` at the name, after which its fields are not checked. An entry menu with no `serve` gives `ASM002 noPlating [name]` at its name, as a recipe does. A `plate` without `on`, none of whose items has a `@vessel`, is the new `KIT005 vesselMissing` at the statement, with or without a kitchen. S1342 already held after P4-1 and P4-2. The goldens number 1074, all passing. 21 existing outputs change: ten goldens whose `--entry` names a menu without `serve` gain `ASM002` (two in JSON); eight goldens of `record/` gain `KIT005` and nothing else, two of them going from `ok` to `error` (`record/plate-supplied`, `position-plate-coverage`); `silent/convert-allergen` gains the `SAF004` of the plated whipped cream; `api/local-not-listed` lists `KIT005`. Five are newly listed as `new-diagnostic`; `sched/person-attributes` used `avoids`, now gives its diner an allergy instead (`input-changed`), and its second cut moves from the second cook to the first, as with no attribute. `samples/` and `tests/samples/check.py` are unchanged.
- Mutation check: `cgolden/silent/vessels-with-diners`, `cgolden/people/plate-count` — S1342, fall back to 1: both failed, with `people/vessels-for-the-diners`. Restored: pass
- Mutation check: `cgolden/silent/allergy-plain`, `cgolden/silent/convert-allergen`, `cgolden/people/allergy-shared`, `cgolden/people/allergy-choice` — S1343, the alternatives of a `choose` only: `allergy-plain`, `convert-allergen`, `allergy-shared` and `allergy-made` failed; a choice reaching every diner: `allergy-choice`, `allergy-unmatched`, `result/label-distinct` and `samples/T2` failed; `perPerson` only, `shared` only, bought items only, the first or the last diner, the first item, the first allergen, the arguments swapped, the place of the item: the goldens of each case failed. Restored: pass
- Mutation check: `cgolden/people/diner-type` — S1344, `avoids` kept: it failed; `Person` accepted, or `NAM001` at the whole record: it failed, with `allergy-undefined-record-fields`; the fields checked after `NAM001`: `allergy-undefined-record-fields` failed; a record's name looked for only in the source of the value: no test failed, as the rule for a record of another type is left open. Restored: pass
- Mutation check: `cgolden/silent/menu-no-serve` — S1345, nothing said: it failed, with the ten goldens of a menu without `serve`; given without `--entry` or for a menu with a `serve`, at the whole menu, without the argument: many goldens failed each time. Restored: pass
- Mutation check: `cgolden/silent/plate-no-vessel`, `cgolden/people/plate-default-vessel` — S1346, plated without a vessel: `plate-no-vessel` and the eight goldens of `record/` failed; `KIT005` whenever `on` is missing: `plate-default-vessel` and two `vessels/missing-*` goldens failed; with a kitchen only, at the whole `serve`, after an error too, the first dish only, the alternatives not looked at, `perPerson` only, an empty plate silent, the recipe's own `@vessel` counted: the golden of each case failed. Restored: pass
- Mutation check over P4-3: 32 changes, run at `7553476` in a separate worktree; all but the one named under S1344 failed a committed test.
- Choices in P4-3 that the spec leaves open (2026-12-04, to report to the user):
  - The plate check covers every plate evaluated, a recipe's own `serve` included; a plate inside a recipe that a menu makes reports at that plate, once however often it is made. A choice on `plate shared` is `TYP015` only.
  - `KIT005` is not given when an item is in error, nor when any item, an alternative of a choice included, has a `@vessel` (`vessels/missing-plate-item-in-error`, `missing-vessel-of-the-second-dish`, `missing-vessel-of-an-alternative`); it is given for an empty plate and for `plate shared` (`missing-plate-empty`, `missing-shared-without-on`), and a recipe's own `@vessel` does not count for a plate in its own `serve`, which gets no vessel (`missing-own-vessel`). The vessel itself is still taken from the first item only, so `plate perPerson { bread, staple }` with `@vessel` on `staple` alone is neither `KIT005` nor given a vessel.
  - A `serve` is looked for directly in the menu's body (a `serve` inside `if` is `SYN016`).
  - `NAM001` of an undefined record in the options is at `<options>` when flags make the CLI pass the block that way, as `NAM013` is; `TYP030` of P4-2 is reported in the options file.
- Found in P4-3 and left open (2026-12-04, to report to the user): a record of another defined type in `diners` (`Guest { allergies: [wheat] }`) passes silently and counts as a diner; a rule for it would be new, since other places (`tools: [Pot { … }]`) rightly write a name other than the field's type. `tools/std-from-vocab/convert.py` still writes `avoids` into the `Diner` it generates; the converter is outside the scope of §4.17 and was left.
- Mutation check: `G-LR-SAMPLES` — S1368, the `choices` line of `T2` deleted: it failed (`expectations dropped and not listed: got '1'`). Restored: pass
- P4-4 (2026-12-04): the choices of `samples/T2` and `samples/menuD` lost their `servings:`. In `T2` the written numbers equalled the diners, and nothing changes; in `menuD`, `make cookedRice(servings: 4)` had two diners and was `TYP030`, and the rice is now made for two. No line of an `expect.yaml` changed or was dropped since `lr-start`, so `tests/lr/changed-expect.txt` stays empty; `G-LR-SAMPLES`, `G-LR-SAMPLES-SCHEDULE` and `G-FB-SAMPLE-OYAKODON` pass.
- Gate after Phase 4 (P4-5, 2026-12-04, `build/lr-gate-p4.txt`, at `f932cd2`): of the 186 goals that pass at `lr-start`, 179 passed in the run and 180 pass now. `G-RC-ORIGINS` failed because the self-test of `scripts/check-record-origins.py` built a result of schema version 1, which the schema rejects since P4-2; the test now builds version 2 (`scripts/test-check-record-origins.sh`), and the goal passes. The six that do not pass are those of the gate after Phase 3. Of the `G-LR-*` goals, these pass: `G-LR-ANNOTATIONS`, `G-LR-COVERAGE`, `G-LR-DECISIONS`, `G-LR-GOLDEN`, `G-LR-GOLDEN-ACCOUNTED`, `G-LR-GRAMMAR`, `G-LR-IR-INVARIANT`, `G-LR-LANG-ITEMS`, `G-LR-REMOVED`, `G-LR-SAMPLES`, `G-LR-SAMPLES-SCHEDULE`, `G-LR-SCHEMA`, `G-LR-SCOPE`, `G-LR-STD`, `G-LR-STD-SAME`; `G-LR-DIAG` waits for `ASM009` (P5-1). The goldens number 1074.
- The scope (2026-12-04): another session changed the CI and the goals that run in it, on `origin/main` (`a9b997e..06f0b44`), and `main` merged it at `5b76bb3`, as at `c4f3ac8`. The merge brings seven files that §4.17 did not name into `lr-start..HEAD`: `.github/workflows/ci.yml`, `ci/goals.txt`, `ci/jobs.txt`, `toolchain.txt`, `CONTRIBUTING.md`, `renderers/tools/browser-test.sh` and `bindings/wasm/worker-test.sh`. §4.17 gains a row for them and `scripts/lr-scope.txt` seven lines; this plan's own commits do not touch them. From the merge on, the goals listed in `ci/goals.txt` read the CI run of `HEAD` unless `--local` is given, and `G-REPO-SELFTESTS` runs the self-tests tagged with a CI job only in that job.
- The scope (2026-12-04, after P7-1): another session added the lint goals (`scripts/lint.txt`) and the pre-commit hook, and retired the goals of finished plans that this plan does not name, on `main` (`d501976..8485dd5`). Of the files those commits change, only `.githooks/pre-commit` was in no row of §4.17; §4.17 gains a row for it and `scripts/lr-scope.txt` one line (46 lines).
- `G-LR-SILENT` corrected (2026-12-04, `1c30b46`): the table of §4.18 has 80 rows, 75 with a golden and 5 with a CLI test (`options-two-blocks`, `strict-flag`, `text-json`, `emit-vessels`, `flag-hides`); the expected line said 74 goldens and 6 CLI tests. The expected line now says 75 and 5, in §5.2 and in `scripts/goals.sh`; no row changed.
- P5-3, the two checks (2026-12-04, `9217595`, `3653a82`): `scripts/check-silent-cases.py` reads the third column as codes, a code with its severity (`ASM009` (info)), texts, a text on a line with a word (`choice` on the plate line) or a CLI test, and a code counts only as the code of a diagnostic line (or the `code` of a JSON diagnostic), not as an argument. `scripts/check-format-same.py` runs each golden and each sample run as `check` with text, JSON and SARIF and compares code, span and arguments as a multiset; a golden whose command is not `check` keeps the flags that choose what is checked (`--entry`, `--kitchen`, `-k`, `--options`, `--record`, the level lists, `-s`, `--strict`); `--fail-alloc-at` is dropped, as the number of allocations differs between the formats. For each entry of a sample, `bundle` and `check --entry` must agree on the exit status and, when they fail, on the diagnostics; a passing `bundle` prints the bundle, not the diagnostics. At `3653a82` the check gives `formats: 1140 inputs, 30 differ`: 15 in the options' file name, 6 with `--entry` or `bundle`, and 9 where JSON and SARIF give the diagnostics of the schedule stage with a kitchen and text does not (`actions/uses-capability` is `result ok` as text and one error as JSON); the 9 went to P5-2 with the others (S1356).
- Mutation check: `G-LR-SILENT` — S1379, a golden of §4.18 deleted (`silent/plate-word.out`): it failed (`1 missing`); its `TYP013` line deleted: it failed (`1 goldens without the codes or texts of their row`). Restored: pass
- P5-1 (2026-12-04, `b5a50fb`): `if` takes a condition that evaluates to a Bool and `repeat` a count that evaluates to a whole number of 0 or more; anything else is `TYP015` (`["Bool", …]`, `["Count", …]`, `"Value"` for a closed expression whose value is not known), and a condition or count that reads an unknown `servings` is `TYP020` at that expression. The untaken branch, a body run zero times and a branch left undecided are checked without being evaluated: undefined names, the number and names of arguments, sorts, the dimension of quantity literals and units (`NAM011`); ranges and states are not. A statement that reads `kitchen.a.b` or `kitchen.has(X)` without a kitchen is not evaluated: each read is `SCH002` as before, and with `--entry` the statement is `ASM009 notEvaluated` with the source of its first read; its ingredients count as used, so no `LIN005` (S1359). With a kitchen, a missing entry or an unwritten field without a default is `NAM021`. The new goldens: 15 drafted ones (`bf0a4cf`), two passing ones (`667972a`), 20 pinned from the implementer's probes (`abcacaa`) and four passing ones (`3f32a24`, listed at `b8c62b9`); the one changed output is the list of `api/local-not-listed`, which gains `ASM009` (registry-list, already listed).
- Choices in P5-1 that the spec leaves open (2026-12-04, to report to the user):
  - A later statement that only uses the value of a skipped statement is skipped too, silently, and its names are marked in turn; a later statement that reads the kitchen itself has its own `ASM009` (`control/skip-later-statements`, `skip-chain`). Without `--entry`, nothing is evaluated either, and only `SCH002` is given (`control/skip-without-entry`).
  - After a skipped statement, the dish's result is unknown: the last result is not reported as unused or undercooked and the output is not checked (`control/skip-last-result`). A `make` of a recipe that skips returns a skipped value (`control/skip-made-result`, `skip-nested-make`, `skip-made-tuple`, `skip-make-after`).
  - `repeat nope` is `NAM001` alone; `repeat wash` and `repeat high == low` are `TYP015`; `repeat 3 pcs` is accepted, as a count; a written kitchen field that is not a quantity (`capacity: [unstated]`) gives no `NAM021`, since the kitchen reports it (`control/repeat-pieces`, `kitchen-written-field`).
  - An ingredient used only in an untaken branch is still `LIN005`, as before; the defaults and annotations inside an untaken branch are not checked again, since the definition and the annotation checks already do (`control/untaken-default-argument`, `untaken-annotation`).
- Found in P5-1 and left open (2026-12-04, to report to the user): an argument or a `let` that reads an unknown `servings` passes silently (`wash(rice / servings)`), and `-s` then removes a `LIN005`, as at `lr-start`; `kitchen.pan` without a field, `kitchen.a.b.c` and kitchen paths inside an untaken branch are not taken as kitchen reads; the diagnostics that depend on the state after a skipped statement may change kind or arguments when a kitchen is added (`LIN001` to `LIN003` in the fuzzer), since a skipped statement uses up nothing; the diagnostics inside a `repeat` body are repeated for each run, which S1393 covers in P5-2.
- Found after P5-1 (2026-12-04): `G-LR-IR-INVARIANT` fails on `control/skip-make-after`, where `let y = wash(rice / r)` after a skipped `make` leaves an op without an input in the IR and `rice` is `LIN005`. It went to P5-2 with the others.
- Mutation check: `cgolden/control/if-else`, `cgolden/control/repeat-count` — S1241, `else if` rejected: `if-else` and `decl/recipe` failed, with four pinned goldens; `else if` without an `else`: `if-else` failed. Restored: pass
- Mutation check: `cgolden/silent/if-enum`, `cgolden/eval/runtime-value-in-if` — S1347, both branches dropped: both failed, with `if-definition`, `repeat-count`, `repeat-pieces` and `condition-on-an-error`; an enum value, a comparison of values or a definition silent, a range silent, the first branch taken after the error, the place of the `if`: the golden of each case failed. Restored: pass
- Mutation check: `cgolden/silent/repeat-no-kitchen`, `cgolden/control/if-no-kitchen`, `cgolden/control/argument-no-kitchen` — S1348, skipped without a diagnostic: all three failed, with six pinned `skip-*` and `kitchen-*` goldens; evaluated as before, `kitchen.has` not a read, the place at the read or the condition, the argument `kitchen` or the statement, `SCH002` dropped: each failed. Restored: pass
- Mutation check: `cgolden/kitchen/capacity-compile-time`, `cgolden/kitchen/kitchen-has-branch` — S1348, `ASM009` with a kitchen: both failed, with `control/kitchen-no-entry`, `ir/kitchen-dependent-info`, `quantity/count-kitchen` and three more. Restored: pass
- Mutation check: `cgolden/silent/if-unknown` — S1349, both branches dropped: it failed, with `control/repeat-unknown`, `servings-unknown-condition` and `skip-last-result`; `LIN005` for the ingredients of the skipped branches: it failed, with four more. Restored: pass
- Mutation check: `cgolden/control/untaken-arity`, `cgolden/control/untaken-argument-name`, `cgolden/control/untaken-sort`, `cgolden/control/untaken-dimension`, `cgolden/control/repeat-zero-body`, `cgolden/control/untaken-undefined` — S1350, the taken branch only checked: the first four failed, with `untaken-checks` and `untaken-refused`; the body of a zero count not checked: `repeat-zero-body` failed; names, sorts, units, dimensions, missing arguments, builtins or `make` not checked, the `else` branch or an undecided branch not checked, the branch's names left bound: the golden of each case failed. `untaken-undefined` passes before P5-1 and no change breaks it, since undefined names were checked in untaken branches already. Restored: pass
- Mutation check: `cgolden/control/repeat-count` — S1351, the body skipped: it failed, with `eval/fuel-short`, `linear/unused-repeat` and five more; a time counted, a fraction rounded, a negative count taken as zero, one run less, pieces refused: each failed. Restored: pass
- Mutation check: `cgolden/silent/repeat-kitchen-typo`, `cgolden/control/kitchen-no-entry` — S1352, unknown returned: both failed, with `kitchen-unwritten-field`; a missing entry or field silent, the place or the arguments of `NAM021`, `repeat` run after the error, `NAM021` without a kitchen too: each failed. Restored: pass
- Mutation check over P5-1: 94 changes, run at `421d3e0` in a separate worktree; all but one failed a committed test (the six goldens of P5-2, committed before the run, failed in every run as at `b5a50fb`). The one is a `make`'s skip told apart from the entry's own, which gives the same output until P5-2 reports the diagnostics of a made recipe.
- P5-2 (2026-12-04, `d627ce5`): the definitions of every module of the entry's package are checked before any dish is evaluated, whatever the entry. With an entry, the entry and the recipes it reaches through `make` are evaluated, in every format; a recipe whose parameters all have defaults is evaluated alone too, and one with a parameter without a default only through `make`. Without an entry, every recipe and menu is evaluated. A diagnostic inside a made recipe carries the `make` as its trail (text `via`, JSON `related` of kind `via`, SARIF `relatedLocations`), and the `ASM002`, `ASM003` and `ASM005` that speak of an entry are not given there. A diagnostic with the same code, place, arguments and trail is given once, and a recipe's own diagnostic is given once without a trail. Text checks the schedule stage when JSON does, a block named by `--options` or `--kitchen` is reported in its own file and JSON no longer lists `<options>` or `<kitchen>`, the level flags apply in order in every format, `bundle` reports what `check --entry` reports, and an unpicked alternative is checked like an untaken branch, without IR nodes. It also fixes what P5-1 left in `control/skip-make-after`: a `make` without a result used as a value is `TYP015 […, "Nothing"]`, and no op without an input is left in the IR. The implementer stopped at its usage limit after its own mutation runs and before its report; the results here were read from the tree and its notes, and checked again. Changed outputs: 26 goldens (the JSON `files` of 13, the entry's dishes only, trails, a diagnostic of a `repeat` body once), each path already listed in `tests/lr/changed-outputs.txt` for an earlier phase. Sample `T1` gives `TYP002 densityMissing ["Miso"]` inside `make araNi`, hidden before; its miso is now given by mass (`69acb2b`, 0.5 tbsp as 9 g), and the schedules of the samples are unchanged (`G-LR-SAMPLES-SCHEDULE`). `samples/menuD` checks in 5 ms, as before. The new goldens: 15 pinned from the implementer's probes (`b7fb10c`, and `cbd693b` listed at `45602c3`) and `control/untaken-buy` (`82e3538`, listed at `a3f6e2c`).
- Choices in P5-2 that the spec leaves open (2026-12-04, to report to the user):
  - Without an entry, a recipe with a parameter without a default is evaluated alone too, with what it lacks unknown (`TYP020` for `servings`), and its own lints are given there without a trail (`stages/made-lints-no-entry`); with an entry, its lints are given through each `make`, once per trail (`stages/made-lints-every-make`).
  - A fix is not offered for a diagnostic inside a made recipe (`stages/make-fix`).
  - A named options block beside flags keeps its diagnostics in its own file; a diagnostic of a flag stays at `<options>` (`config/typed-options-cooks-zero`).
  - The later of two opposite level flags wins in text and JSON alike (`config/level-flag-order-*`), which settles the difference found in P4-1.
- Found in P5-2 and left open (2026-12-04, to report to the user): without an entry, `LIN003` of a recipe whose fish is a parameter gives an empty amount (`args=["head", ""]`), as at `lr-start`; a bought food in an untaken branch is unknown, so using it where a time is expected passes (`fry(pork, extra)`).
- P5-3 done (2026-12-04): `G-LR-FORMATS` gives `formats: 1179 inputs, 0 differ` at `63002f1`, after `scripts/check-format-same.py` learned the value of `-c`, `--serve-at` and the other valued flags of a golden's command and kept the options flags of a `debug` golden; before, `-c 0` took the file name as its value and the run was not read. `G-LR-SILENT`, `G-LR-REMOVED`, `G-LR-IR-INVARIANT` and `G-LR-SELFTESTS` pass.
- Mutation check: `cgolden/stages/definitions-first` — S1353, the definitions checked only when a dish reaches them: it failed, with `control/kitchen-written-field`; only without an entry: `control/untaken-annotation` failed. Restored: pass
- Mutation check: `cli/lr-formats-same`, `cgolden/stages/entry-only` — S1354, every dish evaluated as text: both failed, with nine goldens and twelve inputs of `G-LR-FORMATS`; every dish with an entry, the reached recipes not alone, a recipe without defaults alone too: each failed. Restored: pass
- Mutation check: `cgolden/stages/no-entry-all` — S1355, the first dish only: it failed, with 85 more goldens and `cli/lr-formats-same`. Restored: pass
- Mutation check: `G-LR-FORMATS`, `cli/lr-formats-same` — S1356, the two paths kept (text without the schedule stage): `G-LR-FORMATS` failed with five inputs; the schedule stage for `--emit schedule` only: it failed with one input; a block named by a flag kept as a separate source: eleven goldens and `cli/lr-formats-same` failed. Restored: pass
- Mutation check: `cli/lr-emits-same` — S1357, vessels allocated only with the IR: it failed (`KIT003 vesselShortage` only with `--emit ir`). Restored: pass
- Mutation check: `cgolden/silent/make-inner`, `cgolden/stages/make-trail-json` — S1358, `quiet` kept: both failed, with `make-trail-sarif` and twelve more; no trail, the trail from the recipe, the outer trail dropped, the steps of a made recipe printed, `ASM009` of the entry's dish only, a fix inside `make`, the lints of a made-only recipe dropped or given once: each failed. Restored: pass
- Mutation check: `cli/lr-config-flags`, `cgolden/silent/vessels-with-diners`, `G-CORE-PROPS` — S1359, a flag replacing the block's type: `cli/lr-config-flags` (`flag-hides`) failed, with `config/typed-options-*`; unpicked alternatives not checked: `people/unpicked-checked-options` failed and `G-CORE-PROPS` gave 4 decreases; the block not checked beside flags, the flags not checked, a flag's value read in the block's file, an untaken `buy` evaluated (`control/untaken-buy`): each failed. Four changes found no input that tells them apart: diners read from the flags' block (the CLI has no flag for diners), the place, the level lists and the module of the flags' block beside a named block. Restored: pass
- Mutation check: `cgolden/stages/make-entry-only` — S1392, every diagnostic of the made recipe given: it failed, with `linear/unused-in-make-alone`, two `menus/choose-*` goldens and `modules/qualified-make`. Restored: pass
- Mutation check: `cgolden/stages/make-once` — S1393, once per `make`: it failed, with eleven more; every time, a trail kept over the plain one, the arguments or the code not compared, one for all trails, the outer trail not compared: each failed. The start or the end of a place not compared: no input found with two diagnostics of the same code, file and arguments that differ only there. Restored: pass
- Mutation check: `cli/lr-formats-same`, `G-LR-FORMATS` — S1394, the bundle evaluating every dish: `cli/lr-formats-same` failed (`bundle dinner: status`) and `G-LR-FORMATS` gave two inputs. Restored: pass
- Mutation check over P5-2: 57 changes from the implementer, run at `69acb2b` and again at `63002f1` in a separate worktree. 48 failed a committed test; one more fails `control/untaken-buy`, added for it. Of the other eight, one patch no longer applies to the committed code (a skipped `make` giving nothing), one gives the lints of a made-only recipe without an entry through the `make` too, where they are merged into the recipe's own, and six are named above under S1359 and S1393. In the first run, every change also counted one difference of `G-LR-FORMATS`, from the flag `-c` the check did not read; those were run again after `63002f1`.
- Gate after Phase 5 (P5-4, 2026-12-04, `build/lr-gate-p5.txt`, at `41b0ba0`): 200 goals pass and 16 do not. Of the 186 goals that pass at `lr-start`, 180 pass; the six that do not are those of the gate after Phase 3. The ten `G-LR-*` goals that do not pass wait for later tasks (`G-LR-REND` for P6-1, `G-LR-DOCS`, `G-LR-FIELDS` and `G-LR-NO-OLD-FORMS` for P6-2 and P6-3, `G-LR-REPLACED` for P7-1, `G-LR-VERSION` for P7-2, `G-LR-AUDIT`, `G-LR-PLAN-NAMES` and `G-LR-PLAN-TESTS` for P7-3), except `G-LR-RANGES`, which fails only on `G-PLAN-TESTS-EXIST`: that goal reads the CI run of `HEAD`, and with `--local` it lists the unit tests with `ctest`, which this machine cannot build (no `cmake`); its eight missing names are all `cunit/*`. `G-LR-GOLDEN`, `G-LR-CLI` and `G-LR-DIAG` pass. The first run (at `99d0309`) also failed `G-RF-NAMES` and `G-RF-NO-EMPTY-PARENS`, because the 29 goldens pinned from the probes of P5-1 and P5-2 had one-letter names and a `make sub()`; they are renamed (`3e5d4e5`), and each keeps its codes, result and exit status, and fails or passes as before at `b8c62b9`, at `461a2cb` and on the eight mutants of P5-2. It failed `G-CORE-PROPS` too: `split_merge` moved `main` of `stages/make-no-result-food` into a file of its own, where the recipe `plain` it makes was not imported (`NAM001`); the property now imports the other recipes as well (`41b0ba0`), and gives 0 differences at `b8c62b9`, at `461a2cb` and at `HEAD`. The goldens number 1140, all passing.
- P6-1 (2026-12-04, `da4b17e`): a plate names each alternative of a choice where the choice stands among its items, in the recipe text, the schedule text and the HTML: a made alternative by its dish label (`dish-plain-rice`), a bought one as the food, and the alternatives joined by the new phrase `list-or` (`ごはんかナン、レタスを盛り付ける`, `Plate steamed rice or naan, lettuce`). Before, the choice was dropped and only `レタスを盛り付ける` was left. The tests were drafted by an agent before the implementation: `rtest/lr-choice-text` (`17db689`, failing) and `rtest/lr-diag-text` and `rtest/lr-dish-label-text` (`e74d8c3`, listed at `f59d13e`), which already passed, since the phrases came with each diagnostic and the plate reads the dish label since P3-5. `lr-diag-text` also checks that its eleven codes and names are those of `ozen debug definitions`. The renderer tests number 88, all passing; no expected text under `renderers/test/expected/` changed.
- Choices in P6-1 that the spec leaves open (2026-12-04, to report to the user):
  - The text of a plated choice gives no number of diners per alternative, and puts each alternative on the same line as the other items, in the order of the plate's inputs.
  - A made alternative is named by its dish label only when the label has a `dish-` phrase; otherwise by its food, as `platedName` does for any plated dish. A bought alternative is always named by its food, even if a dish of the same name has a phrase.
  - `lr-diag-text` and `lr-dish-label-text` compare whole sentences, which is stricter than §8 asks (the wording is read by a person); a change of wording changes the expected text too.
- Found in P6-1 and left open (2026-12-04, to report to the user): the steps of an alternative are not reached from the plate in `steps()` (its `users` and waves follow `node` inputs only), so in a menu with more than one wave the section that holds the steps of an alternative was not checked.
- Mutation check: `rtest/lr-choice-text` — S1341, the choice dropped (the code before P6-1): its eight tests failed; the first or the second alternative only: four failed; the choices not passed to the schedule, to the recipe text or to the HTML: the tests of that text failed; a made alternative named by its food: four failed; `list-or` missing in `ja` or `en`: the tests of that language failed; the alternatives joined by `list-join`: four failed, by the test added for it (`0444e58`) after the drafted tests let it pass, with the HTML case. Restored: pass
- Mutation check: `rtest/lr-dish-label-text` — S1316, the type name read instead of the dish label: both tests failed. Restored: pass
- Mutation check: `rtest/lr-diag-text`, `G-STD-PHRASES` — S1363, one phrase of the eleven left out: each of the 22 removals, in `ja` or `en`, failed the test of its language. Restored: pass
- `G-LR-NO-OLD-FORMS` corrected (2026-12-04): its pattern `Person \{` matched every `plate perPerson {`, which P4-3 brought into 15 goldens, and `Person {}` stands on purpose in `people/diner-type` and `people/allergy-undefined-record-fields`, which check that `Person` is not defined (S1344). The pattern now asks for `Person` as a whole word, and those two goldens are left out, in §5.1, §5.2 and `scripts/goals.sh`; the other patterns are unchanged. The goal then counts the 4 lines of `docs/concept.md` that P6-3 rewrites. With `Person {` written in a copy of `README.md`, or `kitchen home : Options` in a copy of `cli/README.md`, it counts 1 more.
- P6-2 (2026-12-04, `be6d45f`): `reference/language.md` was rewritten by an agent and read again here. It gains sections on options and diners, on defining actions, on the definitions (each declaration with its fields, `meta { }`) and on the removed syntax (the 14 rows of S1237 with what to write instead, and an old file that gives two `SYN018` in one run), and its examples go from 8 to 19, each run by `G-DS-REFERENCE` (`readme: 19 examples, 0 mismatches`). `reference/ai-guide.md` is generated again; `reference/std.md` and `reference/diagnostics.md` did not change. `G-LR-FIELDS`, `G-DS-REFERENCE`, `G-DS-REFGEN` and `G-RC-SYNTAX-LIST` pass, and the checks of `G-LR-DOCS` on the reference pass.
- `G-LR-DOCS` corrected (2026-12-04, `42aca25`): the check of the removed-syntax section took the words of the table with `tr -d ' \`'`, which also removed the spaces inside a word, so it looked for `beforeanyuse`, `usesfor`, `stepsinvariant` and `kitchen:Options`. It now removes the backticks and the spaces around the word only, in §5.2 and in `scripts/goals.sh`.
- Choices in P6-2 that the spec leaves open (2026-12-04, to report to the user):
  - Two rows of the removed-syntax table are described in words (`a kitchen declared with the type Options`, `a uses line that ends with for 2 min`), so that `G-LR-NO-OLD-FORMS` finds no old form in the reference.
  - The core does not read `structural`; the reference describes it from its use in `std` (an ingredient that only holds others, an action that only regroups values). `abstract` is described as a kind that only groups others and is not listed as equipment, from `core/src/defs.c`.
  - The dish label is shown with `debug ir` (`dish=soup`), since the recipe text names a dish without a `dish-` phrase by its food.
- Mutation check: `G-LR-DOCS` — S1237, the row of `before any use` left out of the reference: `removed words missing in the reference` gave 1 (with the old extraction, the check could not tell). Restored: pass
- Mutation check: `G-LR-DOCS` — S1370, `options` left out of the reference: `reference has 'options '` gave 0, and `G-DS-REFGEN` and `G-DS-REFERENCE` failed inside it. Restored: pass
- Mutation check: `G-LR-DOCS` (`G-DS-REFGEN`) — S1371, `reference/ai-guide.md` not generated again: `refgen: 3 files, 1 differ`. Restored: pass
- Found in P6-2 and left open (2026-12-04, to report to the user): `deny: [unusedValue]`, a name without quotes in `allow`, `warn` or `deny` of an options block, is `NAM017 unknownDiagnostic` at `1:1-1:1` with an empty argument, and the level is not applied. `kitchen today : Options { deny: [unusedValue] }` gives the same at `lr-start`. The reference writes the names in quotes, as the goldens do.
- P6-3 (2026-12-04, `b95f965`): `docs/concept.md`, `cli/README.md` and `stdlib/README.md` were rewritten by an agent and read again here. The concept's §4, §5 and §6 say what holds after this plan (composites and effects, `Food<...>` and `takes`, the data flow in place of `parallel`, `kind` and `hands` in place of `resource`, actions with `steps` and `if`/`repeat` in place of macros, `options` and `diners`, dish labels, the definition stage), and §4 ends with `### 4.8 Removed in 0.3`, which lists the 14 constructs with their replacements; its top-level sections are unchanged. `cli/README.md` lists `ozen debug fields`, `ozen debug std-check` and `ozen debug annotations`, and shows an `options` block with `--options`; `stdlib/README.md` names `Diner` and `ozen debug std-check`. `README.md` and `site/index.html` needed no change. `G-LR-DOCS`, `G-LR-NO-OLD-FORMS`, `G-RD-EXAMPLE`, `G-RD-DOC-EXAMPLES`, `G-RD-DOC-CONTENT`, `G-RD-FACTS`, `G-DS-CONCEPT16`, `G-DS-CONCEPT-GOALS` and `G-RC-DOCS` pass; `G-DS-SITE` fails only on the run of the Pages workflow, which waits for a push.
- `G-LR-DOCS` corrected again (2026-12-04, `1089a24`): its pattern `\$[a-z]` for a splice also matched the Fluent placeables of the concept's phrase examples (`{ $x }`), which are not Ozen. The agent had replaced those examples by prose and a table; they are restored, and the pattern now counts `$x` only after a character other than `{` and a space, or after `(`, `,` or `=` and spaces, in §5.2 and `scripts/goals.sh`.
- Choices in P6-3 that the spec leaves open (2026-12-04, to report to the user):
  - The pattern of `G-LR-DOCS` also matches prose such as `for use in CI`; those sentences were reworded. In §4.8, `uses hands for 2 min` and `kitchen k : Options` are described in words, as in the reference.
  - The sketch `Container<capacity >= volume(x) * 1.2>` is gone, since `uses K<...>` takes only a mode and `heated` (S1388); the concept keeps the idea as not in the language yet.
  - The `options` block of `cli/README.md` is shown as a file, not as a run, because `G-RD-DOC-EXAMPLES` fixes the number of runs of that README and their output; `check` and `debug schedule` with `--options options.ozen` give no error on it.
  - The history in the concept's §9 and §13 still names `for` and `quote`, as history.
- Mutation check: `G-LR-DOCS` — S1372, a `parallel` block written in §4.2 of the concept: `removed constructs in the concept` gave 2. Restored: pass
- Mutation check: `G-LR-NO-OLD-FORMS` — S1373, `kitchen today : Options` left in an `ozen` block of `cli/README.md`: `old forms` gave 1; `G-RD-DOC-EXAMPLES` passed, as the block is not run. Restored: pass
- Mutation check: `G-LR-DOCS` — S1398, `debug fields` left out of `cli/README.md`: `cli README has 'debug fields'` gave 0. Restored: pass
- P7-1 (2026-12-04): `scripts/migrate-0.3.py` is deleted (`b15f63d`), and the table of replaced items is above (`a49adb6`). `G-LR-SCOPE` passes: every file changed since `lr-start` is in `scripts/lr-scope.txt` (45 lines, 0 outside §4.17).
- P7-2 (2026-12-04): `scripts/bump-version.sh 0.3.0` set `VERSION`, `stdlib/package.ozen` and the `std:` line of `cli/README.md`; `ozen --version` prints `ozen 0.3.0`, and the goldens (1140), `G-SAMPLE-CHECK`, `G-RD-DOC-EXAMPLES` and `G-LR-STD-SAME` pass. Publishing the release is asked separately (D190).
- Mutation check: `G-PLAT-CI` — S1381, a table iterated in address order: not pushed as a mutant; as for S344 of the roadmap, the judgment was checked on its input instead. A run whose `fuzz` job ends in `failure`, as a job whose golden outputs differ on its platform would, gives the difference `fuzz failure` against `ci/jobs.txt`, and the goal fails. Restored: pass
- Mutation check: `G-LR-VERSION` — S1376, `stdlib/package.ozen` left at `0.2.0`: `G-REPO-VERSION` failed inside it; `VERSION` left at `0.2.0`: both checks failed. Restored: pass
- Mutation checks of the gate goals (P7-3, 2026-12-04): the rows of §5.3 whose goal runs at every gate had no line of their own; these were run at `b15f63d` in a separate worktree, with `--local`.
- Mutation check: `G-CORE-GOLDEN` (`cgolden/actions/extend-order`) — S1242, `extend` not parsed (`core/src/parse.c`): `actions/extend-order` failed; `decl/local`, `modules/import-forms` and `actions/composite-expand` have no `extend` and passed. Restored: pass
- Mutation check: `G-LR-DIAG` — S1360, a line added before `REC007`: `G-CORE-DIAG-REGISTRY` and `G-STD-PHRASES` failed inside it. Restored: pass
- Mutation check: `G-LR-DIAG` — S1361, the retired line of `LIN004` deleted: `deleted lines` gave 1, and `G-CORE-DIAG-REGISTRY` failed. Restored: pass
- Mutation check: `G-LR-SAMPLES-SCHEDULE` — S1366, `wash` takes `2..3 min` in place of `1..3 min`: 16 of 22 runs differ. Restored: pass
- Mutation check: `G-LR-SAMPLES` — S1367, `make oyakodon(servings: 3)` kept in the `choose` of `T2`: `servings inside a choose` gave 1. Restored: pass
- Mutation check: `G-SAMPLE-CHECK` — S1368, the diner of `T2` who is allergic to egg picks `oyakodon`: 2 expectations failed. Restored: pass
- Mutation check: `G-LR-REMOVED` — S1369, a `parallel` left in `decl/local.ozen`: `1 with SYN018`, and `check-removed` exited 1. Restored: pass
- Mutation check: `G-LR-IR-INVARIANT` — S1377, a `make` without a result taken as an unknown argument again (the check of P5-2 in `eval_binary` off): 2 problems. Restored: pass
- Mutation check: `G-LR-IR-INVARIANT` — S1378, `choose` returning unknown: 20 problems. Restored: pass
- Mutation check: `G-LR-GOLDEN-ACCOUNTED` — S1380, the text of `TYP006` changed in `state/user-axis.out`, an output unchanged since `lr-start`: 125 changed outputs, 124 listed. In a golden added after `lr-start` (`stages/make-fix.out`) the goal does not look, as §5.1 says. Restored: pass
- Replaced items (P7-1, 2026-12-04, D188): each item of an earlier plan whose claim no longer holds, and what replaces it.

| S item of an earlier plan | Plan | Replaced by |
| --- | --- | --- |
| S210 | roadmap | S1296, S1303: a composite keeps its leaves with their states, and an effect reaches every leaf that has its axis |
| S217 | roadmap | removed (S1237: `parallel` is `SYN018`; the order of the steps follows the data flow) |
| S228 | roadmap | removed (S1237: `requires` is `SYN018`); a recipe's requirements come from the `uses` of its actions |
| S242 | roadmap | S1314, S1315, S1316: the result type is the one written or the one the body gives, never one named after the recipe; the recipe's name is the dish label |
| S245 | roadmap | S1335 to S1338: without `diners` the split is even (`ASM001`); with `diners` each diner's `picks` decides |
| S253 | roadmap | S1237, S1347, S1351: `for` is `SYN018`; `if` takes a Bool and `repeat` a whole count |
| S254 | roadmap | removed (S1237: `macro`, `quote` and `$` are `SYN018`; an action with `steps` takes their place) |
| S255 | roadmap | removed (S1237) |
| S256 | roadmap | removed (S1237) |
| S257 | roadmap | removed (S1237); a diagnostic inside a made recipe carries the trail of its `make` (S1358) |
| S258 | roadmap | removed (S1237); the evaluation of recipes and `repeat` still stops at the fuel limit |
| S259 | roadmap | removed (S1237) |
| S418 | roadmap | S1237, S1243: `where` is `SYN018`; a food parameter names its trait as `Food<Trait>` |
| S1080 | record checks | S1270: an unknown annotation is `NAM022` whether the record checks are on or off; `REC` diagnostics stay limited to the record checks |

- Coverage audit: 23 findings, 13 taken (P7-3, 2026-12-04). An independent agent read §1, §4, §8, §5.3, §9 and the tests, and ran inputs on the compiler. Taken: the sorts of the values of an `options` block and of a `Diner` (S1320, S1344); a result type that names an alias or another kind of declaration (S1314); `extend action` on an undefined action; the text of `NAM022` (S1270); and seven goldens that pin what holds already (S1329, S1311, S1300, S1280 and the choices of P2-3, P2-4 and P1-6). The others are at the end of §5.3 with their reasons. Each item of §8 was read again; none became decidable by a command.
- P7-3 changes (2026-12-04): an agent wrote the failing goldens first (`0a04515`, `22269f1`, `db6c004`) and then the core (`3194c19`, `b36345d`, `ee00c16`, `2ecf1cd`), and the outputs of `config/typed-options-cooks-zero` and `typed-options-servings` changed in a commit of their own (`3c9c359`); the pins are `a2be21d` (listed at `cab24cb`), the text of `NAM022` `0689cf7` and `86c4f6c`, and the reference `2e9ffcd`. A value of an `options` block or a `Diner` of the wrong sort is `TYP015 [expected, found]` at the value: `cooks: "two"`, `diners: 3`, `Diner { allergies: milk }`, `picks: [5 min]`, `deny: unusedValue`; before, each was dropped without a word, and `allergies: milk` turned the allergy check off. `deny: [unusedValue]` is now `TYP015 ["String", "Value"]` at the name, in place of the `NAM017` at `1:1` found in P6-2. `recipe r -> Red` with `alias Red = Pork | Beef` accepts a result of either member, where it was `TYP019`, and `-> Heat`, `-> wash`, `-> Mass` and `-> Pot` are `TYP029 [name, "ingredient, alias", kind]` at the name. `extend action nosuchAction` is `NAM001` at the name. The goldens number 1156, all passing. Mutation check over P7-3: each of the eleven changes of the core reverted in turn failed a new golden, and the pins of `a2be21d` failed under the change each names (run by the agent, read again here).
- Choices in P7-3 that the spec leaves open (2026-12-04, to report to the user):
  - `allow`, `warn` and `deny` take strings only, as all the inputs did; a bare name is `TYP015`.
  - A `diners` list with an item of the wrong sort counts as no list of diners, so it gives no `TYP030` beside its `TYP015`.
  - A result type that is a trait (`-> Meat`) is still accepted; `extend action Onion` (a declaration of another kind) still passes silently.
- Final gate (P7-4, 2026-12-04, `build/lr-gate-p7.txt`, at `2f598b9`): 210 goals pass and 6 do not, each because it reads the CI run or the Pages run of a pushed commit: `G-PLAT-CI`, `G-PLAT-IOS`, `G-PLAT-ANDROID`, `G-REPO-TOOLS-CI`, `G-DS-SITE` (its check `pages run`) and `G-LR-RANGES` (its `G-PLAN-TESTS-EXIST`, whose unit-test names need `ctest`). 29 of the 30 `G-LR-*` goals pass. `G-REPO-NOREPLY` passes. 270 commits wait for the push, which is asked of the user (D157); `G-DS-RELEASE-PUBLISHED` waits for the release of `v0.3.0` (D190).
- The push and its CI (P7-4, 2026-12-04): with the user's approval, `06f0b44..e76709b` was pushed. The run of every CI job at `e76709b` failed in the linux job on goals that the local gate does not run, because they did not pass here at `lr-start`:
  - `G-CORE-OOM` gave 23 failures in seven goldens (`defs/annotation-args`, `defs/annotation-forms`, `defs/fields-forms`, `silent/annotation-dim`, `silent/calibration-keys`, `silent/props-dim`, `serve/use-within-bad-arg`): when the buffer for the found dimension of `TYP001` failed, the definition stage printed `Dimensionless` instead of giving `MAC004`. `8e19d73` sets the out-of-memory flag there. Built here by hand with the sanitizers, the test gives `oom: 1116 files, 17175 points, 0 failures`.
  - `G-PLAN-TESTS-EXIST` and `G-RF-PLAN-TESTS` read the tree of `lr-start`, which had not been pushed.
- After the user's approval, `8e19d73` and the tag `lr-start` were pushed (the tags `plan-start` and `rc-end` stay local; pushing `rc-end` would start every CI job). The run of every CI job at `8e19d73` passed all six jobs. Then every goal of `scripts/goals.sh` at `8e19d73` (`build/lr-gate-final.txt`; the goals of `ci/goals.txt` read that run): 181 of 184 pass. `G-DS-RELEASE-PUBLISHED` waits for the release (D190); `G-CORE-FUZZ` needs `cmake` here, and the fuzz job of CI passed; `G-VOCAB-TESTS` did not pass here at `lr-start` either, and only its count of tests (122 against 17) fails. The 30 `G-LR-*` goals pass. The list has 184 goals since another session retired the goals of finished plans (`04d6702`).
- Retired goals (2026-12-05, after this plan; the roadmap's §9 has the whole change): the 30 `G-LR-*` goals are removed from `scripts/goals.sh` in `4c39109`, with the 74 goals of earlier plans that this plan named and the roadmap's `G-PLAN-COVERAGE` and `G-PLAN-TESTS-EXIST` (each plan's §9 lists its own); to run one again, check out `4c39109^`. Their lasting rules moved first, in `3c8a654`: `G-LR-ANNOTATIONS` to `G-CORE-CURRENT-SYNTAX` (`scripts/check-annotations.sh`; the table of §4.15 is no longer compared); `G-LR-DIAG` to `G-CORE-DIAG-REGISTRY` (no code of `core/tests/diag-retired.txt` is named in `core/src` or `cli/src`; the eleven new lines and the seven retired codes are no longer compared); `G-LR-FIELDS` to `G-DOCS-REFERENCE` (every field of `ozen debug fields` is in `reference/language.md`; the table of §4.15 is no longer compared); `G-LR-FORMATS` to `G-API-FORMATS`; `G-LR-IR-INVARIANT` to `G-API-IR-INVARIANT`; `G-LR-LANG-ITEMS` to the lint goal `G-CORE-LANG-ITEMS` (the table of §4.15 is no longer compared); `G-LR-NO-OLD-FORMS` to the lint goal `G-REPO-NO-OLD-FORMS`; `G-LR-REMOVED` to `G-CORE-CURRENT-SYNTAX` (no tracked `.ozen` file outside `tests/golden/removed/` and `tests/golden/silent/` gives `SYN018`; the golden of each word of S1237 is not counted any more); `G-LR-SCHEMA` to `G-API-SCHEMA` (the goldens and the samples that print JSON match the schema); `G-LR-STD` to `G-STD-CHECK` (`ozen debug std-check`; `scripts/test-stdcheck-takes.sh` runs with the self-test of `tools/stdcheck/provenance.py`). Removed without a successor, because they check this plan's text, a fixed tag range, the tree of `lr-start`, or that a change of this plan is present, which the golden tests and the standing goals cover: `G-LR-AUDIT`, `G-LR-CLI`, `G-LR-COVERAGE`, `G-LR-DECISIONS`, `G-LR-DOCS`, `G-LR-GOLDEN`, `G-LR-GOLDEN-ACCOUNTED`, `G-LR-GRAMMAR`, `G-LR-PLAN-NAMES`, `G-LR-PLAN-TESTS`, `G-LR-RANGES`, `G-LR-REND`, `G-LR-REPLACED`, `G-LR-SAMPLES`, `G-LR-SAMPLES-SCHEDULE`, `G-LR-SCOPE`, `G-LR-SELFTESTS`, `G-LR-SILENT`, `G-LR-STD-SAME`, `G-LR-VERSION`. `G-CORE-GOLDEN`, `G-CLI-TESTS` and `G-REND-TESTS` run the tests of this plan. The checkers that only these goals ran (`scripts/check-silent-cases.py`, `scripts/check-removed.sh`, `scripts/plan-tables.py`, `scripts/check-std-same.py`, `scripts/check-sample-schedules.py`, `scripts/check-golden-accounted.py`) and their self-tests, `scripts/lr-scope.txt` and the records of `tests/lr/` are deleted. §5 keeps the goals as they were defined.
- The completed list of compiler-known names (P2-1)
- The files that each run of `scripts/migrate-0.3.py` rewrote, as a count per folder (P1-4, P1-5, P1-6)
- Existing goldens rewritten by hand, as a count per task with the rule that made each wrong
- Mutation checks, one line each (every task)
- Replaced items (P7-1): a table `| S item of an earlier plan | Plan | Replaced by |`
- Coverage audit (P7-3): `- Coverage audit: <k> findings, <m> taken`
- To confirm in P3-2: whether a requirement with alternatives that mix a trait and a state (`cut`'s `SkinEdible, shape: whole`) gives the same result leaf by leaf for every sample. If a sample changes its diagnostics, the case is reported to the user before the rule is kept.
- To confirm in P4-2: whether the scheduler needs more than the per-alternative servings to plate a choice. If plating a choice needs a change in `core/src/sched.c` beyond its inputs, the change is described to the user first (§1 leaves the algorithm out of scope).
- To confirm in P5-2: the cost of evaluating a recipe once for each `make` with diagnostics on (fuel and time for `samples/menuD`). If the fuel use of a sample more than doubles, the numbers are recorded and reported.

---

## 10. Risks

- **R1. The change is large and touches most expected outputs**: `G-LR-GOLDEN-ACCOUNTED` makes every changed output of an unchanged input carry a reason from a closed list, and `G-LR-SAMPLES-SCHEDULE` and `G-LR-STD-SAME` hold the schedules of the samples and the meaning of the 33 actions fixed while the forms change.
- **R2. A general rule rejects a recipe that is right**: the samples and their `expect.yaml` run at every phase gate; S1306, `cgolden/composite/convert-cooked` and `cgolden/people/make-explicit` hold cases that must stay free of diagnostics; the §9 item for P3-2 names the case most likely to surprise.
- **R3. Leaf-by-leaf matching changes what a result type means** (D175): `-> Mixture<doneness: done>` asks every leaf. The reference says so, and §8 hands the reading of real types to the user. The alternative of D175 is the fallback.
- **R4. Earlier goals are changed, and a mistake there hides a regression**: each change is one line in §9 with its rule, `scripts/check-plan-tests.sh --tree` has a self-test, and rule 2 leaves every goal that checks a living property untouched.
- **R5. Red commits between the two steps of a change of form** (D186): no push happens there, and each phase ends with a gate that runs every goal.
- **R6. This machine cannot run every goal** (D191): goals that need other compilers or platforms are read from CI after a push, one gate late; the final gate waits for its run. Without the virtual environment of D191, the sample goals run nowhere, and the plan says so in each report.
- **R7. Deleting the macro code breaks something that shares it**: the evaluator's fuel, depth and node limits serve `repeat` too. The existing `cgolden/eval/fuel-*` and `cgolden/limits/*` goldens run at the P1-2 gate.
- **R8. The table of compiler-known names is incomplete**: `scripts/check-lang-items.py` reads every string literal of `core/src` and fails on one that names a definition of `stdlib/` and is not in the table.
- **R9. Files written for 0.2.0 stop working**: `SYN018` names each construct and its replacement, the reference lists them, and the version rises to 0.3.0.
- **R10. The plan is too long to finish in one piece**: each phase ends at a gate where `main` is green and pushed; the work can stop at any gate with the language consistent.
