# The coverage lists and the sources of the standard library

`spec/` holds what the standard library `std` is checked against: the lists of what it
must define, and the record of where its values come from.

The comparison with prior work, and the elements of four papers' models that Ozen has no
counterpart for, are in [docs/prior-work.md](../docs/prior-work.md).

## Coverage lists

[`spec/coverage/`](coverage/) lists the concepts the std must define and the relations
between them. `concept-lists.yaml` and `concept-relations.yaml` hold those of the
language's design; `std-lists.yaml` and `std-relations.yaml` hold those the std has
beyond them. `tools/stdcheck/lists.py` compares the lists with the definitions that
`ozen debug definitions` prints (`G-STD-LISTS`): each listed concept is defined, with the
listed values and relations, and each definition of the std is listed.

## Sources

Refuse rates come from the Standard Tables of Food Composition in Japan
([`data/mext-fct-2023/`](../data/mext-fct-2023/)); `tools/stdcheck/static.py` checks that
each food number the std cites is a row of its `refuse.csv` (`G-STD-STATIC`). Values
without a primary source are provisional ranges, and
[`spec/sources/search-log.yaml`](sources/search-log.yaml) records the search for each of
them. A primary source, or a cooking guide that a government, a public body or a
university publishes (a source of the kind `guide`), replaces a provisional range when its
quote holds the value's numbers; a calculation (a source of the kind `calculation`) does
when its `basis`, the sentence of the calculation, holds them. A search's `reason` is
written in English, and `tools/stdcheck/sources.py` refuses one that is not; its queries
and consulted titles stay as they were typed and read.
