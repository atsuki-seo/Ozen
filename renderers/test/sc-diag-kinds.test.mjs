// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const added = [
  { code: 'SAF008', name: 'safetyUnknown', args: ['Prok', 'NAM001'] },
  { code: 'SAF008', name: 'safetyUnknown', args: ['diners', 'NAM013'] },
];

test('each diagnostic of the plan of safety closed names the kinds of its arguments', () => {
  assert.deepEqual(added.filter((diag) => ARG_KINDS[diag.name]?.length !== diag.args.length), []);
  assert.deepEqual(ARG_KINDS.safetyUnknown, ['name', 'name']);
});

const expected = {
  ja: [
    'prok の安全を確かめられません（nam001 の誤りのため）。その誤りを直してください',
    'diners の安全を確かめられません（nam013 の誤りのため）。その誤りを直してください',
  ],
  en: [
    'The safety of prok cannot be checked because of the error nam001; fix that error',
    'The safety of diners cannot be checked because of the error nam013; fix that error',
  ],
};

const userNames = added.flatMap((diag) => ARG_KINDS[diag.name] ?? []).filter((kind) => kind === 'name').length;

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the plan of safety closed has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: userNames, errors: 0, unresolved: 0 });
  });
}
