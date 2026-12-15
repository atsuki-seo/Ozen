# The vocabulary table

The vocabulary table ([`spec/vocab/`](vocab/)`*.yaml`) holds the standard vocabulary of
Ozen before the core exists: dimensions, units, state axes, traits, ingredients with
parts, aliases, actions with their requirements and effects, capabilities and equipment
kinds, dirt and washing rules, vessels, and the provenance of every value.

## Checks

It is checked by [`tools/vocabcheck/`](../tools/vocabcheck/) (Python 3 with PyYAML and
jsonschema):

```
python3 tools/vocabcheck/vocabcheck.py schema       # shape of the 11 files (JSON Schema)
python3 tools/vocabcheck/vocabcheck.py check        # references, names, units, rules
python3 tools/vocabcheck/vocabcheck.py lists spec/coverage/concept-lists.yaml spec/coverage/concept-relations.yaml
python3 tools/vocabcheck/vocabcheck.py sample spec/samples/curryRice.yaml
python3 tools/vocabcheck/sources.py spec/vocab spec/sources/search-log.yaml
```

`sample` type-checks the curry-and-rice sample on the table (states, linear use, safety,
vessels) and compares the result with the expectations in the sample.

## Frozen

The table is not part of the language, so it is frozen with what checks it:
`spec/vocab/`, `spec/schema/`, `spec/fixtures/`, `spec/samples/`, `spec/notes/`,
`tools/vocabcheck/`, `tools/fct/`, `tools/std-from-vocab/` and `data/mext-fct-2023/`.
[`scripts/vocab-frozen.txt`](../scripts/vocab-frozen.txt) holds `git ls-files -s` of these
folders after a first line `ran N skipped K`, the unit tests under `tools/` that run and
that skip without the workbook. `G-VOCAB-FROZEN` compares the manifest with the tree on
every commit, and `G-VOCAB-CHECK` runs the checks above and the unit tests in CI. A
deliberate change to a frozen file updates `scripts/vocab-frozen.txt` in the same commit.
`spec/coverage/` and `spec/sources/` are not frozen.

## Sources

Refuse rates come from the Standard Tables of Food Composition in Japan
([`data/mext-fct-2023/`](../data/mext-fct-2023/), re-extracted with
`tools/fct/extract.py --check --xlsx <file>`). Values without a primary source are
provisional ranges, and [`spec/sources/search-log.yaml`](sources/search-log.yaml)
records the search for each of them. A primary source, or a cooking guide that a
government, a public body or a university publishes (a source of the kind `guide`), replaces a
provisional range when its quote holds the value's numbers; a calculation (a source of the kind
`calculation`) does when its `basis`, the sentence of the calculation, holds them. A search's `reason` is written in
English, and `tools/stdcheck/sources.py` refuses one that is not; its queries and consulted
titles stay as they were typed and read.

[`spec/notes/prior-work.md`](notes/prior-work.md) maps the models of four papers to
Ozen.
