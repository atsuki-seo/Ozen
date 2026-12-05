// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { diagText } from '../lib/names.mjs';
import { stdPhrases } from './helpers.mjs';

const diagnostics = [
  { code: 'REC001', name: 'amountMissing', args: ["salt"] },
  { code: 'REC002', name: 'defaultArgument', args: ["fry", "heat", "medium"] },
  { code: 'REC003', name: 'servingsMissing', args: ["broth"] },
  { code: 'REC004', name: 'positionMissing', args: ["egg"] },
  { code: 'REC005', name: 'sourceMissing', args: ["broth"] },
  { code: 'REC006', name: 'unknownPosition', args: ["step", "3", "2"] },
  { code: 'REC007', name: 'uncoveredLine', args: ["note", "1"] },
  { code: 'REC008', name: 'inlineIngredient', args: ["Salt"] },
  { code: 'NAM022', name: 'unknownAnnotation', args: ["fancy"] },
  { code: 'TYP024', name: 'unstatedPlace', args: [] },
  { code: 'SCH012', name: 'durationUnknown', args: ["fry"] },
];

const problems = ["kind", "reason", "target", "duplicate", "amount", "split", "part", "number", "range", "value"];

const expected = {
  ja: {
    diagnostics: [
      "salt に量がありません。量か [any amount] か [unstated] を書いてください",
      "炒める の heat が定義の既定値（medium）になっています。値か [any amount] か [unstated] を書いてください",
      "broth に人数がありません。人数か servings: [unstated] を書いてください",
      "egg に出典の位置がありません。@source を書くか、出典に無いときは @supplied を書いてください",
      "broth に出典か行の宣言がありません。見出しに出典を指す @source と @lines を書いてください",
      "step の 3 行目は、@lines で宣言した 2 行の外です",
      "note の 1 行目は、どこからも参照されず、@notRecorded もありません",
      "塩 を手順の中で買っています。ingredients に書いてください",
      "@fancy は組み込みの注釈でも、組み込みの注釈に名前を付けた property でもありません",
      "[unstated] を書けるのは、材料の量、レシピの中で呼ぶ動作の量の引数、レシピの人数だけです",
      "炒める の時間が分からないため、この料理の段取りは作りません",
    ],
    problems: [
      "@supplied の種類が無いか、知らない種類です",
      "@supplied には理由が要ります",
      "@supplied はここには書けません",
      "@supplied が 2 回書かれています",
      "@supplied には量を数か範囲で書いてください",
      "@supplied(split) には、同じ位置を持つ材料の行がもう 1 つ要ります",
      "@supplied が出典の知らない部分を指しています",
      "@supplied の行番号が正しくありません",
      "@supplied の範囲の始めが終わりより大きくなっています",
      "record の値は on か off です",
    ],
  },
  en: {
    diagnostics: [
      "salt has no amount; write the amount, [any amount] or [unstated]",
      "fry takes heat from its definition (medium); write the value, [any amount] or [unstated]",
      "broth has no servings; write the servings, or servings: [unstated]",
      "egg has no position in the source; write @source, or @supplied when the source does not have it",
      "broth has no source or no declared lines; write @source with the source and @lines on the header",
      "step line 3 is outside the 2 lines that @lines declares",
      "note line 1 is neither referred to nor declared with @notRecorded",
      "salt is bought inside the steps; declare it in ingredients",
      "@fancy is neither a built-in annotation nor a property that names one",
      "[unstated] can only be an ingredient amount, a quantity argument of an action in a recipe, or the servings of a recipe",
      "the time of fry is not known, so this dish has no schedule",
    ],
    problems: [
      "The kind of @supplied is missing or unknown",
      "@supplied needs a reason",
      "@supplied cannot be written here",
      "@supplied is written twice",
      "@supplied needs a written number or range as the amount",
      "@supplied(split) needs another ingredient line with the same position",
      "@supplied names an unknown part of the source",
      "@supplied has a line number that is not valid",
      "@supplied has a range whose first number is larger than its second",
      "The value of record must be on or off",
    ],
  },
};

test('each record diagnostic has its own text in each language', () => {
  for (const lang of ['ja', 'en']) {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(diagnostics.map((d) => diagText(ph, d)), expected[lang].diagnostics);
  }
});

test('TYP025 chooses its wording by the problem in each language', () => {
  for (const lang of ['ja', 'en']) {
    const ph = new Phrases([stdPhrases()], { lang });
    const texts = problems.map((p) => diagText(ph, { code: 'TYP025', name: 'recordMark', args: [p === 'value' ? 'record' : 'supplied', p] }));
    assert.deepEqual(texts, expected[lang].problems);
    assert.equal(new Set(texts).size, problems.length);
  }
});

test('TYP025 names the annotation that has the problem', () => {
  const ja = new Phrases([stdPhrases()], { lang: 'ja' });
  const en = new Phrases([stdPhrases()], { lang: 'en' });
  const mark = (args) => ({ code: 'TYP025', name: 'recordMark', args });
  assert.equal(diagText(ja, mark(['lines', 'part'])), '@lines が出典の知らない部分を指しています');
  assert.equal(diagText(en, mark(['source', 'range'])), '@source has a range whose first number is larger than its second');
  assert.equal(diagText(en, mark(['cue', 'target'])), '@cue cannot be written here');
});
