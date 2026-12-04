// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderRecipe } from '../lib/recipe.mjs';
import { renderSchedule } from '../lib/schedule.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const names = {
  name: 'lunch',
  files: {
    ja: 'dish-lunch = ランチ\ndish-miso-soup = 味噌汁\ndish-tomato-salad = トマトサラダ\n',
    en: 'dish-lunch = lunch\ndish-miso-soup = miso soup\ndish-tomato-salad = tomato salad\n',
  },
};
const lunch = () => result(join(root, 'renderers', 'test', 'inputs'), ['--entry', 'lunch', '--kitchen', 'home', 'lr-dish-label.ozen']);
const phrases = (lang) => new Phrases([stdPhrases(), names], { lang });

test('the recipe text names each plated dish by the name of its recipe', () => {
  const ja = renderRecipe(lunch(), phrases('ja'));
  assert.match(ja, /^\d+\. 味噌汁を盛り付ける。$/m);
  assert.match(ja, /^\d+\. トマトサラダ、ナンを盛り付ける。$/m);
  const en = renderRecipe(lunch(), phrases('en'));
  assert.match(en, /^\d+\. Plate miso soup\.$/m);
  assert.match(en, /^\d+\. Plate tomato salad, naan\.$/m);
});

test('the schedule text names each plated dish by the name of its recipe', () => {
  const ja = renderSchedule(lunch(), phrases('ja'));
  assert.match(ja, /^\d+:\d\d〜 味噌汁を盛り付ける。（1人目）$/m);
  assert.match(ja, /^\d+:\d\d〜 トマトサラダ、ナンを盛り付ける。（1人目）$/m);
  const en = renderSchedule(lunch(), phrases('en'));
  assert.match(en, /^\d+:\d\d Plate miso soup\. \(cook 1\)$/m);
  assert.match(en, /^\d+:\d\d Plate tomato salad, naan\. \(cook 1\)$/m);
});
