// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderSchedule } from '../lib/schedule.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const dir = join(root, 'renderers', 'test', 'inputs');

test('a dish whose time is not known gets a schedule and the note of SCH012', () => {
  const stock = result(dir, ['--record', '--entry', 'stock', 'record.ozen']);
  const ja = renderSchedule(stock, new Phrases([stdPhrases()], { lang: 'ja' }));
  assert.match(ja, /^0:00〜 だし、塩を混ぜる。/m);
  assert.match(ja, /^- 煮込む の時間が分からないため、段取りでは時間を 0 として数えます$/m);
  const en = renderSchedule(stock, new Phrases([stdPhrases()], { lang: 'en' }));
  assert.match(en, /^- the time of simmer is not known, so the schedule counts it as no time$/m);
});

test('a dish with a schedule in the same file still gets its table', () => {
  const tea = result(dir, ['--record', '--entry', 'tea', '--options', 'today', 'record.ozen']);
  assert.match(renderSchedule(tea, new Phrases([stdPhrases()], { lang: 'en' })), /^0:03 Plate dashi\. \(cook 1\)$/m);
});
