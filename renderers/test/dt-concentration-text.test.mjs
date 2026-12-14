// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const cases = [
  { code: 'TYP041', name: 'concentrationMismatch', args: ['soup', 'Salt', '0.5..1.2 %', '31.579..35.367 %', 'definite'] },
  { code: 'TYP041', name: 'concentrationMismatch', args: ['soup', 'Salt', '0.5..1.2 %', '0.459..0.544 %', 'possible'] },
];

const expected = {
  ja: [
    'soupの塩の重さの割合は 31.579..35.367 % で、料理の 0.5..1.2 % に収まりません。分量か範囲を見直してください',
    'soupの塩の重さの割合は 0.459..0.544 % で、料理の 0.5..1.2 % に収まらないかもしれません。分量の幅を狭めるか、範囲を広げてください',
  ],
  en: [
    "In soup, the share of salt by mass is 31.579..35.367 %, not within the dish's 0.5..1.2 %; change the amounts or the range",
    "In soup, the share of salt by mass is 0.459..0.544 %, which may fall outside the dish's 0.5..1.2 %; narrow the amounts, or widen the range",
  ],
};

for (const lang of ['ja', 'en']) {
  test(`concentrationMismatch tells a possible violation from a definite one in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(cases.map((diag) => diagText(ph, diag)), expected[lang]);
  });
}
