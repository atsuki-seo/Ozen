// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { root, stdPhrases } from './helpers.mjs';

test('every diagnostic of the registry names the kinds of its arguments', () => {
  const registry = readFileSync(join(root, 'core', 'src', 'diag_codes.def'), 'utf8');
  const names = [...registry.matchAll(/^OZNI_DIAG\(\w+, \w+, (\w+),/gm)].map((m) => m[1]);
  assert.ok(names.length > 0);
  assert.deepEqual(names.filter((n) => !Object.hasOwn(ARG_KINDS, n)), []);
});

const added = [
  { code: 'TYP033', name: 'reversedRange', args: ['300..100 g'] },
  { code: 'TYP034', name: 'undeterminedValue', args: ['1/0 pcs'] },
  { code: 'TYP036', name: 'checkCode', args: ['MyOptions', 'none'] },
  { code: 'MAC005', name: 'internalLimit', args: ['diners', '64'] },
  { code: 'EST011', name: 'reversedData', args: ['heatUp', '4..2 min'] },
  { code: 'EST012', name: 'cutSizeKey', args: ['dice', '8 mm'] },
  { code: 'TYP037', name: 'checkForm', args: ['exact', '=='] },
];

const expected = {
  ja: [
    '範囲 300..100 g は大きい方から書かれています。小さい方を先に書きます',
    '1/0 pcs の値が決まりません（0 で割っているか、大きさが 0 より大きくない単位です）',
    'MyOptions の check は診断を指していません（none）。check には名前が要ります。--allow・--warn・--deny・@allow はその名前で選びます。番号も要ります。自分の型では 900〜999、std では登録された番号を書きます',
    'この入力は検査の内部の上限 diners（64）に達したため、結果は完全ではありません',
    '推定のデータの heatUp の範囲 4..2 min は大きい方から書かれているため、推定では使いません',
    '切り方ごとの大きさの鍵 dice は、1 度だけ書いた切り方ではありません。この大きさを読む推定はありません',
    'check exact には == は書けません。check は <、<=、>、>= で比べ、else warn、else info、else error で終わります。料理の check が読めるのは数、servings、mass、volume、mass(型) だけで、check が動くのは料理と Options を継ぐ型の中だけです',
  ],
  en: [
    'The range 300..100 g runs from high to low; write the smaller end first',
    'The value of 1/0 pcs cannot be determined (a division by zero, or a unit whose size is not above 0)',
    'The check in MyOptions names no diagnostic (none); a check needs a name, which --allow, --warn, --deny and @allow select, and a code: one of 900 to 999 in your own types, or a code of the registry in the std',
    'This input reaches the limit diners of 64 inside the checker, so the result is not complete',
    'The range 4..2 min of heatUp in the estimates runs from high to low, so the estimates do not use it',
    'The key dice of the sizes of cut styles is not a cut style written once; no estimate reads these sizes',
    'The check exact cannot use ==; a check compares with <, <=, > or >= and ends in else warn, else info or else error, a check of a dish reads only numbers, servings, mass, volume and mass(TYPE), and a check runs only in a dish or in a type that extends Options',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the judgment consistency plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
