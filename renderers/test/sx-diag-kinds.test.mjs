// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const changed = [
  { code: 'TYP035', name: 'traitArgumentIgnored', args: ['Noodle', '<x>'] },
];

const expected = {
  ja: [
    'Noodle は引数を宣言していないので、引数 <x> は読みません。引数を宣言した trait には、Allergen<…> のように山かっこで引数を書きます',
  ],
  en: [
    'The arguments <x> of Noodle are not read, since Noodle declares no parameters; a trait that declares them takes its arguments in angle brackets, as Allergen<…>',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the states and effects plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(changed.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
