# SPDX-License-Identifier: CC-BY-4.0

## 動作
action-wash = { $x-kind ->
    [grain] { $x }を研ぐ
   *[other] { $x }を洗う
}
    .name = 洗う
action-soak = { $x }を{ $time }浸す
    .next = { $time }浸す
    .name = 浸す
action-peel = { $x-kind ->
    [egg] { $x }の殻をむく
   *[other] { $x }の皮をむく
}
    .name = 皮をむく
action-crack = { $x }をボウルに割り入れる
    .cont = { $x }をボウルに割り入れ
    .name = 卵を割る
action-beat = { $x }を溶きほぐす
    .next = 溶きほぐす
    .name = 溶く
action-loosen = { $x }をほぐす
    .name = ほぐす
action-drain = { $x }の水気を切る
    .name = 水けを切る
action-cut = { $x }を{ $style }にする（{ $size }）
    .next = { $style }にする（{ $size }）
    .name = 切る
action-tear = { $x }を手でちぎる
    .next = 手でちぎる
    .name = ちぎる
action-fillet = { $x }をさばく
    .name = さばく
action-cook-rice = { $x }を炊く
    .next = 炊く
    .name = ご飯を炊く
action-fry = { $x }を{ $heat }で{ $time }炒める
    .next = { $heat }で{ $time }炒める
    .until = { $heat }で炒める
    .name = 炒める
action-simmer = { $x }を{ $heat }で{ $time }煮込む
    .next = { $heat }で{ $time }煮込む
    .until = { $heat }で煮る
    .name = 煮込む
action-deep-fry = { $x }を{ $temp }の油で{ $time }揚げる
    .next = { $temp }の油で{ $time }揚げる
    .until = { $temp }の油で揚げる
    .name = 揚げる
action-boil = { $x }を{ $time }ゆでる
    .next = { $time }ゆでる
    .until = ゆでる
    .name = ゆでる
action-parboil = { $x }を{ $time }下ゆでする
    .until = 下ゆでする
    .name = 下ゆでする
action-boil-water = { $x }を沸かす
    .name = 湯を沸かす
action-dissolve = { $x }を溶かす
    .next = 溶かす
    .name = 溶かす
action-warm = { $x }を温める
    .name = 温める
action-mix = { $x }を混ぜる
    .next = 混ぜる
    .name = 混ぜる
action-toss = { $x }をあえる
    .next = あえる
    .name = あえる
action-whip = { $x }を泡立てる
    .next = 泡立てる
    .name = 泡立てる
action-season = { $x }を{ $with }で味つけする
    .next = { $with }で味つけする
    .name = 味つけする
action-blend = { $x }をミキサーにかける
    .next = ミキサーにかける
    .name = ミキサーにかける
action-chill = { $x }を{ $time }冷やす
    .next = { $time }冷やす
    .name = 冷やす
action-rest = { $x }を{ $time }置く
    .next = { $time }置く
    .name = 寝かせる
action-plate = { $x }を盛り付ける
    .name = 盛り付ける
action-layer = { $x }を重ねる
    .name = 重ねる
action-assemble = { $x }の順に重ねる
    .name = 盛り合わせる
action-clean = { $t }を洗う
    .name = 洗う
action-wipe = { $p }を拭く
    .name = 拭く
action-store = { $x }を冷蔵庫に入れる
    .name = しまう
action-discard = { $x }を捨てる
    .name = 捨てる
action-combine = { $xs }を合わせる
    .name = 合わせる

## 食材
ingredient-rice = 米
ingredient-steamed-noodles = 蒸し麺
ingredient-naan = ナン
ingredient-pork = 豚肉
ingredient-pork-belly = 豚バラ
ingredient-chicken = 鶏肉
ingredient-beef = 牛肉
ingredient-buri = { $stage ->
    [young] { $dialect ->
        [kansai] ハマチ
       *[kanto] イナダ
    }
    [middle] { $dialect ->
        [kansai] メジロ
       *[kanto] ワラサ
    }
   *[adult] ブリ
}
ingredient-buri-collar = ブリカマ
ingredient-egg = 卵
ingredient-onion = 玉ねぎ
ingredient-carrot = にんじん
ingredient-potato = じゃがいも
ingredient-cabbage = キャベツ
ingredient-bean-sprouts = もやし
ingredient-lettuce = レタス
ingredient-tomato = トマト
ingredient-cucumber = きゅうり
ingredient-miso = 味噌
ingredient-dashi = だし
ingredient-tofu = 豆腐
ingredient-wakame = わかめ
ingredient-salt = 塩
ingredient-pepper = こしょう
ingredient-oil = 油
ingredient-curry-roux = カレールウ
ingredient-worcester-sauce = ウスターソース
ingredient-dressing = ドレッシング
ingredient-vanilla-ice = バニラアイス
ingredient-cream = 生クリーム
ingredient-whipped-cream = ホイップクリーム
ingredient-sugar = 砂糖
ingredient-strawberry = いちご
ingredient-banana = バナナ
ingredient-cornflakes = コーンフレーク
ingredient-chocolate-sauce = チョコレートソース
ingredient-milk = 牛乳
ingredient-ice = 氷
ingredient-water = 水
ingredient-cooked-rice = ごはん
ingredient-mixture = 混ぜたもの
ingredient-assembly = 重ねたもの

## 部位
name-with-part = { $ingredient }{ $part }
part-shoulder = 肩
part-loin = ロース
part-shoulder-loin = 肩ロース
part-tenderloin = ヒレ
part-belly = バラ
part-leg = もも
part-thigh = もも
part-breast = むね
part-tender = ささみ
part-wing-tip = 手羽先
part-wing-stick = 手羽元
part-rib-loin = リブロース
part-sirloin = サーロイン
part-head = 頭
part-collar = カマ
part-back = 背身
part-frame = アラ
part-skin = 皮
part-guts = 内臓
part-scales = うろこ

## 別名
alias-komagire = 豚こま
alias-karubi = カルビ

## 器
vessel-flat-plate = 平皿
vessel-long-plate = 長皿
vessel-deep-plate = 深皿
vessel-donburi = どんぶり
vessel-rice-bowl = 茶碗
vessel-soup-bowl = 汁椀
vessel-bowl = 鉢
vessel-small-bowl = 小鉢
vessel-small-plate = 小皿
vessel-platter = 大皿
vessel-glass = グラス

## 性質
property-deep-plate = 深皿（なければどんぶりか鉢）
property-rice-bowl = 茶碗
property-flat-plate = 平皿
property-small-bowl = 小鉢
property-while-warm = 温かいうちに
property-piping = 熱々で
property-before-melts = 溶けないうちに
property-just-before-serve = 出す直前に
property-strict = 厳密に
property-nominal-cut-size = 切る大きさの目安
property-small-tools = 小さな道具
property-soak-time = 浸け置きの時間
property-tableware-wash-time = 食器を洗う時間
property-long-wait = 長い待ち

## 診断
diag-invalid-utf8 = UTF-8 として読めない文字があります
diag-non-ascii-ident = 識別子 { $arg1 } に ASCII 以外の文字があります
diag-unexpected-token = ここに { $arg1 } は書けません
diag-unexpected-character = ここに文字 { $arg1 } は書けません
diag-unterminated-string = 文字列が閉じられていません
diag-unterminated-comment = コメントが閉じられていません
diag-bad-escape = { $arg1 } は使えないエスケープです
diag-number-too-large = 数が大きすぎます
diag-reserved-word = { $arg1 } は予約語なので名前に使えません
diag-input-too-large = 入力が大きすぎます（{ $arg1 } バイト、上限 { $arg2 }）
diag-nesting-too-deep = 入れ子が深すぎます（上限 { $arg1 }）
diag-quote-placement = quote はマクロの本体の中でだけ使えます
diag-splice-outside-quote = 差し込み（$）は quote の中でだけ使えます
diag-macro-body = マクロの本体の書き方が正しくありません
diag-import-star = import の * は使えません。名前を並べてください
diag-member-placement = { $arg1 } はここには書けません
diag-argument-order = 名前付きの引数の後ろに位置の引数は書けません
diag-undefined = { $arg1 } は定義されていません
diag-ambiguous = { $arg1 } は { $arg2 } と { $arg3 } の両方にあり、どちらか決まりません
diag-rebind = { $arg1 } はすでに束縛されています
diag-duplicate-definition = { $arg1 } が 2 回定義されています
diag-import-local = { $arg1 } は { $arg2 } の local の定義なので import できません
diag-local-override = { $arg1 } は { $arg2 } の定義をこのモジュールの定義で上書きしています
diag-unknown-module = モジュール { $arg1 } が見つかりません
diag-kitchen-reference = 料理や献立から台所 { $arg1 } を名前で参照できません
diag-ambiguous-entry = 入口が複数あります（{ $arg1 }、{ $arg2 }）。--entry で指定してください
diag-no-entry = 入口になる献立や料理がありません
diag-import-cycle = import が循環しています（{ $arg1 } → { $arg2 } → { $arg3 }）
diag-recipe-imports-menu = レシピ { $arg1 } から献立 { $arg2 } は import できません
diag-top-folder-clash = フォルダ { $arg1 } が依存のパッケージ名とぶつかっています
diag-unknown-package-field = package.ozen の { $arg1 } は知らない項目です
diag-std-reserved = { $arg1 } は std のための名前なので使えません
diag-requires-newer = { $arg1 } は { $arg2 } 以上が必要ですが、{ $arg3 } です
diag-requires-incompatible = { $arg1 } { $arg2 } は今の { $arg3 } と互換がありません
diag-requires-range = { $arg1 } の版の範囲 { $arg2 } は書けません
diag-two-versions = { $arg1 } の 2 つの版（{ $arg2 } と { $arg3 }）が混ざっています
diag-bad-version = 版 { $arg1 } の書き方が正しくありません
diag-missing-package-field = package.ozen に { $arg1 } がありません
diag-fuel-exhausted = 評価の手数の上限（{ $arg1 }）に達しました
diag-depth-exceeded = 評価の深さの上限（{ $arg1 }）に達しました
diag-node-limit = 節の数の上限（{ $arg1 }）に達しました
diag-out-of-memory = メモリが足りません
diag-dimension = 次元が違います（{ $arg1 } と { $arg2 }）
diag-density-missing = { $arg1 } の密度が無いので、重さと体積を換算できません
diag-vague-amount = { $arg1 } の量が曖昧です
diag-unit-cycle = 単位の定義が循環しています（{ $arg1 } → { $arg2 } → { $arg3 }）
diag-base-unit-changed = 単位 { $arg1 } は { $arg2 } の基準の単位 { $arg3 } を変えています
diag-unknown-unit = 単位 { $arg1 } は定義されていません
diag-state-required = { $arg1 } の { $arg2 } に、{ $arg3 } は今の状態では渡せません
diag-cut-coarser = { $arg1 } に切ったものを { $arg2 } に粗く切り直すことはできません
diag-axis-definition = 軸 { $arg2 } の定義に問題があります（{ $arg1 }: { $arg3 }）
diag-undercooked = { $arg1 }に火が通っていません（{ $arg2 }）
diag-double-use = { $arg1 } を 2 回使っています
diag-insufficient = { $arg1 } が足りません（要るのは { $arg2 }、あるのは { $arg3 }）
diag-leftover-part = { $arg1 }が { $arg2 } 残ります
diag-parallel-consume = { $arg1 } を並行の枝の両方で使っています
diag-partless = { $arg1 } には部位 { $arg2 } がありません
diag-where-unsatisfied = { $arg1 } の { $arg2 } に渡した { $arg3 } は { $arg4 } ではありません
diag-alias-candidates = { $arg1 } の { $arg2 } に、{ $arg3 } の候補 { $arg4 } が合いません
diag-arity = { $arg1 } に引数 { $arg2 } が足りません
diag-unknown-argument = { $arg1 } に { $arg2 } という引数はありません
diag-duplicate-argument = { $arg1 } の引数 { $arg2 } を 2 回渡しています
diag-part-trait-clash = { $arg1 } は部位とトレイトの両方の名前です
diag-range-violation = { $arg1 } の値 { $arg2 } が範囲 { $arg3 } の外です
diag-axis-value = { $arg1 } に { $arg2 } という値はありません
diag-vessel-liquid = { $arg1 } は液体なので { $arg2 } には盛れません
diag-no-variant = 台所で使える { $arg1 } のやり方がありません（候補: { $arg2 }）
diag-requires-unmet = 台所に { $arg1 } がありません
diag-vessel-overflow = { $arg1 } に入りきりません（{ $arg2 } に対して { $arg3 }）
diag-too-many-cooks = 作り手の数が台所の広さを超えています
diag-even-choice = 選択（{ $arg1 }）の内訳が無いので、{ $arg2 } 人を均等に分けました
diag-no-plating = { $arg1 }の盛り付けが無いので、出すところまでは段取りしません
diag-external-ingredient = { $arg1 }（{ $arg2 }）は外から用意する材料として扱います
diag-type = 型が違います（{ $arg1 } と { $arg2 }）
diag-undefined-in-macro = マクロの中で { $arg1 } が定義されていません
diag-splice-not-name = { $arg1 } は名前の位置に差し込めません
diag-unknown-diagnostic = { $arg1 } という診断はありません
diag-expect-unfulfilled = 期待した診断 { $arg1 } が出ませんでした
diag-annotation-target = @{ $arg1 } はここには付けられません
diag-fixed-severity = { $arg1 } の重さは変えられません
diag-deprecated = { $arg1 } は非推奨です
diag-check-code-range = check のコード { $arg1 } は 900〜999 の範囲で付けてください
diag-check-code-duplicate = check のコード { $arg1 } はすでに使われています
diag-unlimited-equipment = 台所が無いので、設備と人の数は無制限として段取りしました
diag-default-servings = 人数の指定が無いので { $arg1 } 人分で計算しました
diag-first-variant = { $arg1 } は最初の候補 { $arg2 } で計算しました（ほかの候補: { $arg3 }）
diag-option-level = 条件の { $arg1 } は台所が無いと効きません
diag-kitchen-dependent = { $arg1 } は台所によって変わる値です
diag-provisional-value = 「{ $arg1 }」の時間は暫定の値です
diag-variant-chosen = 「{ $arg1 }」は{ $arg2 }で行います（{ $reason }）
diag-soft-before-hard = { $arg1 } を { $arg2 } より先に入れると、火の通りがそろいません
diag-capacity-shortage = { $arg1 } が足りません（要るのは { $arg2 }、あるのは { $arg3 }）
diag-output-mismatch = { $arg1 } の出力の型が結果と違います（{ $arg2 }）
diag-unwashed-hazard = { $arg1 } の汚れを洗わないまま、そのまま食べるものに使っています
diag-allergen = { $arg1 }が混ざるおそれがあります
diag-wash-inserted = { $arg1 }を洗う作業を入れました（{ $arg2 }の汚れ）
diag-stain-left = { $arg1 }に{ $arg2 }の汚れが残ります
diag-small-tools-assumed = { $arg1 }は小さな道具なので、台所にあるものとしました
diag-vessel-shortage = { $arg1 } が足りません（要るのは { $arg2 }、あるのは { $arg3 }）
diag-vessel-substituted = { $arg1 } を { $arg2 } 枚、代わりの器で出します
diag-long-wait = { $arg1 }が出すまでに{ $arg2 }待ちます
diag-critical-path = いちばん長い道筋は{ $arg1 }です
diag-serve-within-missed = { $arg1 }は出すまで{ $arg2 }待ち、上限の{ $arg3 }を守れません
diag-servings-unknown = 人数が決まらないので、1 人あたりの量から総量を出せません
diag-unused-value = { $arg1 }（{ $arg2 }）を使っていません
diag-use-within-missed = { $arg1 }は作ってから使うまで{ $arg2 }待ち、上限の{ $arg3 }を守れません
diag-method-call = { $arg1 }.{ $arg2 } とは書けません。動作は { $arg1 } |> { $arg2 } のように |> でつなぎます
diag-not-callable = { $arg1 } は { $arg2 } なので呼べません。呼べるのは動作とマクロで、料理は make で作ります
diag-value-field = { $arg1 } に { $arg2 } という欄はありません
diag-non-positive-amount = { $arg1 }の量 { $arg2 } は 0 より大きくしてください
diag-lightly-cooked-egg = { $arg1 }は半熟です。生で食べられる新鮮な卵を使ってください
diag-until-time = { $arg1 }を { $arg2 } までする時間が分からないので、時間も書いてください
diag-until-target = { $arg1 }では { $arg2 } まで進められません
diag-contains-mismatch = { $arg1 } の結果が { $arg2 } に合いません（{ $arg3 }）
diag-record-mark = { $arg2 ->
    [kind] @{ $arg1 } の種類が無いか、知らない種類です
    [reason] @{ $arg1 } には理由が要ります
    [target] @{ $arg1 } はここには書けません
    [duplicate] @{ $arg1 } が 2 回書かれています
    [amount] @{ $arg1 } には量を数か範囲で書いてください
    [split] @{ $arg1 }(split) には、同じ位置を持つ材料の行がもう 1 つ要ります
    [part] @{ $arg1 } が出典の知らない部分を指しています
    [number] @{ $arg1 } の行番号が正しくありません
    [range] @{ $arg1 } の範囲の始めが終わりより大きくなっています
   *[value] { $arg1 } の値は on か off です
}
diag-servings-missing = { $arg1 } に人数がありません。人数か servings: [unstated] を書いてください
diag-unstated-place = [unstated] を書けるのは、材料の量、レシピの中で呼ぶ動作の量の引数、レシピの人数だけです
diag-amount-missing = { $arg1 } に量がありません。量か [any amount] か [unstated] を書いてください
diag-default-argument = { $arg1 } の { $arg2 } が定義の既定値（{ $arg3 }）になっています。値か [any amount] か [unstated] を書いてください
diag-inline-ingredient = { $arg1 } を手順の中で買っています。ingredients に書いてください
diag-duration-unknown = { $arg1 } の時間が分からないため、この料理の段取りは作りません
diag-position-missing = { $arg1 } に出典の位置がありません。@source を書くか、出典に無いときは @supplied を書いてください
diag-source-missing = { $arg1 } に出典か行の宣言がありません。見出しに出典を指す @source と @lines を書いてください
diag-unknown-position = { $arg1 } の { $arg2 } 行目は、@lines で宣言した { $arg3 } 行の外です
diag-unknown-annotation = @{ $arg1 } は組み込みの注釈でも定義でもありません
diag-uncovered-line = { $arg1 } の { $arg2 } 行目は、どこからも参照されず、@notRecorded もありません
diag-removed-syntax = { $arg2 ->
    [none] { $arg1 } は言語から削除されました。代わりになる書き方はありません
   *[other] { $arg1 } は言語から削除されました。代わりに { $arg2 } を使ってください
}
diag-unknown-field = { $arg1 } に { $arg2 } という項目はありません
diag-reserved-name = { $arg1 } はコンパイラが意味を知っている名前なので、std の外では定義できません。別の名前を付けてください
diag-effect-lost = 「{ $arg1 }」をしても { $arg2 } は何も変わりません。「{ $arg1 }」が変える軸を持つ食材がありません
diag-effect-form = { $arg1 } の出力に { $arg2 } は書けません。出力は、食材の引数の名前と効果（axis: value、axis has item、部位の名前）か、引数なしの食材の名前で書きます
diag-declaration-kind = { $arg1 }（{ $arg3 }）はここに書けません。ここに書けるのは { $arg2 } です
diag-people-count = 食べる人は { $arg1 } 人ですが、人数は { $arg2 } 人です
diag-pick-unmatched = { $arg1 } 番目の食べる人の picks は、この選択の選択肢をちょうど 1 つ指す必要があります
diag-duration-missing = { $arg1 } に所要時間がありません。takes で書きます（takes 5 min、または takes と引数の名前）
diag-vessel-missing = この plate には器がありません。on で器を書くか、盛る料理に @vessel を付けます
diag-not-evaluated = 台所が無いので { $arg1 } の値が決まらず、この文は評価していません

## 文章の部品
heading-ingredients = 材料
heading-steps = 作り方
heading-shopping = 買い物リスト
heading-schedule = 段取り表
heading-prep = 下ごしらえ
heading-cook = 調理
heading-meal = 食事中
heading-notes = 注記
heading-gantt = ガント図
heading-contents = 目次
ingredient-line = { $name } { $amount }
amount-any = 適量
amount-unstated = 分量の記載なし
time-unstated = 時間の記載なし
amount-count = { $n }{ $counter }
amount-unit = { $n } { $unit }
range = { $lo }〜{ $hi }
duration = { $n } { $unit ->
    [s] 秒
    [min] 分
   *[h] 時間
}
list-join = { $first }、{ $rest }
steps-joined = { $first }、{ $then }
step-until = { $subject }が{ $stage }になるまで{ $act }（約 { $time }）
step-until-untimed = { $subject }が{ $stage }になるまで{ $act }
step-add-to = { $step } に{ $items }を加え、{ $next }
step-as-is = そのまま{ $next }
continued-object = それ
value-beaten = 溶き{ $x }
step-until-mixed = { $x }を、{ $subject }が{ $stage }になるまで{ $act }（約 { $time }）
step-until-mixed-untimed = { $x }を、{ $subject }が{ $stage }になるまで{ $act }
until-doneness-surface = 表面だけ焼けた状態
until-doneness-par = 半熟
until-doneness-done = 中まで火が通った状態
until-browning-light = うすく色づいた状態
until-browning-golden = きつね色
until-browning-dark = こげ茶色
until-browning-charred = 黒く焦げた状態
step-until-cue = { $x }を{ $cue }まで{ $act }（約 { $time }）
step-until-cue-untimed = { $x }を{ $cue }まで{ $act }
until-cue-fragrant = 香りが立つ
until-cue-translucent = 透き通る
until-cue-boiling = 煮立つ
until-cue-thickened = とろみがつく
sentence = { $text }。
counter-default = 個
counter-banana = 本
counter-cabbage = 玉
counter-naan = 枚
counter-egg = 個
counter-carrot = 本
counter-cucumber = 本
counter-onion = 個
note-while-warm = 温かいうちに出す
note-serve-within = { $time }以内に出す
note-chilled = 冷やしておく
note-frozen = 凍らせておく
note-just-before-serve = 出す直前に作る
step-with-notes = { $text }（{ $notes }）
wave-main = メイン
wave-dessert = デザート
cook-name = { $n }人目
value-slice = 薄切り
value-dice = 角切り
value-roll-cut = 乱切り
value-rough-chop = ざく切り
value-julienne = せん切り
value-bite-size = 一口大
value-mince = みじん切り
value-low = 弱火
value-medium = 中火
value-high = 強火

## 設備
kind-floor = 床
kind-counter = 調理台
kind-sink = シンク
kind-stove = コンロ
kind-gas-stove = ガスコンロ
kind-ih-stove = IH コンロ
kind-oven = オーブン
kind-microwave = 電子レンジ
kind-toaster = トースター
kind-oven-range = オーブンレンジ
kind-fridge = 冷蔵庫
kind-freezer = 冷凍庫
kind-dishwasher = 食洗機
kind-cutting-board = まな板
kind-knife = 包丁
kind-peeler = ピーラー
kind-frying-pan = フライパン
kind-pot = 鍋
kind-mixing-bowl = ボウル
kind-colander = ざる
kind-cooking-chopsticks = 菜箸
kind-ladle = お玉
kind-whisk = 泡立て器
kind-measuring-spoon = 計量スプーン
kind-rice-cooker = 炊飯器
kind-blender = ミキサー
kind-flat-plate = 平皿
kind-long-plate = 長皿
kind-deep-plate = 深皿
kind-donburi = 丼
kind-rice-bowl = 茶碗
kind-soup-bowl = 汁椀
kind-bowl = 鉢
kind-small-bowl = 小鉢
kind-small-plate = 小皿
kind-platter = 大皿
kind-glass = グラス
heading-settings = 設定
heading-kitchen = わが家の台所
heading-options = 今日の条件
heading-places = 場所
heading-tools = 道具
heading-tableware = 器
heading-kitchen-text = 台所のテキスト
heading-options-text = 条件のテキスト
field-count = 数
field-capacity = 容量
field-work-spots = 作業の場所の数
field-burners = 口の数
field-max-temp = 最高温度
field-diameter = 直径
field-servings = 人数
field-cooks = 作り手の人数
field-cleanup = 片付け
field-serve-at = 出す時刻（開始から）
field-prefer = 優先すること
field-diners = 一人ひとりの条件
field-strict = 厳しい検査
field-allow = 許す診断
field-warn = 警告にする診断
field-deny = エラーにする診断
value-none = しない
value-before-meal = 食事の前に
value-after-meal = 食事の後に
value-fewer-washes = 洗い物を減らす
value-less-waiting = 待ち時間を減らす
value-fewer-tools = 道具を減らす
value-steady-pace = 一定の速さで進める
value-off = しない
value-on = する

## 段取り表の部品
schedule-title = { $dish }の段取り表
by-cook = （{ $n }人目）
unattended-note = （放置）
serve-chapter = { $wave }を出す（{ $time }）
heading-cleanup = 片付け
unit-numbered = { $name } { $n }
clean-wash = { $tool }を洗う
clean-rinse = { $tool }をすすぐ
clean-soak = { $tool }を浸け置きする
clean-wipe = { $tool }を拭く
clean-run = 食洗機で{ $tool }を洗う
preheat = { $tool }を{ $temp }℃に予熱する
preheat-pan = { $tool }を{ $heat }で温める
preheat-oil = 油を{ $temp }℃に熱する
temperature = { $n }℃
time-from = { $time }〜
variant-pot = 鍋
variant-cooker = 炊飯器
variant-microwave = 電子レンジ
variant-pan = フライパン
variant-toaster = トースター
reason-earlier = { $other }より早く終わるため
reason-unavailable = { $other }が使えないため
dirt-raw-meat = 生肉
dirt-raw-fish = 生魚
dirt-raw-egg = 生卵
dirt-soil = 土
dirt-oil = 油
dirt-starch = でんぷん
dirt-odor = におい
dirt-stain = 色素
dirt-scorch = 焦げ
dirt-light = 軽い汚れ
dirt-allergen = アレルゲン
dirt-of = { $dirt }（{ $kind }）
allergen-shrimp = えび
allergen-cashew = カシューナッツ
allergen-crab = かに
allergen-walnut = くるみ
allergen-wheat = 小麦
allergen-buckwheat = そば
allergen-egg = 卵
allergen-milk = 乳
allergen-peanut = 落花生
value-raw = 生
value-per-person = 一人ずつ
