// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtempSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { Phrases } from '../lib/phrases.mjs';
import { settingsSpec, renderSettings, settingsText } from '../lib/settings.mjs';
import { root, ozen, stdPhrases, typesResult } from './helpers.mjs';

const defaults = ['Peeler', 'MixingBowl', 'Colander', 'CookingChopsticks', 'Ladle', 'Whisk', 'MeasuringSpoon'];

test('the form lists the small tools of the kitchen, the defaults checked', () => {
  const { types, definitions } = typesResult();
  const html = renderSettings(settingsSpec(types, definitions), new Phrases([stdPhrases()], { lang: 'en' }));
  for (const tool of types.equipment.filter((e) => e.category === 'tool').map((e) => e.kind)) {
    const box = new RegExp(`<input type="checkbox" id="k-smallTools-${tool}" name="k-smallTools" value="${tool}"( checked="checked")?/>`).exec(html);
    assert.ok(box, tool);
    assert.equal(box[1] !== undefined, defaults.includes(tool), tool);
  }
  assert.doesNotMatch(/<pre id="kitchen-text">([^<]*)<\/pre>/.exec(html)[1], /smallTools/);
});

test('small tools changed in the form are written as the kitchen field and pass the core check', () => {
  const { types, definitions } = typesResult();
  const spec = settingsSpec(types, definitions);
  const picked = defaults.filter((t) => t !== 'Whisk');
  assert.doesNotMatch(settingsText(spec, { 'k-smallTools': defaults }).kitchen, /smallTools/);
  const text = settingsText(spec, { 'k-IHStove-count': '1', 'k-smallTools': picked });
  assert.match(text.kitchen, new RegExp(`\\n  smallTools: \\[${picked.join(', ')}\\]\\n`));
  const dir = mkdtempSync(join(tmpdir(), 'ozen-small-tools-'));
  writeFileSync(join(dir, 'kitchen.ozen'), text.kitchen);
  const out = ozen(['check', '--format', 'json', '-k', join(dir, 'kitchen.ozen'), 'small.ozen'],
    join(root, 'renderers', 'test', 'inputs'));
  const res = JSON.parse(out.stdout);
  assert.deepEqual(res.diagnostics.filter((d) => d.severity === 'error' && d.category !== 'KIT'), [], text.kitchen);
});
