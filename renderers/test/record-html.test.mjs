// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderHtml } from '../lib/html.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const dir = join(root, 'renderers', 'test', 'inputs');
const html = (entry) =>
  renderHtml(result(dir, ['--record', '--entry', entry, '--options', 'today', 'record.ozen']), new Phrases([stdPhrases()], { lang: 'ja' }));

test('an unstated amount is written as not stated in the page', () => {
  const page = html('stock');
  assert.ok(page.includes('分量の記載なし'));
  assert.ok(!page.includes('適量'));
});

test('a dish whose time is not known has a time chart and shows SCH012', () => {
  const page = html('stock');
  assert.ok(page.includes('class="gantt"'));
  assert.ok(page.includes('煮込む の時間が分からないため、段取りでは時間を 0 として数えます'));
  assert.ok(html('tea').includes('class="gantt"'));
});
