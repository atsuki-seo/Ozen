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
  { code: 'TYP035', name: 'traitArgumentIgnored', args: ['Allergen', '<wheat>'] },
  { code: 'TYP036', name: 'checkCode', args: ['MyOptions', 'none'] },
  { code: 'MAC005', name: 'internalLimit', args: ['diners', '64'] },
];

const expected = {
  ja: [
    '範囲 300..100 g は大きい方から書かれています。小さい方を先に書きます',
    '1/0 pcs の値が決まりません（0 で割っているか、大きさが 0 より大きくない単位です）',
    'Allergen の引数 <wheat> はここでは読みません。trait の引数は Allergen(…) のように丸かっこで書きます',
    'MyOptions の check は診断を指していません（none）。check には番号が要ります。自分の型では 900〜999、std では登録された番号を書きます',
    'この入力は検査の内部の上限 diners（64）に達したため、結果は完全ではありません',
  ],
  en: [
    'The range 300..100 g runs from high to low; write the smaller end first',
    'The value of 1/0 pcs cannot be determined (a division by zero, or a unit whose size is not above 0)',
    'The arguments <wheat> of Allergen are not read here; give the arguments of a trait in parentheses, as Allergen(…)',
    'The check in MyOptions names no diagnostic (none); a check needs a code: one of 900 to 999 in your own types, or a code of the registry in the std',
    'This input reaches the limit diners of 64 inside the checker, so the result is not complete',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the judgment consistency plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
