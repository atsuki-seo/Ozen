// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { ARG_KINDS, diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const added = [
  { code: 'EST013', name: 'shortHeating', args: ['simmer', 'Onion', '1 s', '480..900 s'] },
  { code: 'EST014', name: 'hazardWait', args: ['Chicken', '18000 s', '7200 s'] },
  { code: 'EST015', name: 'liquidBoilsAway', args: ['simmer', '15480 s', '3990..15450 s'] },
];

test('each diagnostic of the estimates models plan names the kinds of its arguments', () => {
  assert.deepEqual(ARG_KINDS.shortHeating, ['action', 'ingredient', 'duration', 'duration']);
  assert.deepEqual(ARG_KINDS.hazardWait, ['ingredient', 'duration', 'duration']);
  assert.deepEqual(ARG_KINDS.liquidBoilsAway, ['action', 'duration', 'duration']);
});

const expected = {
  ja: [
    '煮込むの 1 秒 は、推定で玉ねぎに火が通るまでの 8〜15 分 より短くなっています。長く加熱するか、中まで火が通ったかを確かめてください',
    '鶏肉を続けて 5 時間 置いており、推定で傷みやすい食材を置いておける 2 時間 を超えています。冷蔵しておくか、待ちを短くしてください',
    'ふたをせずに 258 分 煮込むと、推定で 3990〜15450 秒 しかもたない液体がなくなります。ふたをするか、液体を足すか、時間を短くしてください',
  ],
  en: [
    'simmer for 1 s is shorter than the 8–15 min that the onion needs by the estimates; heat it longer, or check that it is cooked through',
    'chicken waits 5 h in a row, longer than the 2 h that a hazardous food may wait by the estimates; keep it chilled, or shorten the wait',
    'simmer uncovered for 258 min boils its liquid away, which lasts 3990–15450 s by the estimates; cover the pot, add liquid, or shorten the time',
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the estimates models plan has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(added.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}
