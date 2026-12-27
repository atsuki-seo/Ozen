# Compatibility

This page is the compatibility promise of Ozen while the version is `0.y.z`.
The current version is in [`VERSION`](../VERSION).

## What stays stable in a patch

A change of `z` in `0.y.z` keeps:

- the grammar of a recipe, a menu, a kitchen and the standard library, as
  [`core/grammar.ebnf`](../core/grammar.ebnf) writes it;
- every diagnostic code and its name, as [`core/src/diag_codes.def`](../core/src/diag_codes.def)
  lists them; a retired code stays listed in
  [`core/src/diag_retired.def`](../core/src/diag_retired.def);
- the result JSON `schemaVersion` (now 3) and the fields that
  [`schemas/result.schema.json`](../schemas/result.schema.json) requires;
- the bundle format that `ozen bundle` writes and `ozen unbundle` reads.

A patch may add a diagnostic, a field that a reader may ignore, or a standard-library
name. It does not remove a code, rename a code, or change the meaning of a written
recipe that the previous patch accepted.

## What a minor version may change

A change of `y` in `0.y.z` may change the grammar, a diagnostic, the JSON schema or
the bundle format. The release notes name each such change. A recipe written for
`0.y` is not promised to check under `0.(y+1)` without an edit.

## What is not promised

Taste, the best heating time, evaporation and the order of independent steps are
outside the language. Estimates may change their models and their codes of `EST`
without a change of `y`. The text of a diagnostic message may change when the
phrases change; the code and the name stay.

## How to rely on this

Pin the `ozen` version that checked the recipe. `ozen check --format json` reports
`ozenVersion` and `schemaVersion`. `ozen bundle` records the `std` version it used.
A later `ozen` of the same `0.y` accepts the same source, the same JSON fields and
the same bundle.
