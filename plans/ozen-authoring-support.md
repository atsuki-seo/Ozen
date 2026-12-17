# 人と AI が Ozen を書きやすくするための候補の洗い出し

- 作成日: 2026-11-02
- 種類: **洗い出し**（実装計画ではない）。ここで候補と順番を決め、決まったものから `verifiable-plan` で実装計画（`plans/ozen-<slug>.md`、`G-*` のゴールつき）を別に作る。
- 要求: 人と AI がレシピを書く・直す（AI に任せて書かせる「VibeCoding」を含む）ときに、効率よく、ストレスなく進められるよう、Ozen が提供すべきものを計画したい（2026-11-02、ユーザーがチャットで依頼）。
- 確かめた事実: 2026-11-02 に `18e8e43` のファイルを読み、`build/core-gcc-release/ozen` で間違いを入れたレシピを検査して確かめた（§2・§3）。2026-11-03 に `47292bc`（利用者のフィードバックの計画を実装した後）からビルドし直し、§3 の例と、二重消費・構文エラー・`--lang ja`・`--help` の出力が変わっていないことを確かめた。 On 2026-12-17 plan G (`plans/ozen-docs-one-place.md`, P3-3) took §2 and §3 again at `89c13aef` (`ozen 0.8.0`, after plan 8's release) and added the section "State at 0.8.0"; §3's example is now checked by `scripts/check-readme-example.sh --readme plans/ozen-authoring-support.md`.
- 番号: 候補は **C1** から、決めることは **Q1** から付ける。既存の計画の D・S の番号とは別で、実装計画にするときに D・S の番号を振り直す。

---

## 1. 目的

レシピを書くときの「書く → 検査 → 直す」の往復を、短く、迷わないものにする。

- **人**: エラーを読んですぐ直せる。使える動作と、その動作に要る状態を、書く前に調べられる。
- **AI**: 少ない往復で検査に通るレシピを書ける。診断を機械で読んで、そのまま直せる。直した結果が意図と合っているかを、文章に戻して確かめられる。

人と AI に要るものはほとんど同じで、違いは「読む形」（文章か JSON か）だけ。だから、診断や動作の一覧は 1 つの源から両方の形を出す。

## 2. 今あるもの

| 領域 | 今あるもの | 場所 |
| --- | --- | --- |
| 診断の形 | コード・名前・重さ・span・引数・関連する位置・直し方の候補。`--format json` と `--format sarif` | `ozen check`、`schemas/result.schema.json` |
| 直し方の候補 | A string on one diagnostic only, `TYP006 stateRequired` (as `peel(onion)`); the text output shows it with `--fixes` | `core/src/state.c` (`suggest_fix`) |
| 診断の文面 | `diag-*` phrases: 170 in each of `phrases/ja.ftl` and `en.ftl`, one for each row of `core/src/diag_codes.def`; the renderer's `diagText` uses them, `ozen check` does not | `renderers/lib/names.mjs` |
| 重さの設定 | `--allow`・`--warn`・`--deny`・`--strict`、`@allow`・`@expect` など | `reference/language.md` (sections "Options and diners" and "Annotations"), `cli/README.md` ("Check levels") |
| 文章に戻す | `ozen render --kind recipe\|schedule\|shopping\|html\|settings` | `renderers/` |
| 中を見る | `ozen debug ast\|definitions\|steps\|ir\|schedule\|embedded-std` ほか | `cli/src/main.c` |
| 構文エラーの回復 | 1 回の検査で複数の構文エラーを出す | `golden/syntax/recover-multiple` |
| 出力の安定 | 同じ入力なら同じ出力（golden で比較） | `tests/` |
| エディタ連携 | None. LSP and syntax highlighting were deferred by the concept's scope (its list "Deferred" in `docs/concept.md` at `v0.8.0`) | — |

## 3. 今のつまずき（実際に試した例）

次のレシピには間違いが 2 つある（玉ねぎの皮をむいていない、`simmer` を `simer` と打ち間違えた）。

<!-- file: a.ozen -->
```ozen
recipe soup(servings: 2) {
  ingredients {
    water: 200 ml per serving
    onion: 0.5 pcs per serving
  }
  let onionCut = onion |> cut(slice, 3 mm)
  let soup = simer([water, onionCut], 15 min)
}
```

<!-- run: ozen check a.ozen -->
```text
info SCH009 criticalPath a.ozen:1:8-1:12 args=["180 s"]: critical path
error LIN006 unended a.ozen:3:5-3:10 args=["water", "Water"]: unended
error TYP006 stateRequired a.ozen:6:18-6:23 args=["cut", "x", "onion"]: state required
error NAM001 undefined a.ozen:7:14-7:19 args=["simer"]: undefined
result error errors=3 warnings=0 infos=1
```

ここから見えるつまずき:

1. **文面が短く英語だけ**: 「state required」「undefined」だけで、何をすればよいかが書いていない。`phrases/ja.ftl` には「cut の x に、onion は今の状態では渡せません」があるのに、`ozen check` は使わない。 `ozen check --lang ja` exits 2 with `cli: --lang applies to render only`.
2. **似た名前を出さない**: `simer` に「`simmer` ではありませんか」と言わない。
3. **余計な診断が連鎖する**: because `simer` is unknown, `water` is never used, and at 0.8.0 that is the error `LIN006 unended`, not a warning: two mistakes give three errors.
4. **直し方の候補がどこをどう直すかを言わない**: 候補は `peel(onion)` という文字列だけで、置き換える範囲がない。しかも書き方が `onion |> peel` ではなく関数呼び出しの形で、サンプルの書き方と合わない。
5. **関連する位置が空**: 同じ水を 2 回使う（`LIN001 doubleUse`）と、2 回目の位置だけが出て、1 回目の位置が出ない。
6. **構文エラーが期待した記号を言わない**: `boil(water 3 min)` は「unexpected token 3」で、「`,` が要ります」とは言わない。
7. **テキスト出力にソースの抜粋がない**: 行と列の数字だけで、どこを指すかを目で追えない。
8. **`--help` がない**: done since this list was written (C11): `ozen --help` prints the usage. Each command's `--help` (`ozen check --help`) prints that same usage, not one of its own.
9. **書く前に調べる手段が少ない**: `std` の動作と、それぞれに要る状態・できる状態を一覧で引くコマンドがない（`debug embedded-std` は `std` のソースそのもの）。
10. **エディタの助けがない**: 補完・ホバー・その場の診断がない。

## 4. 候補

大きさは目安（小: 数日、中: 1〜2 週間、大: それ以上）。優先は §5 の案。

### A. 診断を読みやすくする

| ID | 内容 | 例 | 大きさ |
| --- | --- | --- | --- |
| C1 | 似た名前の候補を出す（名前・動作・状態・単位） | `simer` → 「`simmer` ではありませんか」 | 小 |
| C2 | 連鎖の診断を抑える。分からない名前に渡した値には「使われない値」を出さない | §3 の `water` の警告が消える | 小 |
| C3 | 関連する位置を埋める（二重消費の 1 回目、状態が変わった場所） | 「1 回目はここ（5 行目）」 | 小〜中 |
| C4 | `ozen check` の文面に `phrases/` を使い、`--lang ja\|en` で選べるようにする | 「onion は皮をむいてから切ってください」 | 中 |
| C5 | テキスト出力にソースの行と印（`^~~~`）を出す | Rust・Elm の形 | 小 |
| C6 | 構文エラーで、期待した記号や書き方を言う | 「`water` と `3 min` の間に `,` が要ります」 | 中 |
| C7 | `ozen explain <コード\|名前>`: 診断ごとに、意味・悪い例・直した例を出す。例は golden で検査して古くならないようにする | `ozen explain stateRequired` | 中 |
| C26 | Make the message of `TYP036 checkCode` match how diagnostics are chosen: it puts the code first, while `--allow`, `--warn`, `--deny` and `@allow` choose a diagnostic by its name (found by C2, the ended plan `ozen-judgment-consistency.md` of `plans/README.md`) | `--deny TYP901` gives `NAM017 unknownDiagnostic` | small |
| C27 | Give each trait of the std a Japanese and an English word: none has one, so a trait's name is shown as written (L9 of plan 4, the ended plan `ozen-dish-type.md` of `plans/README.md`) | `LeafyVegetable` is shown as `LeafyVegetable` in both languages | small |

### B. 直しを機械で当てられるようにする

| ID | 内容 | 例 | 大きさ |
| --- | --- | --- | --- |
| C8 | 直し方の候補を「範囲 + 置き換える文字列」にする（SARIF の `fixes` と LSP の `TextEdit` にそのまま写せる形） | 6 行目の `onion` を `onion \|> peel` に | 中 |
| C9 | 候補を当てるコマンド（`ozen fix`、または `check --apply-fixes`）。安全（`SAF`）に関わる直しは自動では当てない | AI も人も 1 手で直せる | 中 |
| C10 | 候補の書き方を、材料を先に書く書き方（`\|>`）にそろえる | `peel(onion)` → `onion \|> peel` | 小 |

### C. 書く前に調べられるようにする

| ID | 内容 | 例 | 大きさ |
| --- | --- | --- | --- |
| C11 | `ozen --help` と、コマンドごとの `--help` | — | 小 |
| C12 | `ozen doc [名前]`: `std` の動作・食材・道具を引く。引数、要る状態、できる状態、例。`--format json` も | `ozen doc cut` → 「皮をむいた物を切る。`cut(how, size)`」 | 中 |
| C13 | AI 向けの手引きを 1 ファイルにまとめる: 文法の要約、動作の一覧、よくある誤りと直し方。C12・C7 と同じ源から生成し、手で書かない | 文書と開発環境の洗い出し（`plans/ozen-dev-environment.md`）へ移した | 中 |
| C14 | 書きかけの穴（`_` など）を許し、そこで使える動作と、要る状態を返す | `onion \|> _` → 「`peel`・`cut`（皮をむいた後）…」 | 大 |
| C28 | Print a `type`'s fields and checks in the definitions: they are printed as `members: []` now (D5 of plan 4, the ended plan `ozen-dish-type.md` of `plans/README.md`) | `ozen debug definitions` lists a `type`'s fields and its `check` lines | small |

Note (2026-12-15): C11 (`--help`) was done by C2, the ended plan `ozen-judgment-consistency.md` of `plans/README.md`; its row stays as written.

### D. 書いた結果を確かめられるようにする

| ID | 内容 | 例 | 大きさ |
| --- | --- | --- | --- |
| C15 | 値ごとの型と状態を一覧で出す（ホバーの代わり） | `onionCut: Onion<peeled, cut: slice 3 mm>` | 小〜中 |
| C16 | 2 つの版のレシピの違いを、文章の差で見せる（AI の変更が手順をどう変えたか） | 「手順 3: 15 分 → 20 分」 | 中 |
| C17 | ファイルを保存するたびに検査する（`--watch`） | — | 小 |

### E. 書き方を 1 つにそろえる

| ID | 内容 | 例 | 大きさ |
| --- | --- | --- | --- |
| C18 | 整形 `ozen fmt`。書き方を 1 通りに決め、AI の出力の差が整形だけで揺れないようにする | 字下げ、並び、`\|>` の改行 | 中〜大 |
| C19 | 書き方の揺れを知らせる（関数呼び出しの形を `\|>` の形に） | `cut(onion, slice, 3 mm)` に情報を出す | 小 |
| C20 | ひな形を作る `ozen new recipe\|menu\|kitchen <名前>` | 料理本のフォルダは `ozen init`（`plans/ozen-dev-setup.md` の D128）が作る。ここに残るのはレシピ・献立・台所の 1 ファイルのひな形だけ | 小 |

### F. エディタと AI の道具

| ID | 内容 | 例 | 大きさ |
| --- | --- | --- | --- |
| C21 | LSP: その場の診断、ホバー（C15）、補完（C12）、直しの提案（C8） | VS Code などで使える | 大 |
| C22 | 構文ハイライト（tree-sitter または TextMate の文法） | GitHub やエディタで色が付く | 中 |
| C23 | Claude Code などの AI に渡す手順書（skill や `CLAUDE.md` のひな形）: 「書いたら `ozen check --format json` を回し、直し方の候補を当て、`ozen render` で文章に戻して確かめる」 | 文書と開発環境の洗い出し（`plans/ozen-dev-environment.md`）へ移した | 小 |
| C24 | MCP サーバー: 検査・文章化・`doc` を AI の道具として出す | — | 中 |
| C25 | 互換の約束を文書にする: 診断のコードと名前、JSON のスキーマ、出力の安定 | AI が頼れる約束 | 小 |

## 5. 優先順位の案

AI との往復は、すでに JSON の診断で回る。足りないのは診断の中身なので、そこから始める。

1. **第 1 弾（小さくて効く）**: C1・C2・C3・C5・C10・C11
   §3 のつまずき 2・3・4・5・7・8 が消える。どれも今の診断の仕組みに足すだけ。
2. **第 2 弾（直しと調べ物）**: C4・C6・C7・C8・C9・C12（C13・C23 は `plans/ozen-dev-environment.md` で扱う）
   人は日本語で読めて、AI は 1 手で直せる。書く前に調べられる。
3. **第 3 弾（書き方とエディタ）**: C15・C18・C19・C22・C21
   C21 の LSP は、C8・C12・C15 が揃うと薄く作れる。
4. **様子を見る**: C14・C16・C17・C20・C24・C25

## 6. 決めること

| ID | 問い | 推奨 | 決定 |
| --- | --- | --- | --- |
| Q1 | Whether to bring back LSP and syntax highlighting, which the concept's scope deferred (its list "Deferred" in `docs/concept.md` at `v0.8.0`) | 戻す。ただし第 3 弾にする | 推奨どおり（2026-11-02） |
| Q2 | `ozen check` の文面の既定の言語 | 英語のまま。`--lang ja` で日本語 | 推奨どおり（2026-11-02） |
| Q3 | 直し方の候補を自動で当てる範囲 | 1 つに決まる候補だけ。`SAF` の直しは当てない | 推奨どおり（2026-11-02） |
| Q4 | AI 向けの手引き（C13）の置き場所と形 | `ozen doc --all` で生成し、`docs/` に生成物として置く | `plans/ozen-dev-environment.md` へ移す（EQ3〜EQ5）。2026-11-03 に、手引きは英語だけに狭めた（`plans/ozen-dev-setup.md` の §1） |
| Q5 | MCP サーバー（C24）を作るか | 作らない。CLI と JSON で足りるかを、`ozen init` が書き出す `AGENTS.md`（`plans/ozen-dev-setup.md` の D128）で試してから決める | 推奨どおり（2026-11-03） |
| Q6 | 整形（C18）と候補（C10）の書き方 | 材料を先に書く書き方。`plans/ozen-cooking-feedback.md` の D106・D107 と同じにする | 推奨どおり（2026-11-03） |
| Q7 | 実装の順番。利用者のフィードバックの計画は実装済み（2026-11-03）なので、`plans/ozen-dev-setup.md` との順番を決める | `plans/ozen-dev-setup.md` の後。同じ `main` で範囲が重なると、互いの範囲の除外が増えるため | 推奨どおり（2026-11-03） |

## 7. 他の計画との関係

- `plans/ozen-cooking-feedback.md` は実装済み（2026-11-03）。診断を 3 つ足し（D108）、サンプルと紹介ページを材料が先の形にそろえ（D106）、`.` を正式な書き方にしなかった（D107）。本計画の C10・C18・C19 は、この決定に従う。第 1 弾の診断の候補（C1・C2・C3・C5）は、足した 3 つの診断にも効く。
- `plans/ozen-dev-setup.md`（2026-11-03、英語）は、書き方の参照 `reference/` とその生成器 `tools/refgen/`、`ozen init`、AI への指示の正本 `.rulesync/` を作る。`ozen doc`（C12）と `ozen explain`（C7）は同計画の範囲外で、本計画で決める。生成器と同じ源（`ozen debug definitions`・`core/src/diag_codes.def`・`phrases/en.ftl`。同計画の D126）を読むので、C7・C12 は生成器の読み方に合わせる。
- `plans/ozen-dev-environment.md` の EQ13 により、本ファイルは日本語のまま残すが、本計画から作る実装計画は英語で書く。
- `--format json` の形を変える候補（C3・C8）は、`schemas/result.schema.json` と既存の golden に効く。実装計画では、既存のゴールを前提ゴールとして引用する。

## 8. 次の一歩

1. ~~§6 の Q1〜Q7 を決める。~~ 2026-11-02〜03 に決めた。文書と開発環境の構成は `plans/ozen-dev-environment.md` と `plans/ozen-dev-setup.md` で決めた。
2. `plans/ozen-dev-setup.md` の実装が終わった後（Q7）、第 1 弾を `verifiable-plan` で英語の実装計画にする（`plans/ozen-diagnostics-clarity.md` など）。

## State at 0.8.0

Each candidate's state, taken on 2026-12-17 at `89c13aef` (`ozen 0.8.0`, estimates `0.4.0`) with
`build/core-gcc-release/ozen`: the structure review's findings, run again. The probes are §3's recipe (`a.ozen`), a
double use of `water` (`p14`), `boil(water 3 min)` (`p15`), a `type HomeOptions : Options` with a field and a `check`
(`p16`) and `cut(peel(onion), slice, 3 mm)` with `carrot |> _` (`p17`); they are kept outside the repository. A state is
`done`, `partly done`, `applies` (still wanted and not made) or `decided not to make`.

| C | State | Evidence |
| --- | --- | --- |
| C1 | applies | `simer` gives `NAM001 undefined` and nothing more (§3) |
| C2 | applies | `water` after the unknown `simer` is now the error `LIN006 unended`, so the cascade is worse: three errors (§3) |
| C3 | partly done | `TYP039 duplicateAction` gives the earlier action as a related span, and `TYP006` inside a `make` a `via` span (`tests/golden/stages/make-trail-json.out`); `LIN001 doubleUse` gives `related: []` (`p14`) |
| C4 | applies | `ozen check --lang ja` exits 2 (`cli: --lang applies to render only`); the 170 `diag-*` phrases are used only by the renderer |
| C5 | applies | the text output has no source line and no marks |
| C6 | applies | `boil(water 3 min)` gives `SYN003 unexpectedToken` with `args=["3"]` only (`p15`) |
| C7 | applies | no `ozen explain` (it prints the usage, exit 2); `reference/diagnostics.md` gives each code's severity and message, with no bad or fixed example |
| C8 | applies | a fix is a string (`schemas/result.schema.json`, `fixes.items` of type `string`), with no range |
| C9 | applies | no `ozen fix` (the usage, exit 2) and no `--apply-fixes` (`unknown option`) |
| C10 | applies | the one fix is written as a call, `peel(onion)` (§3 with `--fixes`) |
| C11 | done | `ozen --help` prints the usage (exit 0); a command's `--help` prints the same usage |
| C12 | applies | no `ozen doc` (the usage, exit 2); `reference/std.md`, generated, lists the std's actions with their parameters, required states and results |
| C13 | done | `reference/ai-guide.md` (moved to `plans/ozen-dev-environment.md`, Q4) |
| C14 | applies | `carrot \|> _` gives `NAM001 undefined` for `_` (`p17`) |
| C15 | partly done | `ozen debug ir` prints each step's input and output types; no list of each value's type, and `--emit types` lists the fields of the kitchen, the options, the equipment and the vessels, not the values |
| C16 | applies | no command compares two versions of a recipe as text |
| C17 | applies | `ozen check --watch` is `unknown option` (exit 2) |
| C18 | applies | no `ozen fmt` (the usage, exit 2) |
| C19 | applies | `cut(peel(onion), slice, 3 mm)` gives no diagnostic on the call form (`p17`) |
| C20 | applies | no `ozen new` (the usage, exit 2); the cookbook folder is made by `ozen init`, as the candidate says |
| C21 | applies | no `ozen lsp` (the usage, exit 2) and no language server in the repository |
| C22 | applies | no tree-sitter or TextMate grammar is tracked |
| C23 | done | `ozen init` writes `AGENTS.md` from `cli/agents-template.md` (moved to `plans/ozen-dev-environment.md`) |
| C24 | decided not to make | Q5: no MCP server until `ozen init`'s `AGENTS.md` shows the CLI and JSON are not enough |
| C25 | partly done | `reference/diagnostics.md`'s "Retired codes" keeps every retired code so old outputs can be read, and `reference/estimates.md` names the JSON's `schemaVersion` 3; no document promises the stability of codes, names, the schema and the outputs in one place |
| C26 | applies | `--deny TYP901` gives `NAM017 unknownDiagnostic` (`p16`), while `TYP036`'s message (`diag-check-code`) still asks for a code |
| C27 | applies | `phrases/*.ftl` have no word for any trait (no `trait-` key), so `LeafyVegetable` is shown as written |
| C28 | applies | `ozen debug definitions` prints `HomeOptions` with `"members":[]` (`p16`) |
