// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const changed = [
  { code: 'TYP035', name: 'traitArgumentIgnored', args: ['Noodle', '<x>'] },
  { code: 'TYP038', name: 'effectMissing', args: ['fry'] },
  { code: 'TYP039', name: 'duplicateAction', args: ['mix', 'season'] },
];

const expected = {
  ja: [
    'Noodle は引数を宣言していないので、引数 <x> は読みません。引数を宣言した trait には、Allergen<…> のように山かっこで引数を書きます',
    '「炒める」は効果を宣言していません。出力で変わる軸も、2 つ以上の食材も、joins も、置き場所も、待つこともありません。出力で変わる状態か、waits: true を書きます',
    '「混ぜる」は「味つけする」と同じことを宣言しています（引数、出力、uses、leaves、印、variant が同じです）。「味つけする」を呼ぶか、時間を引数にします',
  ],
  en: [
    'The arguments <x> of Noodle are not read, since Noodle declares no parameters; a trait that declares them takes its arguments in angle brackets, as Allergen<…>',
    'fry declares no effect: its output changes no axis, it takes no two foods and joins none, it puts the food in no place, and it does not wait; write the state that its output changes, or waits: true',
    'mix declares what season declares: the same parameters, output, uses, leaves, marks and variants; call season, or take the time as a parameter',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the states and effects plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(changed.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
