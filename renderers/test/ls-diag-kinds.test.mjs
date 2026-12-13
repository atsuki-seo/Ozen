// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const added = [
  { code: 'SAF006', name: 'lightlyCooked', args: ['Egg'] },
];

test('each diagnostic of the ledger plan names the kinds of its arguments', () => {
  assert.deepEqual(added.filter((diag) => ARG_KINDS[diag.name]?.length !== diag.args.length), []);
});

const expected = {
  ja: [
    '卵は火が通りきっていません。minDoneness には届いているので出せますが、そのまま食べられる新鮮なものを使ってください',
  ],
  en: [
    'The egg is not cooked through: it reaches its minDoneness, so it may be served, but use one that is fresh and safe to eat so',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the ledger plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
