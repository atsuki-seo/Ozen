// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const added = [
  { code: 'SAF008', name: 'safetyUnknown', args: ['Prok', 'NAM001'] },
  { code: 'SAF008', name: 'safetyUnknown', args: ['diners', 'NAM013'] },
  { code: 'PKG015', name: 'dependencyErrors', args: ['bakery', '3'] },
  { code: 'TYP043', name: 'foodArithmetic', args: ['+', 'Food'] },
];

test('each diagnostic of the plan of safety closed names the kinds of its arguments', () => {
  assert.deepEqual(added.filter((diag) => ARG_KINDS[diag.name]?.length !== diag.args.length), []);
  assert.deepEqual(ARG_KINDS.safetyUnknown, ['name', 'name']);
  assert.deepEqual(ARG_KINDS.dependencyErrors, ['name', 'value']);
  assert.deepEqual(ARG_KINDS.foodArithmetic, ['name', 'name']);
});

const expected = {
  ja: [
    'prok の安全を確かめられません（nam001 の誤りのため）。その誤りを直してください',
    'diners の安全を確かめられません（nam013 の誤りのため）。その誤りを直してください',
    'パッケージ bakery に誤りが 3 件あります。そのフォルダで ozen check を実行して、単独で確かめてください',
    '+ では食材を合わせられません。mix([a, b]) などの動作を使ってください',
  ],
  en: [
    'The safety of prok cannot be checked because of the error nam001; fix that error',
    'The safety of diners cannot be checked because of the error nam013; fix that error',
    'The package bakery has 3 errors; check it on its own (ozen check in its folder)',
    '+ does not combine foods; use mix([a, b]) or another action',
  ],
};

const userWords = added.flatMap((diag) => ARG_KINDS[diag.name] ?? []).filter((kind) => kind === 'name' || kind === 'value').length;

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the plan of safety closed has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: userWords, errors: 0, unresolved: 0 });
  });
}
