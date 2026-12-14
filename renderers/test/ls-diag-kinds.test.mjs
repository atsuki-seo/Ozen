// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const added = [
  { code: 'SAF006', name: 'lightlyCooked', args: ['Egg'] },
  { code: 'SAF006', name: 'lightlyCooked', args: ['Potato'] },
  { code: 'LIN006', name: 'unended', args: ['wakame', 'Wakame'] },
  { code: 'ASM011', name: 'volumeUnknown', args: ['Cabbage', 'SoupBowl'] },
  { code: 'ASM011', name: 'volumeUnknown', args: ['Cabbage', 'Container'] },
  { code: 'SCH013', name: 'equipmentOverflow', args: ['Pot', '2000 ml', '300 ml'] },
  { code: 'TYP040', name: 'cutLarger', args: ['Onion', '300 mm', '70..100 mm'] },
  { code: 'SAF007', name: 'soilServed', args: ['Carrot'] },
];

test('each diagnostic of the ledger plan names the kinds of its arguments', () => {
  assert.deepEqual(added.filter((diag) => ARG_KINDS[diag.name]?.length !== diag.args.length), []);
});

const expected = {
  ja: [
    '卵は火が通りきっていません。この加減でも出せますが、中まで火を通さずに出すつもりかを確かめてください',
    'じゃがいもは火が通りきっていません。この加減でも出せますが、中まで火を通さずに出すつもりかを確かめてください',
    'wakame（わかめ）の行き先がありません。盛り付けるか、手順に使うか、保存するか、捨ててください',
    'キャベツの体積が分からないので、汁椀で読む体積には含めていません。器に収まるかはほかの食材だけで判断し、体積を読む料理の check は判断していません',
    'キャベツの体積が分からないので、容器で読む体積には含めていません。器に収まるかはほかの食材だけで判断し、体積を読む料理の check は判断していません',
    '鍋に入りきりません（300 ml に対して 2000 ml）。大きいものを使うか、分けて作ってください',
    '玉ねぎを 300 mm に切る指定が、丸ごとの大きさ（70..100 mm）より大きくなっています。切る大きさを確かめてください',
    'にんじんに土が付いたままです。洗うか皮をむいてから出してください',
  ],
  en: [
    'The egg is lightly cooked: it may be served this way, but it is not cooked through; serve it so only if you mean to',
    'The potato is lightly cooked: it may be served this way, but it is not cooked through; serve it so only if you mean to',
    'wakame (wakame) never ends: serve it, give it to a step, store it or discard it',
    'The volume of cabbage is not known, so the volume for the soup bowl is judged without it: the fit in a vessel from the other foods only, and a check of a dish that reads the volume not at all',
    'The volume of cabbage is not known, so the volume for the container is judged without it: the fit in a vessel from the other foods only, and a check of a dish that reads the volume not at all',
    'The food does not fit in the pot (2000 ml for 300 ml); use a larger one or cook it in batches',
    'The onion is cut to 300 mm, larger than the whole food (70..100 mm); check the size of the cut',
    'The carrot still has soil on it; wash or peel it before serving',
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
