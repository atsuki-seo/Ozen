// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { settingsSpec, renderSettings, settingsText } from '../lib/settings.mjs';
import { stdPhrases, typesResult } from './helpers.mjs';

test('the form has the field estimates, labelled in both languages', () => {
  const { types, definitions } = typesResult();
  const spec = settingsSpec(types, definitions);
  const field = spec.options.find((f) => f.name === 'estimates');
  assert.ok(field, 'the field estimates');
  assert.equal(field.input, 'select');
  assert.deepEqual(field.values, ['on', 'off']);
  assert.equal(field.default, 'on');
  const labels = { en: 'Estimates', ja: '推定' };
  for (const [lang, text] of Object.entries(labels)) {
    const html = renderSettings(spec, new Phrases([stdPhrases()], { lang }));
    assert.match(html, new RegExp(`<label for="o-estimates">${text}</label> <select id="o-estimates"`), lang);
  }
  assert.match(settingsText(spec, { 'o-estimates': 'off' }).options, /^ {2}estimates: off$/m);
  assert.doesNotMatch(settingsText(spec, { 'o-estimates': 'on' }).options, /estimates/);
});
