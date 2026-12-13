// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { Phrases } from '../lib/phrases.mjs';
import { diagText } from '../lib/names.mjs';
import { ozen, stdPhrases } from './helpers.mjs';

const diagnostics = [
  { code: 'SYN018', name: 'removedSyntax', args: ["parallel", "data flow"] },
  { code: 'SYN018', name: 'removedSyntax', args: ["<->", "none"] },
  { code: 'NAM023', name: 'unknownField', args: ["kitchen", "plcaes"] },
  { code: 'NAM024', name: 'reservedName', args: ["Mixture"] },
  { code: 'TYP027', name: 'effectLost', args: ["fry", "Lettuce"] },
  { code: 'TYP028', name: 'effectForm', args: ["finish", "doneness >= done"] },
  { code: 'TYP029', name: 'declarationKind', args: ["Pot", "trait", "kind"] },
  { code: 'TYP030', name: 'peopleCount', args: ["3", "4"] },
  { code: 'TYP031', name: 'pickUnmatched', args: ["2", "plainRice", "Naan"] },
  { code: 'TYP032', name: 'durationMissing', args: ["wait"] },
  { code: 'KIT005', name: 'vesselMissing', args: [] },
  { code: 'ASM009', name: 'notEvaluated', args: ["kitchen.has(Oven)"] },
];

const expected = {
  ja: [
    "parallel は言語から削除されました。代わりに data flow を使ってください",
    "<-> は言語から削除されました。代わりになる書き方はありません",
    "kitchen に plcaes という項目はありません",
    "Mixture はコンパイラが意味を知っている名前なので、std の外では定義できません。別の名前を付けてください",
    "「炒める」をしても Lettuce は何も変わりません。「炒める」が変える軸を持つ食材がありません",
    "finish に doneness >= done は書けません。出力は、食材の引数の名前と効果（axis: value、axis has item、部位の名前）か、引数なしの食材の名前で書きます。食材のリストの引数は combine: true の動作にだけ書けます。こして捨てる食材と吸わせる食材は、最初の食材以外の食材の引数の名前で書きます",
    "Pot（kind）はここに書けません。ここに書けるのは trait です",
    "食べる人は 3 人ですが、人数は 4 人です",
    "2 番目の食べる人の picks は、この選択の選択肢をちょうど 1 つ指す必要があります",
    "wait に所要時間がありません。takes で書きます（takes 5 min、または takes と引数の名前）",
    "この plate には器がありません。on で器を書くか、盛る料理に @vessel を付けます",
    "台所が無いので kitchen.has(Oven) の値が決まらず、この文は評価していません",
  ],
  en: [
    "parallel is no longer part of the language; use data flow instead",
    "<-> is no longer part of the language, and nothing replaces it",
    "plcaes is not a field or a section of kitchen",
    "Mixture is a name that the compiler knows, so a definition outside std cannot take it; choose another name",
    "fry changes nothing in Lettuce: no ingredient in it has an axis that fry changes",
    "doneness >= done cannot be written in finish; an output names a food parameter with effects (axis: value, axis has item, or a part), or an ingredient without arguments, a list of foods is a parameter of an action with combine: true, and separates and absorbs name a food parameter other than the first",
    "Pot (kind) cannot be written here; this position takes: trait",
    "There are 3 diners, but the number of people is 4",
    "The picks of diner 2 must name exactly one alternative of this choice",
    "wait has no duration; write it with takes (takes 5 min, or takes and the name of a parameter)",
    "This plate has no vessel; write on and a vessel, or give one of its dishes @vessel",
    "Without a kitchen, kitchen.has(Oven) has no value, so this statement was not evaluated",
  ],
};

for (const lang of ['ja', 'en']) {
  test(`each diagnostic of the restructure has its own text in ${lang}`, () => {
    const ph = new Phrases([stdPhrases()], { lang });
    assert.deepEqual(diagnostics.map((diag) => diagText(ph, diag)), expected[lang]);
    assert.deepEqual(ph.stats, { fallbacks: 0, errors: 0, unresolved: 0 });
  });
}

test('the eleven diagnostics listed here are the ones the compiler knows', () => {
  const known = new Map(JSON.parse(ozen(['debug', 'definitions']).stdout).diagnostics.map((diag) => [diag.code, diag.name]));
  assert.equal(new Set(diagnostics.map((diag) => diag.code)).size, 11);
  for (const diag of diagnostics) {
    assert.equal(known.get(diag.code), diag.name, diag.code);
  }
});
