// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderShopping } from '../lib/shopping.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const dir = join(root, 'renderers', 'test', 'inputs');

test('an unstated amount is not stated in the shopping list, not to taste', () => {
  const stock = result(dir, ['--record', '--entry', 'stock', 'record.ozen']);
  assert.match(renderShopping(stock, new Phrases([stdPhrases()], { lang: 'ja' })), /^- 塩 分量の記載なし$/m);
  assert.match(renderShopping(stock, new Phrases([stdPhrases()], { lang: 'en' })), /^- salt, amount not stated$/m);
});
