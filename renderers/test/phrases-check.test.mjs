// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { mkdtempSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { check } from '../tools/phrases-check.mjs';

const defs = {
  definitions: [{ kind: 'action', name: 'fry', params: [{ name: 'x' }, { name: 'time' }], members: [] }],
  diagnostics: [],
};

function dir(ja) {
  const d = mkdtempSync(join(tmpdir(), 'phrases-'));
  writeFileSync(join(d, 'ja.ftl'), ja);
  writeFileSync(join(d, 'en.ftl'), 'action-fry = Fry { $x } for { $time }\n');
  return d;
}

test('variables outside the signature are reported', () => {
  assert.equal(check(defs, dir('action-fry = { $x }を{ $time }炒める\n')).unknown, 0);
  assert.equal(check(defs, dir('action-fry = { $x }を{ $heat }で炒める\n')).unknown, 1);
});

test('the kind of a food argument is allowed', () => {
  assert.equal(check(defs, dir('action-fry = { $x-kind -> [grain] 炒る *[other] { $x }を炒める }\n')).unknown, 0);
});

const axisDefs = {
  definitions: [{ kind: 'axis', name: 'skin', params: [], values: ['intact', 'removed'], members: [] }],
  diagnostics: [],
};

const types = {
  kitchen: [{ name: 'tools' }],
  options: [{ name: 'cooks' }],
  equipment: [{ kind: 'Sink', fields: [{ name: 'count' }] }],
  vessels: [{ kind: 'Bowl', fields: [{ name: 'capacity' }] }],
};

test('axis-value-missing: each value of an axis wants a phrase', () => {
  assert.equal(check(axisDefs, dir('value-intact = そのまま\nvalue-removed = 取り除いた\n'), ['ja']).missing.ja, 0);
  assert.equal(check(axisDefs, dir('value-intact = そのまま\n'), ['ja']).missing.ja, 1);
});

test('field-missing: each field of the kitchen, the options, the equipment and the vessels wants a phrase', () => {
  const full = 'value-intact = そのまま\nvalue-removed = 取り除いた\nfield-tools = 道具\nfield-cooks = 人数\nfield-count = 数\n';
  assert.equal(check(axisDefs, dir(`${full}field-capacity = 容量\n`), ['ja'], types).missing.ja, 0);
  assert.equal(check(axisDefs, dir(full), ['ja'], types).missing.ja, 1);
});
