// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { renderSchedule } from '../lib/schedule.mjs';
import { root, result, stdPhrases } from './helpers.mjs';

const inputs = join(root, 'renderers', 'test', 'inputs');

function schedule(lang) {
  return renderSchedule(result(inputs, ['--entry', 'softEgg', 'until.ozen']), new Phrases([stdPhrases()], { lang }));
}

test('an estimated time is a note of the schedule', () => {
  assert.match(schedule('ja'), /^## 注記\n(?:- .*\n)*- 煮込む の時間は、加熱の式で推定した 1〜2 分 です$/m);
  assert.match(schedule('en'), /^## Notes\n(?:- .*\n)*- The time of simmer is estimated as 1–2 min by the heating model$/m);
});
