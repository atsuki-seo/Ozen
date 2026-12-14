// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderRecipe } from '../lib/recipe.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const inputs = join(root, 'renderers', 'test', 'inputs');

function recipe(lang, entry) {
  return renderRecipe(result(inputs, ['--entry', entry, 'until.ozen']), new Phrases([stdPhrases()], { lang }));
}

test('until is written as the stage the food reaches, with the estimated time', () => {
  assert.match(recipe('ja', 'softEgg'), /^2\. 卵が半熟になるまで弱火で煮る（約 1〜2 分）。$/m);
  assert.match(recipe('ja', 'goldenOnion'), /^\d\. 玉ねぎがきつね色になるまで中火で炒める（約 5 分）。$/m);
});

test('the subject of until in a mixture is its first ingredient below the stage', () => {
  assert.match(recipe('ja', 'eggSoup'), /^\d\. 溶き卵、水を、卵が半熟になるまで弱火で煮る（約 156〜300 秒）。$/m);
});

test('the parameter until of a signature is not an argument of the step', () => {
  const res = result(inputs, ['--entry', 'softEgg', 'until.ozen']);
  const simmer = res.definitions.definitions.find((d) => d.kind === 'action' && d.name === 'simmer');
  assert.deepEqual(simmer.params.at(-1), { name: 'until', type: { text: 'until doneness', name: 'until' }, default: null });
  const text = renderRecipe(res, new Phrases([stdPhrases()], { lang: 'en' }));
  assert.match(text, /^2\. Simmer beaten egg over low heat until egg is lightly cooked \(about 1–2 min\)\.$/m);
});

test('the English sentence says until the food reaches the stage', () => {
  assert.match(recipe('en', 'softEgg'), /^2\. Simmer beaten egg over low heat until egg is lightly cooked \(about 1–2 min\)\.$/m);
  assert.match(recipe('en', 'goldenOnion'), /^\d\. Fry onion over medium heat until onion is golden brown \(about 5 min\)\.$/m);
});
