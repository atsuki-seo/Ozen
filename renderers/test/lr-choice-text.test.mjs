// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderHtml } from '../lib/html.mjs';
import { renderRecipe } from '../lib/recipe.mjs';
import { renderSchedule } from '../lib/schedule.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const names = {
  name: 'lunch',
  files: {
    ja: 'dish-lunch = ランチ\ndish-plain-rice = ごはん\n',
    en: 'dish-lunch = lunch\ndish-plain-rice = steamed rice\n',
  },
};
const lunch = () => result(join(root, 'renderers', 'test', 'inputs'),
  ['--entry', 'lunch', '--kitchen', 'home', '--options', 'today', 'lr-choice.ozen']);
const plated = (text, verb) => text.split('\n').filter((line) => line.includes(verb)).join('\n');

const cases = [
  { lang: 'ja', verb: '盛り付ける', made: /ごはん/, bought: /ナン/, rest: /レタス/, either: /ごはんかナン/ },
  { lang: 'en', verb: 'Plate ', made: /steamed rice/, bought: /naan/, rest: /lettuce/, either: /steamed rice or naan/ },
];

test('the schedule text plates both alternatives of a choice in each language', () => {
  for (const { lang, verb, made, bought, rest, either } of cases) {
    const ph = new Phrases([stdPhrases(), names], { lang });
    const lines = plated(renderSchedule(lunch(), ph), verb);
    assert.match(lines, made);
    assert.match(lines, bought);
    assert.match(lines, rest);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  }
});

test('the recipe text plates both alternatives of a choice in each language', () => {
  for (const { lang, verb, made, bought, rest, either } of cases) {
    const ph = new Phrases([stdPhrases(), names], { lang });
    const lines = plated(renderRecipe(lunch(), ph), verb);
    assert.match(lines, made);
    assert.match(lines, bought);
    assert.match(lines, rest);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  }
});

test('the alternatives of a choice are joined as alternatives in each language', () => {
  for (const { lang, verb, made, bought, rest, either } of cases) {
    const ph = new Phrases([stdPhrases(), names], { lang });
    assert.match(plated(renderRecipe(lunch(), ph), verb), either);
    assert.match(plated(renderSchedule(lunch(), ph), verb), either);
  }
});

test('the HTML steps and schedule table plate both alternatives of a choice in each language', () => {
  for (const { lang, verb, made, bought, rest, either } of cases) {
    const html = renderHtml(lunch(), new Phrases([stdPhrases(), names], { lang }));
    assert.equal(html.match(new RegExp(either.source, 'g'))?.length, 2);
  }
});
