// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderSchedule } from '../lib/schedule.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const dir = join(root, 'renderers', 'test', 'inputs');

test('a dish without a schedule prints the text of SCH012 and no table', () => {
  const stock = result(dir, ['--record', '--entry', 'stock', 'record.ozen']);
  assert.equal(renderSchedule(stock, new Phrases([stdPhrases()], { lang: 'ja' })),
    '# stockの段取り表\n\n煮込む の時間が分からないため、この料理の段取りは作りません\n');
  assert.equal(renderSchedule(stock, new Phrases([stdPhrases()], { lang: 'en' })),
    '# Schedule for stock\n\nthe time of simmer is not known, so this dish has no schedule\n');
});

test('a dish with a schedule in the same file still gets its table', () => {
  const tea = result(dir, ['--record', '--entry', 'tea', '--options', 'today', 'record.ozen']);
  assert.match(renderSchedule(tea, new Phrases([stdPhrases()], { lang: 'en' })), /^0:03 Plate water\. \(cook 1\)$/m);
});
