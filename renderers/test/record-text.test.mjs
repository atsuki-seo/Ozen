// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderRecipe } from '../lib/recipe.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const dir = join(root, 'renderers', 'test', 'inputs');
const recipe = (lang) =>
  renderRecipe(result(dir, ['--record', '--entry', 'notes', 'record.ozen']), new Phrases([stdPhrases()], { lang }));

test('an unstated amount is written as not stated, not as to taste', () => {
  assert.match(recipe('ja'), /^- 油 分量の記載なし$/m);
  assert.match(recipe('en'), /^- oil, amount not stated$/m);
});

test('an unstated time is written as not stated, and no time of 0 appears', () => {
  assert.match(recipe('ja'), /^1\. 卵をボウルに割り入れ、強火で炒める（時間の記載なし）。$/m);
  assert.match(recipe('en'), /^1\. Crack egg into a bowl, then fry over high heat \(time not stated\)\.$/m);
  assert.doesNotMatch(recipe('ja'), /0 秒|0 s/);
  assert.doesNotMatch(recipe('en'), /0 s\b|0 sec/);
});

test('an unstated size, a vague time and an unstated heat leave their words out', () => {
  assert.match(recipe('ja'), /^2\. 玉ねぎの皮をむく、薄切りにする。$/m);
  assert.match(recipe('ja'), /^3\. 玉ねぎを油で味つけする、炒める。$/m);
  assert.match(recipe('en'), /^2\. Peel onion, then cut into slices\.$/m);
  assert.match(recipe('en'), /^3\. Season onion with oil, then fry\.$/m);
});

test('an end condition with an unknown time has no about part', () => {
  const ja = recipe('ja');
  assert.match(ja, /^5\. 豚肉が中まで火が通った状態になるまで弱火で煮る。$/m);
  assert.match(ja, /^7\. 米を透き通るまで中火で炒める。$/m);
  assert.match(ja, /^9\. じゃがいもをstickyまで弱火で煮る。$/m);
  assert.match(ja, /^10\. 牛乳を弱火で煮込む。$/m);
  assert.doesNotMatch(ja, /約/);
  const en = recipe('en');
  assert.match(en, /^5\. Simmer pork over low heat until pork is cooked through\.$/m);
  assert.match(en, /^7\. Fry rice over medium heat until translucent\.$/m);
  assert.match(en, /^9\. Simmer potato over low heat until sticky\.$/m);
  assert.match(en, /^10\. Simmer milk over low heat\.$/m);
  assert.doesNotMatch(en, /about/);
});

test('a vague size and a vague heat leave their words out', () => {
  assert.match(recipe('ja'), /^11\. にんじんの皮をむく、角切りにする。$/m);
  assert.match(recipe('ja'), /^12\. 牛肉を2 分炒める。$/m);
  assert.match(recipe('en'), /^11\. Peel carrot, then cut into dice\.$/m);
  assert.match(recipe('en'), /^12\. Fry beef for 2 min\.$/m);
});
