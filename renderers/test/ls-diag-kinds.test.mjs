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
    '卵は火が通りきっていません。出してよい火の通りには届いていますが、この加減で食べられる新鮮なものを使ってください',
  ],
  en: [
    'The egg is lightly cooked: it is done enough to serve, but use one fresh enough to eat this way',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the ledger plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
