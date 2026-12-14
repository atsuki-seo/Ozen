// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const cases = [
  { code: 'TYP042', name: 'serveTemperature', args: ['salad', 'chilled', 'room', 'food'] },
  { code: 'TYP042', name: 'serveTemperature', args: ['salad', 'chilled', 'warm', 'food'] },
  { code: 'TYP042', name: 'serveTemperature', args: ['salad', 'chilled', 'frozen', 'annotation'] },
  { code: 'TYP042', name: 'serveTemperature', args: ['salad', 'frozen', 'warm', 'annotation'] },
];

const expected = {
  ja: [
    'saladは冷蔵で出す料理ですが、温度が「常温」の食材が入っています。盛り付ける前に冷やすか凍らせてください',
    'saladは冷蔵で出す料理ですが、温度が「温かい」の食材が入っています。盛り付ける前に冷やすか凍らせてください',
    'saladは冷蔵で出す料理ですが、盛り付けの注記は「冷凍」で置くように書かれています。注記を外すか、料理に合う注記にしてください',
    'saladは冷凍で出す料理ですが、盛り付けの注記は「温かい」で置くように書かれています。注記を外すか、料理に合う注記にしてください',
  ],
  en: [
    'salad is to be served chilled by its dish, but a food in it is at room temperature; chill or freeze it before plating',
    'salad is to be served chilled by its dish, but a food in it is warm; chill or freeze it before plating',
    'salad is to be served chilled by its dish, but an annotation of its plate holds it frozen; remove the annotation, or write the one that agrees with the dish',
    'salad is to be served frozen by its dish, but an annotation of its plate holds it warm; remove the annotation, or write the one that agrees with the dish',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`serveTemperature tells a food above the dish's temperature from a plate's annotation in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(cases.map((diag) => diagText(ph, diag)), expected[lang]);
  });
}
