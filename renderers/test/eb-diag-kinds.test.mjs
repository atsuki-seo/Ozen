// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const added = [
  { code: 'EST016', name: 'heatingNotJudged', args: ['simmer', 'Tofu', 'done'] },
  { code: 'EST016', name: 'heatingNotJudged', args: ['parboil', 'Chicken', 'par'] },
];

test('the info of a heating step not judged names the kinds of its arguments', () => {
  assert.deepEqual(ARG_KINDS.heatingNotJudged, ['action', 'ingredient', 'value']);
});

const expected = {
  ja: [
    '煮込むの時間は、推定に豆腐を「火が通った」にする加熱のデータがないため、推定と照らし合わせていません。中まで火が通ったかを確かめてください',
    '下ゆでするの時間は、推定に鶏肉を「半ば火が通った」にする加熱のデータがないため、推定と照らし合わせていません。中まで火が通ったかを確かめてください',
  ],
  en: [
    'simmer is not checked against the estimates for tofu at cooked through, for which they have no heating data; check that it is cooked through',
    'parboil is not checked against the estimates for chicken at lightly cooked, for which they have no heating data; check that it is cooked through',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`the info of a heating step not judged has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
