// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const estimated = { code: 'ASM010', name: 'estimatedDuration', args: ['simmer', '60..120 s', 'heating'] };
const uneven = { code: 'EST001', name: 'unevenAddition', args: ['Cabbage', 'Carrot'] };
const liquid = { code: 'EST002', name: 'liquidOnDryVessel', args: ['soup', 'FlatPlate'] };

test('the arguments of the estimates codes are named by their kinds', () => {
  const ja = new Phrases([stdPhrases()], { lang: 'ja' });
  assert.equal(diagText(ja, estimated), '煮込む の時間は、加熱の式で推定した 1〜2 分 です');
  assert.equal(diagText(ja, uneven), '加熱した キャベツ の後から にんじん を生のまま加えるので、火の通りにむらが出ます');
  assert.equal(diagText(ja, liquid), 'soup は汁が多く、平皿 からこぼれるおそれがあります');
  const en = new Phrases([stdPhrases()], { lang: 'en' });
  assert.equal(diagText(en, estimated), 'The time of simmer is estimated as 1–2 min by the heating model');
  assert.equal(diagText(en, uneven), 'carrot is added raw after cabbage is heated, so they cook unevenly');
  assert.equal(diagText(en, liquid), 'soup holds much liquid and may spill from flat plate');
});
