// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const added = [
  { code: 'SAF006', name: 'lightlyCooked', args: ['Egg'] },
  { code: 'LIN006', name: 'unended', args: ['wakame', 'Wakame'] },
  { code: 'ASM011', name: 'volumeUnknown', args: ['Cabbage', 'SoupBowl'] },
];

test('each diagnostic of the ledger plan names the kinds of its arguments', () => {
  assert.deepEqual(added.filter((diag) => ARG_KINDS[diag.name]?.length !== diag.args.length), []);
});

const expected = {
  ja: [
    '卵は火が通りきっていません。出してよい火の通りには届いていますが、この加減で食べられる新鮮なものを使ってください',
    'wakame（わかめ）の行き先がありません。盛り付けるか、手順に使うか、保存するか、捨ててください',
    'キャベツの体積が分からないので、汁椀に収まるかはほかの食材だけで判断しています',
  ],
  en: [
    'The egg is lightly cooked: it is done enough to serve, but use one fresh enough to eat this way',
    'wakame (wakame) never ends: serve it, give it to a step, store it or discard it',
    'The volume of cabbage is not known, so whether the food fits in the soup bowl is judged from the other foods only',
  ],
};

const userNames = added.flatMap((diag) => ARG_KINDS[diag.name] ?? []).filter((kind) => kind === 'name').length;

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the ledger plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: userNames, errors: 0, unresolved: 0 });
  });
}
