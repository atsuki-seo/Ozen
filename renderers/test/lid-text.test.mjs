// SPDX-License-Identifier: MIT OR Apache-2.0
import test from 'node:test';
import assert from 'node:assert/strict';
import { spawnSync } from 'node:child_process';
import { mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { root, ozen } from './helpers.mjs';

const SOURCE = `kitchen home {
  places {
    stove: IHStove
  }
  tools {
    pot: Pot
    pan: FryingPan
    knife: Knife
    board: CuttingBoard
  }
}
recipe soup @vessel(SoupBowl) {
  ingredients {
    onion: 1 pcs
    water: 200 ml
  }
  let soup = simmer([cut(peel(onion), slice, 3 mm), water], 10 min LID)
}
recipe stew {
  ingredients { onion: 1 pcs }
  let done = onion |> peel |> cut(slice, 3 mm) |> fry(5 min) |> simmer(10 min LID)
}
recipe softEgg {
  ingredients { egg: 1 pcs }
  let cooked = egg |> crack |> beat |> simmer(until: doneness >= par LID)
}
`;

const LIDS = { covered: ', lid: covered', uncovered: ', lid: uncovered', none: ', lid: none', unsaid: '' };

function render(lid, entry, kind, lang, project = null) {
  const dir = mkdtempSync(join(tmpdir(), 'ozen-lid-'));
  try {
    writeFileSync(join(dir, 'lid.ozen'), SOURCE.replaceAll(' LID', LIDS[lid]));
    const checked = ozen(['check', '--format', 'json', '--emit', 'ir,schedule,steps,definitions', '--kitchen', 'home',
      '--entry', entry, 'lid.ozen'], dir);
    assert.equal(checked.status, 0, checked.stderr);
    const args = [join(root, 'renderers', 'cli.mjs'), '--kind', kind, '--lang', lang, '--std', join(root, 'phrases')];
    if (project) {
      mkdirSync(join(dir, 'phrases'));
      writeFileSync(join(dir, 'phrases', `${lang}.ftl`), project);
      args.push('--project', join(dir, 'phrases'));
    }
    const out = spawnSync('node', args, { input: checked.stdout, encoding: 'utf8' });
    assert.equal(out.status, 0, out.stderr);
    return out.stdout;
  } finally {
    rmSync(dir, { recursive: true, force: true });
  }
}

test('a named argument reaches the phrase as its name in NAME-kind', () => {
  const phrase = 'action-simmer = [{ $lid-kind }] [{ $heat-kind }] { $x }\n';
  assert.match(render('covered', 'soup', 'recipe', 'en', phrase), /^2\. \[covered\] \[low\] onion, water\.$/m);
  assert.match(render('uncovered', 'soup', 'recipe', 'ja', phrase), /^2\. \[uncovered\] \[low\] 玉ねぎ、水。$/m);
});

test('a covered simmer says so in English, in the step, the next and until forms and the schedule', () => {
  assert.match(render('covered', 'soup', 'recipe', 'en'), /^2\. Cover and simmer onion, water over low heat for 10 min\.$/m);
  assert.match(render('covered', 'stew', 'recipe', 'en'),
    /^1\. Peel onion, then cut into slices \(3 mm\), then fry over medium heat for 5 min, then cover and simmer over low heat for 10 min\.$/m);
  assert.match(render('covered', 'softEgg', 'recipe', 'en'),
    /^2\. Cover and simmer beaten egg over low heat until egg is lightly cooked \(about 1–2 min\)\.$/m);
  assert.match(render('covered', 'soup', 'schedule', 'en'),
    /^0:05 Cover and simmer onion, water over low heat for 10 min\. \(unattended\)$/m);
});

test('a covered simmer says so in Japanese', () => {
  assert.match(render('covered', 'soup', 'recipe', 'ja'), /^2\. 玉ねぎ、水にふたをして弱火で10 分煮込む。$/m);
  assert.match(render('covered', 'stew', 'recipe', 'ja'),
    /^1\. 玉ねぎの皮をむく、薄切りにする（3 mm）、中火で5 分炒める、ふたをして弱火で10 分煮込む。$/m);
  assert.match(render('covered', 'softEgg', 'recipe', 'ja'), /^2\. 卵が半熟になるまでふたをして弱火で煮る（約 1〜2 分）。$/m);
  assert.match(render('covered', 'soup', 'schedule', 'ja'), /^0:05〜 玉ねぎ、水にふたをして弱火で10 分煮込む。（放置）$/m);
});

test('an uncovered simmer says uncovered, in English and Japanese', () => {
  assert.match(render('uncovered', 'soup', 'recipe', 'en'), /^2\. Simmer onion, water uncovered over low heat for 10 min\.$/m);
  assert.match(render('uncovered', 'stew', 'recipe', 'en'), /, then simmer uncovered over low heat for 10 min\.$/m);
  assert.match(render('uncovered', 'softEgg', 'recipe', 'en'),
    /^2\. Simmer beaten egg uncovered over low heat until egg is lightly cooked \(about 1–2 min\)\.$/m);
  assert.match(render('uncovered', 'soup', 'schedule', 'en'),
    /^0:05 Simmer onion, water uncovered over low heat for 10 min\. \(unattended\)$/m);
  assert.match(render('uncovered', 'soup', 'recipe', 'ja'), /^2\. 玉ねぎ、水をふたをせずに弱火で10 分煮込む。$/m);
  assert.match(render('uncovered', 'stew', 'recipe', 'ja'), /、ふたをせずに弱火で10 分煮込む。$/m);
  assert.match(render('uncovered', 'softEgg', 'recipe', 'ja'), /^2\. 卵が半熟になるまでふたをせずに弱火で煮る（約 1〜2 分）。$/m);
  assert.match(render('uncovered', 'soup', 'schedule', 'ja'), /^0:05〜 玉ねぎ、水をふたをせずに弱火で10 分煮込む。（放置）$/m);
});

test('a simmer without a lid, or with lid: none, says nothing of a lid', () => {
  assert.match(render('unsaid', 'soup', 'recipe', 'en'), /^2\. Simmer onion, water over low heat for 10 min\.$/m);
  assert.match(render('unsaid', 'stew', 'recipe', 'en'), /, then simmer over low heat for 10 min\.$/m);
  assert.match(render('unsaid', 'softEgg', 'recipe', 'en'),
    /^2\. Simmer beaten egg over low heat until egg is lightly cooked \(about 1–2 min\)\.$/m);
  assert.match(render('unsaid', 'soup', 'recipe', 'ja'), /^2\. 玉ねぎ、水を弱火で10 分煮込む。$/m);
  assert.match(render('unsaid', 'stew', 'recipe', 'ja'), /、中火で5 分炒める、弱火で10 分煮込む。$/m);
  assert.match(render('unsaid', 'softEgg', 'recipe', 'ja'), /^2\. 卵が半熟になるまで弱火で煮る（約 1〜2 分）。$/m);
  for (const [entry, kind] of [['soup', 'recipe'], ['stew', 'recipe'], ['softEgg', 'recipe'], ['soup', 'schedule']]) {
    for (const lang of ['en', 'ja']) {
      const unsaid = render('unsaid', entry, kind, lang);
      assert.doesNotMatch(unsaid, /[Cc]over|uncovered|ふた/);
      assert.equal(render('none', entry, kind, lang), unsaid, `${entry} ${kind} ${lang}`);
    }
  }
});
