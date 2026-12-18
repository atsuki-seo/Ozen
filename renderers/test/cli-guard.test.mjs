// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { join } from 'node:path';
import { root } from './helpers.mjs';

function cli(result) {
  return spawnSync('node', [join(root, 'renderers', 'cli.mjs'), '--kind', 'recipe', '--lang', 'en'],
    { input: JSON.stringify(result), encoding: 'utf8' });
}

const ok = { schemaVersion: 3, entry: 'nosuch', outcome: { status: 'ok', errors: 0, warnings: 0, infos: 0 }, diagnostics: [] };

test('a result without an error whose entry has no steps is refused with a sentence', () => {
  const soup = { name: 'soup', nodes: [], waves: [], choices: [], ingredients: [] };
  for (const result of [{ ...ok, ir: [] }, ok, { ...ok, ir: [soup] }, { ...ok, entry: null }]) {
    const out = cli(result);
    assert.equal(out.status, 2);
    assert.equal(out.stderr, 'render: the result has no entry\n');
    assert.equal(out.stdout, '');
  }
});
