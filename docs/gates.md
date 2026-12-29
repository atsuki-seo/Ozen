# The gates of Ozen

This is the maintainer's guide to the checks that run without being asked: the goals, the
hooks, CI and releases. [CONTRIBUTING.md](../CONTRIBUTING.md) is the short guide for a
pull request.

## The two tiers

A contributor's clone runs the lint goals at commit time and the push-class CI on a pull
request. The maintainer's clone, marked by `scripts/setup.sh --maintainer` (the git setting
`ozen.maintainer`, or `OZEN_MAINTAINER=1` for one command), adds the rules of the owner's
process:

- `G-REPO-SEPARATION`: an expected output and the implementation it follows are in separate
  commits; `G-REPO-RED-FIRST`: a new test fails before the commit that makes it pass. A
  pull request is squashed into one commit of `main`, so its own commits are not held to
  them. In CI they run on the pushes to `main` of `atsuki-seo/Ozen`, not on pull requests.
  Elsewhere `scripts/goals.sh` prints `goal ID: not run (the maintainer's rule)`.
  `G-REPO-RED-FIRST` reads the commits after the newer of the newest green push run of
  `ci.yml` and the newest `v*` tag before `HEAD`. It runs each new test first at the end of
  that range, and a test that does not pass there is `cannot run`, not red; a test that a
  later commit of the range removed is `gone`, neither run nor counted, and a renamed test is
  not a new one. A line that a commit adds to `tests/cli/flag-cases.tsv` is a new test of its
  own: it runs alone, as `tests/cli/flag-matrix.sh OZEN TABLE` with a table of that line; an
  `n/a` line and a line moved within the table are not new tests. A commit whose test cannot fail first is a line
  `SHA cannot fail first because REASON` of `scripts/red-first-exceptions.txt`, with the full
  SHA and a reason of at least 6 words.
  `scripts/check-red-first.sh --lint` (`G-REPO-EXCEPTIONS`, a lint goal of both tiers)
  refuses any other form and fails on a stale line: one whose commit adds no expectation or
  is an ancestor of the newest `v*` tag, so the commit after a release removes those lines.
- The owner's noreply address as the local `user.email`.
- The pre-commit limit on commits not pushed, and the pre-push check of red `main`.
- The plans: a plan in progress, its goals, and `scripts/goals.sh --push-local` and the CI
  runs at each phase gate.

## Goals

The goals, which check the repository as a whole, are the rows of
[ci/goals.tsv](../ci/goals.tsv), and `scripts/goals.sh GOAL-ID...` runs them
(`scripts/goals.sh --list` lists them). A row is one check of a goal:

```text
GOAL<TAB>GATES<TAB>TIER<TAB>TOOLS<TAB>COMMAND<TAB>PASS<TAB>PICK
```

- `GATES` says where the goal runs: `lint` (the pre-commit hook and the `agents` job, with the
  base tools only), `lint2` (the same, but it needs other tools: here a missing tool skips it,
  and CI runs it in the push-class job it also names), `prepush` (the pre-push hook, through
  `scripts/goals.sh --prepush`), a job of `ci/jobs.txt`, or `plan:PLAN-FILE` (a goal of a plan
  in progress, run by hand).
- `TIER` is `all` or `maintainer` (see the two tiers above).
- `TOOLS` is `-` or the tools the goal needs: commands that must run, `py:MODULE`,
  `file:PATH`, `env:NAME` (a variable that is set) or `pinned` (the toolchain of
  `toolchain.txt`). A goal with a missing tool fails, but under `--skip-missing` or for a
  `lint2` goal at commit time, where it is skipped; CI refuses skips.
- `COMMAND` runs from the repository root without a shell. A check passes when it exits 0 and
  its last line fully matches `PASS`, whose one group is a count of what it examined, at least
  1. On failure the runner prints the lines that match `PICK` (`-`: the first 40 lines), and
  under `--job` keeps the whole output in `out/goals/JOB/`.

The rows of one goal agree on gates, tier and tools, and run in order. A check that is more
than one command, such as a comparison of files or a count against a list, is a subcommand of
a checker in Python: `scripts/rules_repo.py`, `rules_docs.py`, `rules_core.py` or
`rules_build.py`, on `scripts/rulelib.py`. A subcommand ends with `NAME: N items, F failed`,
and its row passes on `^NAME: ([1-9][0-9]*) items, 0 failed$`. `N` sums the items its
primitives examined: `none` its count, `grep0` the files it read, `ge1` its number, `last` the
count its pattern captured, `eq` and `same` 1, `want` its argument `of` (1 unless given),
`exits0` 0. A subcommand that examined no item fails; `none` and `grep0` fail when nothing was
examined, `want` fails on `of=0`, and `eq` refuses a wanted 0. A `want` whose condition is true
on an empty collection (`all(…)`, a comprehension, `not NAME` of a list) gives `of=`, the
collection's size; `scripts/check-gates.py rules` (`G-REPO-RULES-COUNT`) refuses one without it.
`scripts/check-gates.py lists` (`G-REPO-SETUP`) checks the gates against `ci/jobs.txt` and the
workflows and refuses a row of a subcommand that wants another summary, and
`scripts/check-gates.py plans` (`G-REPO-NO-PLAN-DEPS`) that no gate reads a plan or a tag but
`v*`.

A plan is in progress while its item in the list of plans of `.rulesync/rules/overview.md`
ends with `In progress.`; its range starts at the commit recorded in its §9. When a plan ends,
its goals that keep a lasting rule become rows with a gate, the rest are removed, and its file
leaves `plans/` for a line in [plans/README.md](../plans/README.md), appended at the end of
its one table; `scripts/check-gates.py ended` (`G-REPO-PLANS-INDEX`) refuses a row outside
the table, a row of other than five cells, and a row whose file is still in `plans/`.

Locally the goals need only gcc, node and Python. The goals whose gates name a CI job need
the tools pinned for CI (CMake, clang, Swift, Java, Emscripten, Chrome), so they run in that
job. Elsewhere `scripts/goals.sh`
reads their result from CI: from the newest successful run of `ci.yml` that covers `HEAD`,
from the push run of `agents.yml` at `HEAD`, or from the newest release run; a goal whose
gates name more than one job passes only when each of them does. `--local`
runs them on this machine instead. In the same way, a self-test whose line in
`scripts/selftests.txt` names a job (`@gate`, `@wasm`) runs only in that job.

A line of `scripts/selftests.txt` is `CHECKER [!TOOL[,TOOL…]] [@JOB] [fast] COMMAND…`. The
field `!TOOL` names the tools the self-test needs beyond the base tools (`ozen-release` and
`ozen-wasm` stand for the files of those builds); `scripts/check-selftests.sh` skips a line
whose tool is missing or does not run (`skip: CHECKER (need TOOL)`), and in CI a skip is a
failure (but under `--push-local`, below). A `fast` self-test ends within 5 seconds; the pre-commit hook runs the fast
self-tests of the checkers whose files are staged. In the same way,
[scripts/cli-case-tools.txt](../scripts/cli-case-tools.txt) (`CASE<TAB>TOOL[,TOOL…]`) names the
tools of the CLI cases that need one, and `scripts/run-cli-tests.sh` skips those cases.

Before a push of a phase of work, `scripts/goals.sh --push-local` runs the push class here:
it makes a temporary worktree of `HEAD`, builds there without CMake (`scripts/build-configs.sh`)
each configuration of `scripts/core-configs.txt` whose compiler is present, runs every goal of a push-class job whose tools are
present, 8 at a time (`-j N`), and the self-tests of the `gate` and `wasm` jobs; before the
goals it runs the lint with the push range, which writes the file that `G-REPO-LINT-BUDGET`
reads. Each check and each self-test runs as in CI, with `GITHUB_ACTIONS=true`, `CI=true`,
`GITHUB_REPOSITORY=atsuki-seo/Ozen` and `GITHUB_EVENT_NAME=push`, and with `OZEN_MAINTAINER`
set to this clone's tier, so a contributor's clone still runs no maintainer-tier goal. It also
sets `OZEN_CI_SKIPS_OK=1`, with which `scripts/check-selftests.sh` and
`scripts/run-cli-tests.sh` let a skip for a missing tool pass; no workflow and no other script
of the gates sets it (`G-REPO-WORKFLOWS`), so in CI a skip still fails. The runner's own
choices (the tier, `--skip-missing`, the `lint2` goals of the lint) do not read those
variables. It ends with `push-local: N goals, P passed, F failed, S not run` and a
`not run:` line for each goal left out, a maintainer-tier goal in a contributor's clone
among them. `scripts/run-unit.sh` runs the unit tests of
`core/CMakeLists.txt` without CTest; `G-CORE-UNIT-LIST` keeps its list in step.

## Layers and tables

Each file of the core and the command belongs to a layer of
[scripts/layers.txt](../scripts/layers.txt) (see [core/README.md](../core/README.md#layers)).
`scripts/check-layers.py` (`G-CORE-LAYERS`) checks that a file uses only its own layer and
the layers to its left, with no file of exceptions. A new file of `core/src` or `cli/src` needs its
line in `scripts/layers.txt`. It also checks the parts of `struct sema` (`core/src/sema_int.h`): its
members are `pr`, `c` and the parts that `scripts/layers.txt` lists as `part:NAME<TAB>LAYER`, and
no other struct has a member of a part's name (rule `parts`); a file names no part of a layer to its
right, but in the initializer of `struct sema` (`reach`); and a file of the analysis, the schedule,
the output or the driver layer writes no member through a part of another layer, by an assignment, `++`, `--`, `&`, a
designated initializer or `ozni_table_push`, `ozni_table_truncate` or `ozni_table_at` (`write`). A function of the check reads
`est.on` only to set it from the options (`setting`) and takes no step record for writing with
`ozni_table_at` (`record`): the check makes the same records with the estimates on or off and never
changes one after it is pushed. `scripts/check-tables.py` (`G-CORE-TABLES`) compares the
tables of the core with the tables of the reference and the bindings that repeat them, and wants
each row of `core/src/fields.def` and `core/src/estimate_fields.def` to end with its identifier,
its owner with the dots as underscores and then its name (`ingredient_props_density`), given to
no other row.
`scripts/rules_core.py state` (`G-CORE-STATE`) keeps the states of a food in
`core/src/state.c`: each function of
[scripts/state-functions.txt](../scripts/state-functions.txt) is defined in `state.c` and in
no other file of the check that includes `sema_int.h`, the list marks one function, the
matcher, that matches a food against a type for a requirement and a result type alike, and no
function of a file of the check calls those parts but the matcher and its parts; no string
literal of a file of the check names a value argument of an axis of `stdlib/` (`"size"`,
`"time"`), since the core takes those names from the declaration of the axis (the name of a
food's property given to `ozni_sema_food_prop` is a field of `fields.def`, not such an
argument). `scripts/rules_core.py ledger` (`G-CORE-LEDGER`) keeps the ledger of amounts and
safety in `core/src/ledger.c`: each function of
[scripts/ledger-functions.txt](../scripts/ledger-functions.txt) is defined in `ledger.c` and
in no other file of the check that includes `sema_int.h`; the list marks the one function that
converts an amount to a volume and the one that converts it to a mass, and no other function
of a file of the check names `density` beside `LANG(Volume)`; and no function it marks as a
check of `undercooked` or `lightlyCooked` names the lang item `Hazard`, which only the function
of the default of `minDoneness` reads. Both read the files of the check from
`scripts/layers.txt`, which must list `state.c` and `ledger.c` among them.
`scripts/rules_docs.py min-doneness-table` (`G-STD-MIN-DONENESS-TABLE`) compares the table of
`minDoneness` in `stdlib/README.md` with the values `stdlib/prelude.ozen` writes, both ways.
`scripts/rules_docs.py hazard-heating` (`G-STD-HAZARD-HEATING`) reads the text of `stdlib/*.ozen`
and `estimates/*.ozen`, with no build: each `ingredient` of the std whose traits include `Hazard`,
written or through the ancestors of a `trait`, has an `extend ingredient` of the estimates whose
`heating` names an action with a field; a `dirt` or an `alias` is no ingredient, and the lint has
no list of exceptions.
`scripts/rules_docs.py estimates-docs` (`G-DOCS-ESTIMATES`) wants one row of the table of
`reference/estimates.md` for each live code of `EST`, with its name, and none for another code,
and each `property` of `estimates/prelude.ozen` named in `reference/estimates.md` and
`estimates/README.md`. `scripts/rules_docs.py one-place-names` (`G-DOCS-ONE-PLACE`) keeps the
documents to the names the code holds: the reserved words of `core/src/lex.c` are those of the
section "Reserved words" of `reference/language.md`, both ways; `cli/README.md` names each flag
that the usage lists from `cli/src/flags.def`, and each value of `core/src/emit.def` on one line with its
JSON key; `renderers/README.md` names each value of `--kind`; each `@NAME` of
`reference/language.md` is a built-in annotation or a `property` of `std`, the estimates or an
example of the file; and a row of its table of annotations names no target that
`core/src/annotations.def` does not give the annotation. `scripts/rules_docs.py
one-place-concept`, its second row, keeps [docs/concept.md](concept.md) to reasons and
checked examples: no table, no fence but `` ```ozen `` and `` ```text ``, each `ozen` block
followed by its output, which a row of `G-DOCS-EXAMPLES` runs, and no diagnostic code outside a
`text` block; and `estimates/README.md` names no diagnostic code. `scripts/rules_docs.py links`
(`G-DOCS-LINKS`) wants each link of the READMEs, `CONTRIBUTING.md`, `docs/*.md` and
`reference/*.md` to reach a tracked file, and its anchor a heading of that file.

The command's flags, its commands and the arguments `render` passes to the renderer are the
rows of one registry, `cli/src/flags.def`, which `scripts/cli_flags.py` reads for every script.
A flag's row lists the commands that read it, and a row `OZEN_FORM` the formats in which a
command reads it (`check` reads `--emit` with JSON only); the command refuses a flag outside
them before anything runs. The comparison tools take from the registry the flags that take a
value, and give each run only the flags its command reads in its format
(`cli_flags.kept_argv`), so a context's flag does not reach a path that would refuse it.
`scripts/check-cli-flags.py` (`G-CLI-FLAGS`, a lint goal) wants, for every flag, a line of
`tests/cli/flag-cases.tsv` for each of four aspects: `twice` (the flag given twice), `empty`
(a value that names nothing), `unknown` (a value that names nothing known) and `unread` (a command that does not read the flag). A line is a case,
`FLAG<TAB>ASPECT<TAB>ARGS<TAB>STATUS<TAB>MESSAGE`, or `FLAG<TAB>ASPECT<TAB>n/a: REASON` when
the aspect cannot occur; it names the flag by its long form, and a case gives the flag in its
arguments. The lint also wants no flag written as a string in `cli/src/*.c`, the role sets of
the comparison tools (an upper-case name bound to a set, tuple or list of strings) and the
passed flags of `scripts/run-golden.sh` to name registry flags only, a line of the usage for
every command row and the reverse, and every renderer argument a key of `renderers/cli.mjs`;
it prints how many `n/a` lines give each reason. `tests/cli/flag-matrix.sh`, a case of
`G-CLI-TESTS`, runs each case in a project of its own, a package with one recipe, and wants
its exit status and a first line of its output that matches `MESSAGE`, a regular expression;
then it gives each flag to every command its row does not list and wants the refusal
`cli: FLAG applies to …` with exit 2 and the folder unchanged.

A change that must not change any output, such as a move between files, is checked with
`scripts/compare-outputs.py`: `scripts/build-plain.sh REV DIR` builds the command of a
commit without CMake, and the script runs two builds on the inputs it is given, in every
context and output path, and compares their outputs. A change that is meant to change some
outputs lists them in a file given with `--changed`, one `CONTEXT | PATH | REASON` per line,
where `*` as the context or as the path stands for every one; the exact line is taken first, then
`* | PATH`, then `CONTEXT | *`, then `* | *`. A run that differs counts only for the line taken, and
a line that no run counts for is reported as stale, so a `CONTEXT | *` whose runs all differ by a
narrower line is stale too. A reason that begins with `info-only CODES:` (codes separated by commas) accepts
the output only when the second build adds infos of those codes and changes nothing else, the
counts of the summary included; when every code is of the analysis layer by `--layers` (by default
`core/src/diag_layers.def` beside the script), a text output may also gain one line `estimates
version=… sources=…` beside the added infos, since the CLI prints it whenever a code of the
estimates is reported; a changed line, or one added with no info, is still a difference. A reason that begins with `except REGEX: ` (the regular
expression ends at the first colon followed by a space) accepts the output only when removing
every match of `REGEX` from the second build's stdout, stderr and each file it writes gives the
first build's exactly, with the same exit status and the same files; a pattern that does not
compile stops the comparison with the line's number, and a pattern that matches the empty text
(`.*`) or may consume a line break (`\s`, `[^a]`, `(?s).`) is a bad line, since it could remove
more than the text the line names. A reason that begins with `mask REGEX: ` removes every match
of `REGEX` from both builds' outputs, each part but the exit status, and accepts the output only
when they are then equal, with the same exit status and the same files; it masks text that moves
without changing, such as the numbers of a span of `stdlib/prelude.ozen`, and its pattern follows
`except`'s rules. A reason that begins with `same-diff: ` accepts the runs the line takes only when
each has the same difference as the first of them, in the order of context and then path whatever
`--jobs` is: for each part, the exit status included, the same lines removed and the same lines
added, counted as multisets; `mask REGEX: same-diff: REASON` masks both outputs first, so a removed
definition of the std that moves the spans after it is one difference in every context, and a run
that the mask makes equal, with the same exit status, is accepted and is neither compared nor
the first, so a context that prints only the moved spans passes beside one that prints the removed
definition. A run that
such a line takes and refuses is reported as differing, not passed on to a wider line. A line of
the context `*` (`* | *` included) needs one of these four rules, and with a plain reason it is a
bad line, since a plain reason accepts any difference of every run of its path; plain reasons stay
for `CONTEXT | *` and exact lines. A key, the context and the path, written twice is a bad line. A
bad line fails the comparison. The summary ends with the share of the runs allowed,
`compare: N contexts, M runs, D differ, K allowed, S stale, P% allowed`, `P` to one decimal. When the inputs themselves change between the two commits,
`--base-inputs DIR` runs the first build on the inputs under `DIR` (a worktree of the first
commit) and the second on those of the working tree, paired by their path: an input that is
only in the working tree is run by both builds on that copy, and one that is only under `DIR`
is reported as `removed` unless a line of `--changed` names it as its context.
The paths `check.estimates-off`, `check.json.estimates-off`, `check.record.estimates-off`,
`build.estimates-off`, `debug.ir.estimates-off` and `debug.schedule.estimates-off` run each
context with `--estimates off`, and `bundle.estimates-off` runs `bundle --estimates off` in each
package, so a change of the estimates can be shown to leave the outputs without them as they
were.
`scripts/build-plain.sh --estimates DIR REV OUT` embeds the `.ozen` files of `DIR`
instead of the package `estimates` of `REV`.

`scripts/check-estimates-layer.py` (`G-API-ESTIMATES-LAYER`) checks that the estimates change
only `ASM010`, the codes of `EST` and the times: it compares each input with the estimates on
and off, and with `--variant NAME=OZEN` with a program built with other data. `--make-variants
DIR` writes the packages `empty`, `scaled`, `broken`, `no-properties` (without the estimates'
properties `riseTime`, `evaporationRate` and `waitLimit`), `typo-key` (a key of `riseTime` misspelled) and
`no-names` (without the names the package declares: its enums, properties and sources but
`provisional`, each citation of a dropped source made `provisional`) for those programs, and
`--blank-input` compares each input with a copy whose estimates sections are blanked; an input
is skipped there when a section holds a syntax error, a diagnostic at an annotation, or a key
written twice (`duplicateArgument`, NAM014), or when a field `estimates` is written beside an
estimates section, since blanking removes one of the two places although the text, not an
estimate, decides it. The comparison with a variant leaves out a diagnostic at an annotation inside an estimates section,
the estimates' own place, where what a `@source` names may change with the package. The goal also wants `ozen debug std-check` of the `broken` program to report its one
`EST008`, and of the `typo-key` program its one `EST003`, and `tests/golden/estimates/evaporation-uncovered.ozen`
checked to give `EST015` with the package and none with the `no-properties` and `no-names`
programs, which have no `evaporationRate`. The
codes that read a time are the lines of `core/src/diag_times.def`; the estimates may lower them
from a warning to an info, and the check reads the list from there.

Three goals keep the verdict of a run whole. `G-API-EMIT-SAME` (`scripts/check-emit-same.py`)
runs every `check` context of the golden tests with each value of `--emit` and each format, and
`build`, and wants the same exit code, status and diagnostics from all of them.
`G-CORE-UNKNOWNS` (`scripts/check-unknowns.py`) wants every place outside the analysis layer
that makes a value unknown to go through `ozni_sema_unknown`, which reports it, or to be a line
of [scripts/unknown-exceptions.txt](../scripts/unknown-exceptions.txt) with its reason.
`G-CORE-UNREAD-FIELDS` (`scripts/rules_core.py unread-fields`) wants every field of
`core/src/fields.def` and `core/src/estimate_fields.def` to be read by the core (its name is a
string literal of the core, or the identifier of a row of that name is named, as `OZNI_F_ID`,
`FIELD(ID)` or `EST_FIELD(ID)`), or to be a line of
[scripts/unread-fields.txt](../scripts/unread-fields.txt) with its reason.

`scripts/safety-sweep.py --ozen OZEN` checks that no error in the safety material makes a
safety judgement disappear while the run says `result ok`. A case is a `check` line of a golden
or a run of a sample whose output shows a judgement: a diagnostic of `SAF` but `SAF002`, an
`SCH006 washInserted`, or a cleaning task of a schedule. Each kind of `--list-kinds` (a type, a
trait, a field or a value misspelt, a std ingredient written again without its safety traits or
dirts, a syntax error elsewhere, a limit, a key written twice, `+` on foods, …) changes each
`.ozen` file of the case, `deps/` included, at most at its first two matches. Each mutant runs as
is, with every name it shows allowed, with every category it shows allowed and with every name
it shows warned (but `SAF` and `washInserted`, four rounds each), and is silent when a run ends
`result ok` with fewer of a judgement than its case; the cleaning tasks count by resource and
method, so a wash made a rinse is a loss. A mutant that loses a judgement only in runs that end
in an error is closed. A `SAF008` of a run as is must name a cause that the same output shows or
a `PKG015` of it stands for. A silent mutant outside the criterion is a line of
[scripts/safety-sweep-exceptions.txt](../scripts/safety-sweep-exceptions.txt)
(`CASE<TAB>KIND<TAB>REASON`); the sweep fails on a line that excuses nothing, and `--lint`
(`G-REPO-EXCEPTIONS`) on a line of another form, kind or case. `--kinds` runs the kinds named,
`shadow:dirt`, `shadow:trait`, `action-typo:leaves`, `name-typo:make` and `name-typo:plate` among
them, which are not in the default set. The sweep ends
`safety_sweep: N cases, M mutants, S silent, E excused, K closed`, and `G-CORE-SAFETY-SWEEP`
(the `checks` job) passes when no mutant is silent.

## Writing goals

- A new check is a row of `ci/goals.tsv`. When the command already ends in a summary line
  with a count, the row calls it; otherwise the check is a subcommand of a `rules_*.py`
  checker, with a case in its self-test that fails on one planted violation.
- The lines a rule excuses are a list of the rule's checker, `scripts/STEM.txt` (named
  `*-exceptions.txt`, `*-allow.txt` or `*-allowed.txt`), each line with its reason. The
  checker fails on a dead line, one that excuses nothing the rule examines, and its summary
  counts what the list excused (`K excused`); its self-test has a case `stale-STEM`. A new list
  is a key of `EXCEPTION_LISTS` in `scripts/check-gates.py`, with the goal that runs its
  checker at a lint, lint2 or CI gate, or, when it states a policy rather than excuses
  findings, a line of `POLICY_LISTS`; `scripts/check-gates.py exceptions`
  (`G-REPO-EXCEPTIONS`) refuses any other.
- `G-CORE-INCLUDES` (`scripts/rules_core.py includes`): `ozen_lib` gives its users no include
  folder but `core/include`, and no tracked build file (a CMake file, or a file of `scripts/`,
  `bindings/` or `.github/workflows/`) passes `core/src` as an include folder but
  `core/CMakeLists.txt`, `cli/CMakeLists.txt`, `scripts/build-configs.sh`,
  `scripts/build-plain.sh` and the `nofloat` check of `scripts/rules_core.py`, which compiles
  the core's files alone. A folder of sources to scan, as `ci.yml` passes `core/src` to
  `scripts/check-c23-subset.sh`, is not an include folder.
- `G-CORE-FIELD-NAMES` (`scripts/rules_core.py field-names`): no `.c` file of the check, the
  analysis, the schedule or the driver gives a field's name of `core/src/fields.def` or
  `core/src/estimate_fields.def` as a string literal to a field accessor or to a text comparison
  (`str_is`, `str_eq`, `ozni_strcmp`). The accessors take the row's identifier (`ozni_field_id`,
  so a misspelt field does not compile), and a function that takes any name is given
  `FIELD(ID)` or `EST_FIELD(ID)`. `lex.c` and `parse.c` compare the grammar's keywords and the
  output layer writes JSON keys, so they are not read; a diagnostic's argument is no such call.
- `G-CORE-WRITERS` (`scripts/rules_core.py writers`): one function writes a name as JSON,
  `ozni_out_json_name` of the output layer, and no other function of the output layer has its
  body once the names of its parameters and locals are replaced by their order of appearance.
  No file of `core/src` but `core/src/buf.c` turns an integer into decimal digits by hand (a
  function that stores `'0' + V % 10` and divides `V /= 10`): it calls `ozni_u64_digits`. A
  fraction's digits (`'0' + (frac / sc) % 10`) are another job and pass. Nor does any file but
  `core/src/buf.c` write a string's escape: a string literal that writes `\"`, `\\`, `\u` or a
  short escape such as `\n`, or a backslash given as a character (`{'\\', ch}`, `x[0] = '\\'`).
  A JSON string is written by `ozni_buf_json` (`\"`, `\\`, `\n`, `\t`, every other character
  below U+0020 as `\u00XX`), the text diagnostics' `args=[…]` and `fixes=[…]` included, and an
  Ozen string literal (`bundle`, `debug ast`) by `ozni_buf_ozen_string`. A comparison with
  `'\\'` or a `case '\\':` reads a backslash and passes.
- `G-CORE-SIZE` (`scripts/rules_core.py size`): no tracked `.c` file of `core/src` or `cli/src`
  is longer than 2,500 lines, with no list of exceptions. It prints the longest file and the
  longest function, so a file that nears the cap is seen before it fails.
- `G-CORE-BOUNDS` (`scripts/rules_core.py bounds`): no array of `core/src`, a parameter's
  included, is bounded by a literal above 8, with no list of exceptions. A larger array is
  bounded by a row's constant of `core/src/limits.def` (`OZNI_LV_actionParams`), whose guard
  reports the row's `MAC005` before the array overflows; by `OZNI_U64_DIGITS` of
  `core/src/buf.h`, for the decimal digits of a 64-bit integer; or it is a table that grows
  (`ozni_sema_array`, `ozni_table`). The lint ties an array to its row and no more: that a guard
  comes before each such array overflows is a golden's, and `G-CORE-LIMIT-PAIRS` proves one
  `MAC005` per row.
- The core calls no C library function but those of
  [scripts/core-libc-allowed.txt](../scripts/core-libc-allowed.txt) (`G-CORE-LIBC-CALLS` reads the
  sources, `G-CORE-PURE` the four libraries).
- A workflow step does not swallow a failure: no `continue-on-error`, `|| true`, `|| :`,
  `|| exit 0`, `|| echo`, `set +e` or `set +o pipefail`, and every workflow of
  `ci/jobs.txt` runs its steps in bash with pipefail. The call of `scripts/goals.sh --job JOB`
  is a line of its own. An exception that a job needs is a line of
  [scripts/workflow-exceptions.txt](../scripts/workflow-exceptions.txt) with its reason.

## Hooks and addresses

`scripts/setup.sh` turns on two hooks:

- pre-commit: the lint goals on a copy of the index, then the fast self-tests of the staged
  checkers. The lint ends with `lint: N goals, T ms`, the goals it ran and its wall time;
  when `T` exceeds the budget of 10000 ms (`OZEN_LINT_BUDGET_MS`), the hook prints a notice
  that names the fix, moving a goal to `lint2` or to CI, and lets the commit through. In the
  maintainer's clone it also stops a commit when more than 30 commits are
  not pushed (`OZEN_UNPUSHED_OK=1` lets one through). Fix what it reports; do not skip it.
- pre-push: for each pushed ref, the tree of the pushed commit, read into a temporary
  folder, checks the tools of `scripts/base-tools.txt` and runs `scripts/goals.sh --prepush`,
  the goals whose rows have the gate `prepush` (`G-REPO-NOREPLY`, `G-REPO-NO-THIRD-PARTY` and
  `G-REPO-PUBLIC`; the hook names none, and `--prepush` fails when no row has the gate), and
  [scripts/check-push-range.sh](../scripts/check-push-range.sh) reads the lines that every
  pushed commit adds and the commit messages. Neither reads the working tree or the index, so
  a fix that is not committed does not count. When the remote already has the branch, the
  hook also runs the goals of the `prepush` rows of the remote's `ci/goals.tsv`, and the
  range is checked with the `check-push-range.sh` and the lists of the remote's commit, so a
  push that drops a gate or weakens a list or its checker counts from the next push. For the
  maintainer's push to `main`, [scripts/check-ci-green.sh](../scripts/check-ci-green.sh) reads the newest
  push run that was not cancelled, and the newest scheduled or hand run of `ci.yml` on `main`,
  and the newest push run of `agents.yml` on `main`.
  A newest run that is still running is unknown, and the push stops. When one is red, the push
  goes through only with a commit that carries the trailer `CI-Fix: <id of the red run>`.
  Without an answer from `gh` it stops, unless `OZEN_CI_UNKNOWN_OK=1`.

No personal address is published. Every address of a commit, a tag, a tracked file or a
commit message, and the local `user.email`, must match a line of
[scripts/email-allowed.txt](../scripts/email-allowed.txt): the noreply address of any GitHub
account or GitHub App, addresses at `example.org` and `example.invalid`, the noreply addresses of
GitHub and of Claude's co-author line, and `cursoragent@cursor.com` on a Grok Build
co-author line. In the maintainer's clone `G-REPO-NOREPLY` also wants the
local `user.email` to be the owner's noreply address.

No personal path is published either. [scripts/personal-patterns.txt](../scripts/personal-patterns.txt)
lists the patterns of personal paths and names, such as a home folder, each with its reason
(`REGEX<TAB>REASON`). A pattern is an extended regular expression of literal characters and
bracket expressions only, which `grep -E` and Python read alike, written so that it matches no
line of the list (a bracket around one letter). `G-REPO-PUBLIC` fails when a tracked file other
than the list matches, and, with `OZEN_PUSH_RANGE` (the `agents` job), when a commit message of
the range matches; `check-push-range.sh` reports a matching added line or commit message as a
personal path. Both fail on an empty list or a pattern of another form.

## CI

[ci/jobs.txt](../ci/jobs.txt) lists every CI job with its workflow and its class. A push to
`main` and a pull request into `main` run the push-class jobs, unless they change only
`plans/`. The schedule-class jobs,
which are slow, run every Monday at 12:00 Asia/Tokyo (`0 3 * * 1` UTC), on a release tag (`v*`) and when the workflow is started
by hand; the push-class jobs run then too. The tag-class job runs on a release tag.

[`.github/workflows/ci.yml`](../.github/workflows/ci.yml):

- `linux` (push): the configurations of [scripts/core-configs.txt](../scripts/core-configs.txt) (`NAME<TAB>CC<TAB>STD`, the one list that the build scripts, the runner, `G-CORE-FLAGS` and the goals of the outputs read), the tests and the `linux` goals on Linux, and the digest of the outputs; `G-CORE-BUILD` wants `core-build: N configs of N listed, 0 failed`
- `oom-1`, `oom-2` (push): `G-CORE-OOM` on the sanitized gcc build, each on half of the golden inputs (`OZEN_OOM_SHARD`), so that together they run every input once
- `checks` (push): the goals that read the built CLI and the repository: the standard library, the samples, the renderers, the documents and the self-tests, and `G-CORE-PROPS`, which runs every property test of `tests/props` but the helper `irprops.py` (`scripts/run-props.sh`), so a new test needs no row
- `wasm` (push): the native and WebAssembly cores, compared with each other, and the renderer in a browser
- `determinism` (push): the same outputs of `samples`, run twice in each listed configuration, with `scripts/digest.sh --jobs` set to the runner's CPUs; the golden inputs are left out, since `G-CORE-GOLDEN` compares every run of them with its expected output in each configuration
- `gate` (push): the self-tests of the platform checks and of the release scripts, and `G-CORE-SPEED`: the newest `v*` tag in the history of `HEAD` that is not at `HEAD`, and `HEAD`, each built by `scripts/build-plain.sh` and run in a worktree of its own commit, time `build` in `samples/T1`, `check tests/golden/menus/output-contains.ozen` and `check` of a recipe of 80 chains (an onion peeled and sliced, simmered in two pots of 40) that the goal writes into a temporary folder, best of 5; each time of `HEAD` is at most 1.5 times the tag's plus 0.01 s, with the same exit status, and the recipe of 80 chains exits 0 on both builds. `--push-local` runs `G-CORE-SPEED` alone, after the other goals and the self-tests
- `tools` (push): the tool versions of every job that ran, against `toolchain.txt`
- `fuzz` (schedule): parse, typecheck and schedule for 600 seconds, bundle and kitchen for 1200 seconds
- `ios` (schedule): the XCFramework, called from Swift on macOS and on the iOS simulator
- `android` (schedule): the libraries, called through JNI on the Android emulator
- `platforms` (schedule): the digests of `ios` and `android` against that of `linux`, in the same run

[`.github/workflows/agents.yml`](../.github/workflows/agents.yml):

- `agents` (push): the addresses of every commit, the lint goals, run once, which write `HEAD`'s SHA and their last line to `out/goals/lint-time.txt`, where `G-REPO-LINT-BUDGET` reads their time and wants at most 22000 ms, a little above twice the commit-time budget to allow runner variance; the agent files against `.rulesync/`, and `G-REPO-SCHEDULE-AGE` (the maintainer's tier), which fails when the newest successful scheduled or hand run of `ci.yml` on `main` is more than 14 whole days old, when there is none, and when `gh` fails or answers something it cannot read; 14 days allow one missed Monday. When it fails, start the schedule class by hand (`gh workflow run ci.yml --ref main`, below)

The Cloud closed loop is [cloud-loop.md](cloud-loop.md). The automation prompts are [cloud-automations.md](cloud-automations.md). `G-REPO-CLOUD-WORK` (lint) reads [cloud-work.tsv](cloud-work.tsv) and fails when the file is empty, a required column is missing, a row is short, or a tracked file holds a Discord webhook URL. `scripts/cloud-observe.sh` reads the raw `gh` lists on each start. `scripts/cloud-lock.sh` keeps repair, the daily unit, and pull-request work from writing at the same time. `scripts/cloud-notify.sh` posts the heartbeat to Discord.

[`.github/workflows/release.yml`](../.github/workflows/release.yml):

- `publish` (tag): waits for the `ci.yml` run of the tag (`scripts/check-ci-green.sh --sha`) and goes on only when it succeeded, then the release with its checksums, then `G-REPO-RELEASE-PUBLISHED` on it

Every job of `ci.yml` and `agents.yml` ends with `scripts/check-clean-tree.sh`, which fails
when the job changed a tracked file or left an untracked one outside `out/`. To run every
job of `ci.yml`, the schedule class included, start it by hand:

```bash
gh workflow run ci.yml --ref main
```

A hand run or a scheduled run is never cancelled by another run; a push run is cancelled by
the next push. The goals step of each job and the steps after it run even when an earlier
step failed, and `platforms` runs when a job it needs failed, naming that job first
(`scripts/check-needs.py`). The input `fail_job` (`linux`, `checks-build`) of a hand run
makes that step fail on purpose, to see the jobs after it.

The [platform bindings](../bindings/README.md) describe what each platform job checks.

## Releases

A release is made from a version tag:

```bash
scripts/bump-version.sh 0.2.0
git commit -am "Release 0.2.0"
git tag v0.2.0
git push origin main v0.2.0
```

`scripts/bump-version.sh` changes `VERSION` and the version of `std` only; golden
expectations write the version as `{{STD_VERSION}}`. The package `estimates` has a version of
its own, raised by hand when a model or a value changes ([estimates/README.md](../estimates/README.md)); golden
expectations write it as `{{ESTIMATES_VERSION}}`, which `scripts/run-golden.sh` replaces with the `version` of
`estimates/package.ozen`, and `G-REPO-VERSION` refuses a literal one. `G-REPO-EST-VERSION`
(commit time) holds that version at the release commit: it compares the files with the newest `v*`
tag in `HEAD`'s history, and passes with no release prepared while `VERSION` is the tag's. When
`VERSION` differs, the version of the estimates must be greater than the tag's if a definition
changed, and the tag's if none did. The definitions are every `estimates/*.ozen` but `package.ozen`
and `sources.ozen`, a new file included, read without comments and `@source` annotations. A clone
with no `v*` tag fails it until the tags are fetched. A pushed `v*` tag runs
[`.github/workflows/release.yml`](../.github/workflows/release.yml): it checks the tag
against `VERSION`, packs the Linux, macOS and WebAssembly archives with
`scripts/make-release.sh`, runs each of them, and publishes them with `SHA256SUMS` on
GitHub Releases. Before it publishes, its `publish` job waits for the `ci.yml` run of the tag
(`scripts/check-ci-green.sh --wait`, in seconds). `G-REPO-WORKFLOWS` derives the wait from
`ci.yml`: it follows `needs` over the jobs that run on a `v*` tag (a job whose `if` does not is
left out) and takes the longest chain of their `timeout-minutes` (a job without one counts
GitHub's 360). The wait must be at least 60 times that chain plus 600 seconds for the queue,
and `publish`'s `timeout-minutes` at least the wait in minutes plus 10, so a job given a longer
timeout fails the goal until the wait grows with it.
