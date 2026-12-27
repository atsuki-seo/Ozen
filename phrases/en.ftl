# SPDX-License-Identifier: CC-BY-4.0

## Actions
action-wash = { $x-kind ->
    [grain] Rinse { $x }
   *[other] Wash { $x }
}
    .name = wash
action-soak = Soak { $x } for { $time }
    .next = soak for { $time }
    .name = soak
action-peel = { $x-kind ->
    [egg] Shell { $x }
   *[other] Peel { $x }
}
    .name = peel
action-crack = Crack { $x } into a bowl
    .name = crack
action-beat = Beat { $x }
    .next = beat
    .name = beat
action-loosen = Loosen { $x }
    .name = loosen
action-drain = Drain { $x }
    .name = drain
action-cut = Cut { $x } into { $style } ({ $size })
    .next = cut into { $style } ({ $size })
    .name = cut
action-tear = Tear { $x } by hand
    .next = tear by hand
    .name = tear
action-fillet = Fillet { $x }
    .name = fillet
action-cook-rice = Cook { $x } with { $water }
    .next = cook
    .name = cook rice
action-fry = Fry { $x } over { $heat } heat for { $time }
    .next = fry over { $heat } heat for { $time }
    .until = Fry { $x } over { $heat } heat
    .name = fry
action-simmer = { $lid-kind ->
        [covered] Cover and simmer { $x } over { $heat } heat for { $time }
        [uncovered] Simmer { $x } uncovered over { $heat } heat for { $time }
       *[other] Simmer { $x } over { $heat } heat for { $time }
    }
    .next = { $lid-kind ->
        [covered] cover and simmer over { $heat } heat for { $time }
        [uncovered] simmer uncovered over { $heat } heat for { $time }
       *[other] simmer over { $heat } heat for { $time }
    }
    .until = { $lid-kind ->
        [covered] Cover and simmer { $x } over { $heat } heat
        [uncovered] Simmer { $x } uncovered over { $heat } heat
       *[other] Simmer { $x } over { $heat } heat
    }
    .name = simmer
action-deep-fry = Deep-fry { $x } in oil at { $temp } for { $time }
    .next = deep-fry in oil at { $temp } for { $time }
    .until = Deep-fry { $x } in oil at { $temp }
    .name = deep-fry
action-boil = Boil { $x } in { $water } for { $time }
    .next = boil for { $time }
    .until = Boil { $x }
    .name = boil
action-boil-from-cold = Put { $x } in cold { $water }, bring it to a boil and boil for { $time }
    .until = Boil { $x } from cold water
    .name = boil from cold
action-parboil = Parboil { $x } in { $water } for { $time }
    .until = Parboil { $x }
    .name = parboil
action-boil-water = Bring { $x } to a boil
    .name = boil water
action-dissolve = Dissolve { $x } in { $into }
    .next = dissolve in { $into }
    .name = dissolve
action-warm = Warm { $x }
    .name = warm
action-mix = Mix { $x }
    .next = mix
    .name = mix
action-whip = Whip { $x }
    .next = whip
    .name = whip
action-season = Season { $x } with { $with }
    .next = season with { $with }
    .name = season
action-blend = Blend { $x }
    .next = blend
    .name = blend
action-chill = Chill { $x } for { $time }
    .next = chill for { $time }
    .name = chill
action-freeze = Freeze { $x } for { $time }
    .next = freeze for { $time }
    .name = freeze
action-rest = Let { $x } rest for { $time }
    .next = rest for { $time }
    .name = rest
action-plate = Plate { $x }
    .name = plate
action-layer = Layer { $x }
    .name = layer
action-assemble = Layer { $x } in this order
    .name = assemble
action-clean = Wash { $t }
    .name = wash
action-wipe = Wipe { $p }
    .name = wipe
action-store = Put { $x } in the fridge
    .name = store
action-discard = Discard { $x }
    .name = discard
action-combine = Combine { $xs }
    .name = combine

## Ingredients
ingredient-rice = rice
ingredient-steamed-noodles = steamed noodles
ingredient-naan = naan
ingredient-pork = pork
ingredient-pork-belly = pork belly
ingredient-chicken = chicken
ingredient-beef = beef
ingredient-buri = yellowtail
ingredient-buri-collar = yellowtail collar
ingredient-egg = egg
ingredient-onion = onion
ingredient-carrot = carrot
ingredient-potato = potato
ingredient-cabbage = cabbage
ingredient-bean-sprouts = bean sprouts
ingredient-lettuce = lettuce
ingredient-tomato = tomato
ingredient-cucumber = cucumber
ingredient-miso = miso
ingredient-dashi = dashi
ingredient-tofu = tofu
ingredient-wakame = wakame
ingredient-salt = salt
ingredient-pepper = pepper
ingredient-oil = oil
ingredient-curry-roux = curry roux
ingredient-worcester-sauce = Worcestershire sauce
ingredient-dressing = dressing
ingredient-vanilla-ice = vanilla ice cream
ingredient-cream = cream
ingredient-sugar = sugar
ingredient-strawberry = strawberry
ingredient-banana = banana
ingredient-cornflakes = cornflakes
ingredient-milk = milk
ingredient-ice = ice
ingredient-water = water
ingredient-mixture = mixture
ingredient-assembly = layered dish

## Parts
name-with-part = { $ingredient } { $part }
part-shoulder = shoulder
part-loin = loin
part-shoulder-loin = shoulder loin
part-tenderloin = tenderloin
part-belly = belly
part-leg = leg
part-thigh = thigh
part-breast = breast
part-tender = tender
part-wing-tip = wing tip
part-wing-stick = drumette
part-rib-loin = rib loin
part-sirloin = sirloin
part-head = head
part-collar = collar
part-back = back
part-frame = frame
part-skin = skin
part-guts = guts
part-scales = scales

## Aliases
alias-komagire = pork scraps
alias-karubi = kalbi
alias-whipped-cream = whipped cream
alias-cooked-rice = cooked rice

## Vessels
vessel-flat-plate = flat plate
vessel-long-plate = long plate
vessel-deep-plate = deep plate
vessel-donburi = donburi bowl
vessel-rice-bowl = rice bowl
vessel-soup-bowl = soup bowl
vessel-bowl = bowl
vessel-small-bowl = small bowl
vessel-small-plate = small plate
vessel-platter = platter
vessel-glass = glass

## Properties
property-deep-plate = deep plate (or a donburi or bowl)
property-rice-bowl = rice bowl
property-flat-plate = flat plate
property-small-bowl = small bowl
property-while-warm = while warm
property-piping = piping hot
property-just-before-serve = just before serving
property-strict = strictly
property-rise-time = time to bring to the boil
property-evaporation-rate = rate an uncovered pot boils away
property-wait-limit = longest wait of a hazardous food

## Diagnostics
diag-invalid-utf8 = The file contains bytes that are not valid UTF-8
diag-non-ascii-ident = The identifier { $arg1 } contains non-ASCII characters
diag-unexpected-token = { $arg1 } is not expected here
diag-unexpected-character = The character { $arg1 } is not expected here
diag-unterminated-string = The string is not terminated
diag-unterminated-comment = The comment is not terminated
diag-bad-escape = { $arg1 } is not a valid escape
diag-number-too-large = The number is too large
diag-reserved-word = { $arg1 } is a reserved word and cannot be a name
diag-input-too-large = The input is too large ({ $arg1 } bytes, limit { $arg2 })
diag-nesting-too-deep = The nesting is too deep (limit { $arg1 })
diag-quote-placement = quote can only be used inside a macro body
diag-splice-outside-quote = A splice ($) can only be used inside quote
diag-macro-body = The macro body is not well formed
diag-import-star = import * is not allowed; list the names instead
diag-member-placement = { $arg1 } cannot be written here
diag-argument-order = Positional arguments cannot follow named arguments
diag-undefined = { $arg1 } is not defined
diag-ambiguous = { $arg1 } is defined in both { $arg2 } and { $arg3 }
diag-rebind = { $arg1 } is already bound
diag-duplicate-definition = { $arg1 } is defined twice
diag-import-local = { $arg1 } is local to { $arg2 } and cannot be imported
diag-local-override = { $arg1 } overrides the definition from { $arg2 }
diag-unknown-module = The module { $arg1 } was not found
diag-kitchen-reference = Recipes and menus cannot refer to the kitchen { $arg1 } by name
diag-ambiguous-entry = There are several entries ({ $arg1 }, { $arg2 }); choose one with --entry
diag-no-entry = There is no menu or recipe to use as the entry
diag-import-cycle = The imports form a cycle ({ $arg1 } → { $arg2 } → { $arg3 })
diag-recipe-imports-menu = The recipe module { $arg1 } cannot import the menu module { $arg2 }
diag-top-folder-clash = The folder { $arg1 } clashes with a dependency's package name
diag-unknown-package-field = { $arg1 } is not a known field of package.ozen
diag-std-reserved = { $arg1 } is reserved for std
diag-requires-newer = { $arg1 } { $arg2 } or newer is required, but { $arg3 } is available
diag-requires-incompatible = { $arg1 } { $arg2 } is not compatible with { $arg3 }
diag-requires-range = The version range { $arg2 } for { $arg1 } is not allowed
diag-two-versions = Two versions of { $arg1 } ({ $arg2 } and { $arg3 }) are in use
diag-bad-version = The version { $arg1 } is not well formed
diag-missing-package-field = package.ozen is missing { $arg1 }
diag-fuel-exhausted = Evaluation reached its step limit ({ $arg1 })
diag-depth-exceeded = Evaluation reached its depth limit ({ $arg1 })
diag-node-limit = The node limit ({ $arg1 }) was reached
diag-out-of-memory = Out of memory
diag-dimension = The dimensions differ ({ $arg1 } and { $arg2 })
diag-density-missing = { $arg1 } has no density, so weight and volume cannot be converted
diag-vague-amount = The amount of { $arg1 } is vague
diag-unit-cycle = The unit definitions form a cycle ({ $arg1 } → { $arg2 } → { $arg3 })
diag-base-unit-changed = The unit { $arg1 } changes the base unit { $arg3 } of { $arg2 }
diag-unknown-unit = The unit { $arg1 } is not defined
diag-state-required = { $arg3 } is not in the state that { $arg1 } needs for { $arg2 }
diag-cut-coarser = Something cut into { $arg1 } cannot be cut coarser into { $arg2 }
diag-axis-definition = The axis { $arg2 } is not consistent ({ $arg1 }: { $arg3 })
diag-undercooked = { $arg1 } is undercooked ({ $arg2 })
diag-double-use = { $arg1 } is used twice
diag-insufficient = Not enough { $arg1 } (needs { $arg2 }, has { $arg3 })
diag-leftover-part = { $arg2 } of { $arg1 } is left over
diag-parallel-consume = { $arg1 } is used in two parallel branches
diag-partless = { $arg1 } has no part { $arg2 }
diag-where-unsatisfied = { $arg3 } passed as { $arg2 } of { $arg1 } is not { $arg4 }
diag-alias-candidates = The candidate { $arg4 } of { $arg3 } does not fit { $arg2 } of { $arg1 }
diag-arity = { $arg1 } is missing the argument { $arg2 }
diag-unknown-argument = { $arg1 } has no argument named { $arg2 }
diag-duplicate-argument = { $arg2 } of { $arg1 } is written twice
diag-part-trait-clash = { $arg1 } is both a part and a trait
diag-range-violation = The value { $arg2 } of { $arg1 } is outside { $arg3 }
diag-axis-value = { $arg1 } has no value { $arg2 }
diag-vessel-liquid = { $arg1 } is a liquid and cannot be served on { $arg2 }
diag-no-variant = No way to do { $arg1 } fits the kitchen (candidates: { $arg2 })
diag-requires-unmet = The kitchen has no { $arg1 }
diag-vessel-overflow = It does not fit in { $arg1 } ({ $arg2 } for { $arg3 })
diag-too-many-cooks = There are more cooks than the kitchen has room for
diag-even-choice = No breakdown was given for the choice ({ $arg1 }), so { $arg2 } people were split evenly
diag-no-plating = { $arg1 } has no plating, so it is scheduled only up to cooking
diag-external-ingredient = { $arg1 } ({ $arg2 }) is treated as an ingredient prepared elsewhere
diag-type = The types differ ({ $arg1 } and { $arg2 })
diag-undefined-in-macro = { $arg1 } is not defined inside the macro
diag-splice-not-name = { $arg1 } cannot be spliced where a name is expected
diag-unknown-diagnostic = There is no diagnostic named { $arg1 }
diag-expect-unfulfilled = The expected diagnostic { $arg1 } did not occur
diag-annotation-target = @{ $arg1 } cannot be attached here
diag-fixed-severity = The severity of { $arg1 } cannot be changed
diag-deprecated = { $arg1 } is deprecated
diag-check-code-range = The check code { $arg1 } must be in the 900 to 999 range
diag-check-code-duplicate = The check code { $arg1 } is already used
diag-unlimited-equipment = Without a kitchen, equipment and cooks were treated as unlimited
diag-default-servings = No servings were given, so { $arg1 } were assumed
diag-first-variant = { $arg1 } used the first candidate { $arg2 } (others: { $arg3 })
diag-option-level = The option { $arg1 } has no effect without a kitchen
diag-kitchen-dependent = { $arg1 } depends on the kitchen
diag-provisional-value = The time to { $arg1 } is a provisional value
diag-variant-chosen = { $arg1 } uses { $arg2 } ({ $reason })
diag-soft-before-hard = Adding { $arg1 } before { $arg2 } makes them cook unevenly
diag-capacity-shortage = Not enough { $arg1 } (needs { $arg2 }, has { $arg3 })
diag-output-mismatch = The output type of { $arg1 } differs from its result ({ $arg2 })
diag-unwashed-hazard = Something with { $arg1 } is used for food eaten as is without washing in between
diag-allergen = { $arg1 } may get mixed in
diag-wash-inserted = A wash of { $arg1 } was inserted (dirt: { $arg2 })
diag-stain-left = { $arg1 } is left with { $arg2 }
diag-small-tools-assumed = { $arg1 } is a small tool and is assumed to be in the kitchen
diag-vessel-shortage = Not enough { $arg1 } (needs { $arg2 }, has { $arg3 })
diag-vessel-substituted = { $arg2 } of { $arg1 } are replaced by other vessels
diag-long-wait = { $arg1 } waits { $arg2 } before serving
diag-critical-path = The critical path is { $arg1 }
diag-serve-within-missed = { $arg1 } waits { $arg2 } before serving, over its limit of { $arg3 }
diag-servings-unknown = The servings are not known, so an amount per serving has no total
diag-unused-value = { $arg1 } ({ $arg2 }) is never used
diag-use-within-missed = { $arg1 } waits { $arg2 } before it is used, over its limit of { $arg3 }
diag-method-call = { $arg1 }.{ $arg2 } is not allowed; chain actions with |> as in { $arg1 } |> { $arg2 }
diag-not-callable = { $arg1 } is a { $arg2 }: only an action can be called, and only a recipe can be made with make
diag-value-field = { $arg1 } has no field { $arg2 }
diag-non-positive-amount = The amount { $arg2 } of { $arg1 } must be more than zero
diag-lightly-cooked-egg = { $arg1 } is lightly cooked; use fresh eggs that are safe to eat raw
diag-until-time = The time to { $arg1 } until { $arg2 } is not known; write the time as well
diag-until-target = { $arg1 } cannot go on until { $arg2 }
diag-contains-mismatch = The result of { $arg1 } does not match { $arg2 } ({ $arg3 })
diag-record-mark = { $arg2 ->
    [kind] The kind of @{ $arg1 } is missing or unknown
    [reason] @{ $arg1 } needs a reason
    [target] @{ $arg1 } cannot be written here
    [duplicate] @{ $arg1 } is written twice
    [amount] @{ $arg1 } needs a written number or range as the amount
    [split] @{ $arg1 }(split) needs another ingredient line with the same position
    [part] @{ $arg1 } names an unknown part of the source
    [number] @{ $arg1 } has a line number that is not valid
    [range] @{ $arg1 } has a range whose first number is larger than its second
   *[value] The value of { $arg1 } must be on or off
}
diag-servings-missing = { $arg1 } has no servings; write the servings, or servings: [unstated]
diag-unstated-place = [unstated] can only be an ingredient amount, a quantity argument of an action in a recipe, or the servings of a recipe
diag-amount-missing = { $arg1 } has no amount; write the amount, [any amount] or [unstated]
diag-default-argument = { $arg1 } takes { $arg2 } from its definition ({ $arg3 }); write the value, [any amount] or [unstated]
diag-inline-ingredient = { $arg1 } is bought inside the steps; declare it in ingredients
diag-duration-unknown = the time of { $arg1 } is not known, so the schedule counts it as no time
diag-position-missing = { $arg1 } has no position in the source; write @source, or @supplied when the source does not have it
diag-source-missing = { $arg1 } has no source or no declared lines; write @source with the source and @lines on the header
diag-unknown-position = { $arg1 } line { $arg2 } is outside the { $arg3 } lines that @lines declares
diag-unknown-annotation = @{ $arg1 } is neither a built-in annotation nor a property that names one
diag-uncovered-line = { $arg1 } line { $arg2 } is neither referred to nor declared with @notRecorded
diag-removed-syntax = { $arg2 ->
    [none] { $arg1 } is no longer part of the language, and nothing replaces it
   *[other] { $arg1 } is no longer part of the language; use { $arg2 } instead
}
diag-unknown-field = { $arg2 } is not a field or a section of { $arg1 }
diag-reserved-name = { $arg1 } is a name that the compiler knows, so a definition outside std cannot take it; choose another name
diag-effect-lost = { $arg1 } changes nothing in { $arg2 }: no ingredient in it has an axis that { $arg1 } changes
diag-effect-form = { $arg2 } cannot be written in { $arg1 }; an output names a food parameter with effects (axis: value, axis has item, or a part), or an ingredient without arguments, a list of foods is a parameter of an action with combine: true, and separates and absorbs name a food parameter other than the first
diag-declaration-kind = { $arg1 } ({ $arg3 }) cannot be written here; this position takes: { $arg2 }
diag-people-count = There are { $arg1 } diners, but the number of people is { $arg2 }
diag-pick-unmatched = The picks of diner { $arg1 } must name exactly one alternative of this choice
diag-duration-missing = { $arg1 } has no duration; write it with takes (takes 5 min, or takes and the name of a parameter)
diag-vessel-missing = This plate has no vessel; write on and a vessel, or give one of its dishes @vessel
diag-not-evaluated = Without a kitchen, { $arg1 } has no value, so this statement was not evaluated
diag-estimated-duration = The time of { $arg1 } is estimated as { $arg2 } by { $arg3 }
diag-uneven-addition = { $arg2 } is added raw after { $arg1 } is heated, so they cook unevenly
diag-liquid-on-dry-vessel = { $arg1 } holds much liquid and may spill from { $arg2 }
diag-unknown-estimates-field = { $arg2 } is not a field of { $arg1 } in the estimates, so this ingredient has no estimates
diag-estimates-field-type = { $arg1 } in the estimates wants { $arg2 }, not { $arg3 }, so this ingredient has no estimates
diag-unknown-estimates-method = No action is named { $arg1 }, so this ingredient has no estimates
diag-duplicate-estimates = { $arg1 } has more than one estimates section, so it has no estimates
diag-estimates-override = The estimates of { $arg1 } here replace those of { $arg2 }
diag-estimates-value-range = { $arg1 } in the estimates is { $arg2 }, which is not above 0, so this ingredient has no estimates
diag-incomplete-model = The estimates of { $arg1 } for { $arg2 } have no { $arg3 }, so this ingredient has no estimates
diag-cut-size-value = { $arg2 } for { $arg1 } is not a length above 0 in a record of cut styles; no estimate reads these sizes
diag-reversed-range = The range { $arg1 } runs from high to low; write the smaller end first
diag-trait-argument-ignored = The arguments { $arg2 } of { $arg1 } are not read, since { $arg1 } declares no parameters; a trait that declares them takes its arguments in angle brackets, as Allergen<…>
diag-check-code = The check in { $arg1 } names no diagnostic ({ $arg2 }); a check needs a name, which --allow, --warn, --deny and @allow select, and a code: one of 900 to 999 in your own types, or a code of the registry in the std
diag-internal-limit = This input reaches the limit { $arg1 } of { $arg2 } inside the checker, so the result is not complete
diag-reversed-data = The range { $arg2 } of { $arg1 } in the estimates runs from high to low, so the estimates do not use it
diag-cut-size-key = The key { $arg1 } of the sizes of cut styles is not a cut style written once; no estimate reads these sizes
diag-check-form = The check { $arg1 } cannot use { $arg2 }; a check compares with <, <=, > or >= and ends in else warn, else info or else error, a check of a dish reads only numbers, servings, mass, volume and mass(TYPE), and a check runs only in a dish or in a type that extends Options
diag-effect-missing = { $arg1 } declares no effect: its output changes no axis, it takes no two foods and joins none, it puts the food in no place, and it does not wait; write the state that its output changes, or waits: true
diag-duplicate-action = { $arg1 } declares what { $arg2 } declares: the same parameters, output, uses, leaves, marks and variants; call { $arg2 }, or take the time as a parameter
diag-undetermined-value = The value of { $arg1 } cannot be determined (a division by zero, or a unit whose size is not above 0)
diag-lightly-cooked = The { $arg1 } is lightly cooked: it may be served this way, but it is not cooked through; serve it so only if you mean to
diag-unended = { $arg1 } ({ $arg2 }) never ends: serve it, give it to a step, store it or discard it
diag-volume-unknown = The volume of { $arg1 } is not known, so the volume for the { $arg2 } is judged without it: the fit in a vessel from the other foods only, and a check of a dish that reads the volume not at all
diag-equipment-overflow = The food does not fit in the { $arg1 } ({ $arg2 } for { $arg3 }); use a larger one or cook it in batches
diag-cut-larger = The { $arg1 } is cut to { $arg2 }, larger than the whole food ({ $arg3 }); check the size of the cut
diag-soil-served = The { $arg1 } still has soil on it; wash or peel it before serving
diag-concentration-mismatch = { $arg5 ->
    [possible] In { $arg1 }, the share of { $arg2 } by mass is { $arg4 }, which may fall outside the dish's { $arg3 }; narrow the amounts, or widen the range
   *[definite] In { $arg1 }, the share of { $arg2 } by mass is { $arg4 }, not within the dish's { $arg3 }; change the amounts or the range
}
diag-mass-unknown = The mass of { $arg1 } is not known, so the shares by mass of { $arg2 } and the checks of its dish that read a mass are not judged; write its amount by weight, or give it a weight per piece
diag-serve-temperature = { $arg4 ->
    [annotation] { $arg1 } is to be served { $arg2 } by its dish, but an annotation of its plate holds it { $arg3 }; remove the annotation, or write the one that agrees with the dish
   *[food] { $arg1 } is to be served { $arg2 } by its dish, but a food in it is { $arg3 }; chill or freeze it before plating
}
diag-short-heating = { $arg1 } for { $arg3 } is shorter than the { $arg4 } that the { $arg2 } needs by the estimates; heat it longer, or check that it is cooked through
diag-hazard-wait = { $arg1 } waits { $arg2 } in a row, longer than the { $arg3 } that a hazardous food may wait by the estimates; keep it chilled, or shorten the wait
diag-liquid-boils-away = { $arg1 } uncovered for { $arg2 } boils its liquid away, which lasts { $arg3 } by the estimates; cover the pot, add liquid, or shorten the time
diag-safety-unknown = The safety of { $arg1 } cannot be checked because of the error { $arg2 }; fix that error
diag-dependency-errors = The package { $arg1 } has { $arg2 } errors; check it on its own (ozen check in its folder)
diag-food-arithmetic = { $arg1 } does not combine foods; use mix([a, b]) or another action
diag-kind-cycle = The parents of { $arg1 } lead back to { $arg1 }; a trait, kind or type cannot descend from itself
diag-diners-unread = The field { $arg2 } of { $arg1 } holds diners, but only the field diners is read for their allergies; move them to diners
diag-whole-count = { $arg1 } counts things and takes a whole number, not { $arg2 }
diag-heating-not-judged = { $arg1 } is not checked against the estimates for { $arg2 } at { $arg3 }, for which they have no heating data; check that it is cooked through

## Text parts
heading-ingredients = Ingredients
heading-steps = Steps
heading-shopping = Shopping list
heading-schedule = Schedule
heading-prep = Preparation
heading-cook = Cooking
heading-meal = During the meal
heading-notes = Notes
heading-gantt = Gantt chart
heading-contents = Contents
ingredient-line = { $name }, { $amount }
amount-any = to taste
amount-unstated = amount not stated
time-unstated = time not stated
amount-count = { $n }
amount-unit = { $n } { $unit }
range = { $lo }–{ $hi }
duration = { $n } { $unit ->
    [s] s
    [min] min
   *[h] h
}
list-join = { $first }, { $rest }
list-or = { $first } or { $rest }
steps-joined = { $first }, then { $then }
step-until = { $act } until { $subject } is { $stage } (about { $time })
step-until-untimed = { $act } until { $subject } is { $stage }
step-add-to = Add { $items } to step { $step }. { $full }
step-as-is = { $full }
continued-object = it
value-beaten = beaten { $x }
step-until-mixed = { $act } until { $subject } is { $stage } (about { $time })
step-until-mixed-untimed = { $act } until { $subject } is { $stage }
until-doneness-surface = seared on the surface
until-doneness-par = lightly cooked
until-doneness-done = cooked through
until-browning-light = lightly browned
until-browning-golden = golden brown
until-browning-dark = dark brown
until-browning-charred = charred
step-until-cue = { $act } until { $cue } (about { $time })
step-until-cue-untimed = { $act } until { $cue }
until-cue-fragrant = fragrant
until-cue-translucent = translucent
until-cue-boiling = boiling
until-cue-thickened = thickened
sentence = { $text }.
counter-default = {""}
note-while-warm = serve while warm
note-serve-within = serve within { $time }
note-chilled = keep chilled
note-frozen = keep frozen
note-just-before-serve = make just before serving
step-with-notes = { $text } ({ $notes })
wave-main = Main
wave-dessert = Dessert
cook-name = cook { $n }
value-slice = slices
value-dice = dice
value-roll-cut = rolling wedges
value-rough-chop = rough chunks
value-julienne = julienne
value-bite-size = bite-size pieces
value-mince = mince
value-low = low
value-medium = medium
value-high = high
model-heating = the heating model

## Equipment
kind-floor = floor
kind-counter = counter
kind-sink = sink
kind-stove = stove
kind-gas-stove = gas stove
kind-ih-stove = induction stove
kind-oven = oven
kind-microwave = microwave
kind-toaster = toaster
kind-oven-range = microwave oven
kind-fridge = fridge
kind-freezer = freezer
kind-dishwasher = dishwasher
kind-cutting-board = cutting board
kind-knife = knife
kind-peeler = peeler
kind-frying-pan = frying pan
kind-pot = pot
kind-mixing-bowl = mixing bowl
kind-colander = colander
kind-cooking-chopsticks = cooking chopsticks
kind-ladle = ladle
kind-whisk = whisk
kind-measuring-spoon = measuring spoon
kind-rice-cooker = rice cooker
kind-blender = blender
kind-flat-plate = flat plate
kind-long-plate = long plate
kind-deep-plate = deep plate
kind-donburi = donburi bowl
kind-rice-bowl = rice bowl
kind-soup-bowl = soup bowl
kind-bowl = bowl
kind-small-bowl = small bowl
kind-small-plate = small plate
kind-platter = platter
kind-glass = glass
kind-container = container
heading-settings = Settings
heading-kitchen = My kitchen
heading-options = Today's conditions
heading-places = Places
heading-tools = Tools
heading-tableware = Tableware
heading-kitchen-text = Kitchen text
heading-options-text = Conditions text
field-count = Count
field-capacity = Capacity
field-work-spots = Work spots
field-burners = Burners
field-max-temp = Maximum temperature
field-diameter = Diameter
field-servings = Servings
field-cooks = Cooks
field-cleanup = Cleanup
field-serve-at = Serve at (from the start)
field-prefer = Preferences
field-diners = Diners
field-strict = Strict checks
field-estimates = Estimates
field-allow = Allowed diagnostics
field-warn = Diagnostics as warnings
field-deny = Diagnostics as errors
field-places = Places
field-tools = Tools
field-tableware = Tableware
field-small-tools = Small tools taken to be there
field-long-wait = Long wait
field-soak-time = Soaking time
field-wash-time = Washing time
value-none = none
value-before-meal = before the meal
value-after-meal = after the meal
value-fewer-washes = fewer washes
value-less-waiting = less waiting
value-fewer-tools = fewer tools
value-steady-pace = steady pace
value-off = off
value-on = on

## Schedule parts
schedule-title = Schedule for { $dish }
by-cook = {" "}(cook { $n })
unattended-note = {" "}(unattended)
serve-chapter = Serve { $wave } ({ $time })
heading-cleanup = Cleanup
unit-numbered = { $name } { $n }
clean-wash = Wash { $tool }
clean-rinse = Rinse { $tool }
clean-soak = Soak { $tool }
clean-wipe = Wipe { $tool }
clean-run = Run the dishwasher with { $tool }
preheat = Preheat the { $tool } to { $temp } °C
preheat-pan = Heat the { $tool } over { $heat } heat
preheat-oil = Heat the oil to { $temp } °C
temperature = { $n } °C
time-from = { $time }
variant-pot = pot
variant-cooker = rice cooker
variant-microwave = microwave
variant-pan = frying pan
variant-toaster = toaster
reason-earlier = it finishes earlier than { $other }
reason-unavailable = { $other } is not available
dirt-raw-meat = raw meat
dirt-raw-fish = raw fish
dirt-raw-egg = raw egg
dirt-soil = soil
dirt-oil = oil
dirt-starch = starch
dirt-odor = odor
dirt-stain = stain
dirt-scorch = scorch
dirt-light = light dirt
dirt-allergen = allergen
dirt-of = { $dirt } ({ $kind })
allergen-shrimp = shrimp
allergen-cashew = cashew nuts
allergen-crab = crab
allergen-walnut = walnuts
allergen-wheat = wheat
allergen-buckwheat = buckwheat
allergen-egg = egg
allergen-milk = milk
allergen-peanut = peanuts
value-raw = raw
value-per-person = per person
value-surface = seared on the surface
value-par = lightly cooked
value-done = cooked through
value-light = lightly browned
value-golden = golden brown
value-dark = dark brown
value-charred = charred
value-whole = whole
value-soaked = soaked
value-rinse = rinse
value-wash = wash
value-soak-then-wash = soak, then wash
value-clumped = clumped
value-pieces = in pieces
value-blended = blended
value-foam = whipped
value-dissolved = dissolved
value-intact = intact
value-removed = removed
value-open = open
value-soil = soiled
value-wet = wet
value-coated = coated
value-dry = dry
value-frozen = frozen
value-chilled = chilled
value-room = at room temperature
value-warm = warm
value-hot = hot
value-boiling = boiling
