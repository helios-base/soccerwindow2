# フォーメーションエディタの Undo と操作マニュアル 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-11-28 |
| 最終更新日 | 2026-11-30 |
| 対象 | `develop` (`206160e`)。librcsc は、調べたときは `develop` の `4291244`。Phase 1 からは、前提の作業 (§4 の初め) を取り込んだ `develop` の `8684789` 以降 |
| ブランチ | `feature/formation-undo`。`develop` の `206160e` から、ユーザが GitHub で作った |
| 計画 ID | SW2-02 |
| 計画 Issue | https://github.com/helios-base/soccerwindow2/issues/109 |
| 関連 | librcsc の前提の作業の Issue https://github.com/helios-base/librcsc/issues/124 (§4 の初め)。librcsc の `rcsc/formation/` (`Formation`、`FormationData`、`FormationDT`) |

## Phase と Issue

| Phase | 内容 | 実装の記録 | Issue |
|---|---|---|---|
| 1 | 履歴の仕組みと、データとロールの Undo/Redo (§4.1。D1、D2、D5、D6、S1〜S13、S18〜S22) | 4.1.2 (2026-11-29) | https://github.com/helios-base/soccerwindow2/issues/110 |
| 2 | フィールドの操作の Undo/Redo と、メインの窓からのキー (§4.2。D1、D7、S11、S14、S15) | 4.2.2 (2026-11-30) | https://github.com/helios-base/soccerwindow2/issues/111 |
| 3 | 操作マニュアル (日本語と英語、スクリーンショット) (§4.3。D3、D4、D8〜D10、S16、S19) | 4.3.2 (2026-11-30) | https://github.com/helios-base/soccerwindow2/issues/112 |

## 1. 目的と方針

- soccerwindow2 に内蔵されている FormationEditor には Undo がない。そのため、編集のミス (誤った Replace や Delete、並べ替え、ボールを動かして手で並べた選手の位置を失うなど) を打ち消す作業が煩雑だった。Undo/Redo を入れ、ミスを手早く打ち消せるようにする。
- 方式: 状態の写し (スナップショット) を履歴に積む (S1)。操作ごとの逆操作は書かない。
- 取り消せる範囲 (D1): ファイルに保存される内容 (学習データとロール) の変更と、フィールドでの手の操作。
- 操作: Edit メニューとキー (D2)。
- 1 回の操作は、すべて成功するか、何も変えないかのどちらかにする (S7)。今は一部だけ成功して黙る操作があり、履歴の 1 手と食い違うため。
- 写しと復元を単純にするため、librcsc に小さな変更 (`FormationData` のコピー、対の番号のまとめての設定、読み込んだ対の番号の整え) を入れる (D5、D6、S17、§4 の初め)。librcsc の作業は librcsc の Issue として行い、`develop` に入れてから Phase 1 を始める。
- ついでに、操作が分かりにくいため、FormationEditor の操作マニュアルを、日本語と英語の両方で、スクリーンショットをつけて書く (D3、D4)。

## 2. 現状 (`develop` の `206160e`、librcsc の `4291244`)

### 2.1 フォーメーションの仕組み

- 学習データは、ボールの位置と、それに対する 11 人の位置の組である。`FormationDT` は、ボールの位置を頂点とする Delaunay の三角形分割を作り、ボールを含む三角形の中で線形補間して、未知のボールの位置に対する配置を求める。
- `.conf` は、ロール (名前、種類、左右、対の番号) と学習データを持つ。
- FormationEditor は、ボールの位置と選手の配置の編集、それらから作る三角形分割、ボールを動かしたときの配置の確認を、画面の上で行う。

### 2.2 モデル `FormationEditData`

`src/model/formation_edit_data.{h,cpp}`。Qt を使わない (ライブラリ `model`)。

- 持つもの: `M_formation` (ロールの配列と学習した模型)、`M_formation_data` (学習データ。`std::list<Data>`)、`M_triangulation`、`M_current_state` (フィールドに出ている 1 組)、`M_current_index`、選択の状態、`M_modified`。
- 編集の操作: `addData`、`insertData`、`replaceData`/`replaceBall`/`replacePlayer` (Pair Mode では対のデータも置き換え、なければ足す)、`deleteData`、`changeDataIndex`、`updateRoleData`/`updateRoleType`、`moveBallTo`、`movePlayerTo` (Pair Mode では対の選手も動かす)、`selectObject`/`moveSelectObjectTo`/`releaseObject`、`reverseY`、`openData`。データの操作は、最後に `fitModel()` (学習、選手の位置、三角形分割) を呼ぶ。
- 調べて分かった不具合:
  - `addData()` は誤り ("Too near data" など) を捨てる。フィールドの 1 組を最後のデータに替え、学習して、成功として返す。
  - `insertData()` は、Pair Mode でボールが中央 (|y| < 0.5) にあっても対のデータを入れようとする。そのため、1 つめのデータを入れた後に "Too near data" で失敗し、学習しないまま返る。
  - `replaceData()` は、Pair Mode で対のデータを足せなくても成功として返る (一部だけ成功)。
  - `openData()` は、読み込みに失敗すると、途中まで読んだデータと学習していない模型を残す。
  - Apply は、対の入れ替えに黙って失敗する (2.3 の `setPositionPair()` の制約)。
  - `M_modified` は、`fitModel()` とロールの更新で無条件に真になる (Apply を押すだけで「変更あり」になる)。

### 2.3 librcsc (`4291244`)

- `FormationData` はコピーできない (コピーのコンストラクタと代入が `delete`。コメントは「not used」)。データを足す操作は、既存のデータから 0.5 m 未満のボールの位置と、128 個を超えるデータを拒む。
- `Formation::setPositionPair()` は、ほかの選手がすでに対にしている番号を拒み、相手の欄も書き換える。そのため、対の入れ替え (2↔3、4↔5 から 2↔4、3↔5 へ) を 1 人ずつ設定すると失敗する。`setRole()` は、名前と種類を書いた後に失敗を返す。11 人分の対をまとめて設定する関数はない。
- `FormationData` の `data()`、`replaceData()`、`removeData()`、`changeDataIndex()` は、添字の範囲を `size() < idx` で調べるので、`idx == size()` を受け付けて末尾の次を触る (未定義の動作)。soccerwindow2 からは起きない。
- (2026-11-28、librcsc の前提の作業の中で分かった) フォーメーションのファイルの対の番号 `-1` は、「相手がこの選手を指す」という印である。
  - パーサは `setPositionPair()` を 1 人ずつ呼び、`setPositionPair()` は相手の欄にも番号を書く。
  - そのため、`-1` の選手が、それを指す選手より後にあると、相手の欄に書かれた番号を `-1` が上書きし、片方向の対が残る (例: 2 の対が 3 で、3 が -1)。
  - JSON の形式のパーサは、対の整合を確かめない。
  - 片方向の対が残ると、FormationEditor のパネルに `-1` が出て、何も変えずに Apply しても、窓の整合の確かめ (`checkConsistency()`) で "Inconsistency detected." になる。写しの対を、L2 の関数 (S17) で戻すこともできない。
- soccerwindow2 の CI は、librcsc の `develop` を取ってきてビルドする。`configure` と CMake は librcsc の版を調べず、文書は最新の librcsc (`develop`) を求めている (`docs/plan/2026-11-25-00_rcg-load-in-memory.md` の D4 と同じ)。

### 2.4 窓 `FormationEditorWindow` とフィールド

- 別の窓 (`QMainWindow` に `Qt::Dialog`) である。Edit メニューには、Undo/Redo の置き場のコメントだけがある。各スロットは、番号の範囲、一覧、パネルの更新と `editorUpdated()` を、それぞれ繰り返している。
- 番号のスピンボックスの `setRange()` は値を丸めて `valueChanged` を出す。それが `selectData()` → `setCurrentIndex()` を呼び、Player Auto Move がオンならフィールドの 1 組をデータで上書きする。一覧の `updateData()` の行の削除も、`currentItemChanged` → `dataSelected` で同じことを起こす。最後のデータを消すと番号がずれる、などの不具合のもとになっている。
- フィールド (`FieldCanvas`、メインの窓) の操作: 左ボタンで選手とボールのドラッグ、右ボタンでボールの移動、Ctrl+左ドラッグで視点の移動。
  - 左ボタンを押すと、`selectObject()` が、押した位置 (丸めもスナップもしない、最大 1.5 m ずれた位置) をそのまま書く。
  - 離したときはシグナルを出さない。
  - 手の操作はメインの窓で行うので、キーの入力もメインの窓に行く。
- Ball Sync Move がオンなら、フィールドを描くたびに `MainData::syncFormationEditBall()` が `moveBallTo()` を呼ぶ。
- New、Open formation、Clear All は、`FormationEditData` をまるごと作り直す。Open training data は、同じオブジェクトの `openData()` を呼ぶ。

### 2.5 文書、テスト、CI

- FormationEditor のマニュアルはない (README に「Provides a formation editor.」とあるだけ)。`docs/export.md` は英語だけ、`docs/icons.md` と `docs/icons.en.md` は日英。
- テストは、`gui_smoke` の FormationEditor のアイコンの確認と、`field_canvas_render` の「出力でデータが変わらない」だけで、編集のテストはない。
- CI は `develop` と `master` へのプッシュと PR で動く。作業ブランチでは `workflow_dispatch` で手動で走らせる (`docs/plan/2026-11-28-00_frame-export.md` の D6 と同じ)。

## 3. 決定事項

### 3.1 ユーザの決定

| # | 内容 | 決めた日 |
|---|---|---|
| D1 | 取り消せる範囲は、データとロールの変更 (データの追加・挿入・置換・削除・並べ替え、一覧での座標の編集、学習データの読み込み、Apply) と、フィールドの手の操作 (選手とボールのドラッグ (1 回で 1 手)、右ボタンでのボールの移動、ReverseY)。Ball Sync Move による移動と、データの選択 (一覧と番号) は含めない (Claude の案のとおり)。<br>ボールの移動の手の単位は、D7 で変えた | 2026-11-28 (計画の作成の前) |
| D2 | Undo/Redo は Edit メニューとキーだけにし、ツールバーのボタン (新しいアイコン) は置かない (Claude の案のとおり) | 2026-11-28 (計画の作成の前) |
| D3 | マニュアルは、日本語の `docs/formation-editor.md` と英語の `docs/formation-editor.en.md`。節の並びを同じにする (Claude の案のとおり) | 2026-11-28 (計画の作成の前) |
| D4 | マニュアルにスクリーンショットを入れる (`docs/images/`) (Claude の案のとおり) | 2026-11-28 (計画の作成の前) |
| D5 | librcsc は、必要に応じて変えてよい (計画の案を確かめたときのユーザの指示)。入れる変更は S17 | 2026-11-28 (計画の作成の前) |
| D6 | L2 の関数の条件 (正の対は互いを指す) はゆるめない。片方向の対 (2.3) が残らないように、librcsc の読み込みを直す (S17 の L4) | 2026-11-28 (librcsc の前提の作業の中で、ユーザが指示した) |
| D7 | ボールの移動 (ドラッグと右ボタン) は、続けた移動を 1 手 "Move Ball" にまとめる。何度動かしても、Undo 1 回で動かし始める前 (手で並べた選手の位置を含む) に戻る。ほかの操作 (記録する操作、Undo、Redo) をはさむと、次のボールの移動は新しい 1 手になる。動かし始めと同じ状態に戻ったら、手を残さない (Claude の案のとおり)。ボールの移動を記録しない案と比べて選んだ。モデルの動きを確かめるためにボールを何度も動かすと、1 回ごとの手で履歴が埋まり、前の編集が 100 手の上限で押し出されるため | 2026-11-30 (Phase 2 の画面の確認のときに、ユーザが、ボールの移動を Undo の対象にすることへの違和感を示した) |
| D8 | マニュアルのスクリーンショットは、offscreen で撮るプログラムで撮る (§3.3。Claude の案のとおり)。UI が変わっても同じ手順で撮り直せる | 2026-11-30 (Phase 3 の初め) |
| D9 | マニュアルの例とスクリーンショットには、HELIOS-Base の `src/formations-dt/normal-formation.conf` を使う (§3.3)。リポジトリには写さず、撮るプログラムにパスを渡す | 2026-11-30 (Phase 3 の初め) |
| D10 | マニュアルを書くために画面とコードを照らし合わせて見つけた点 (S16) のうち、次を Phase 3 で直す。(1) 文言の食い違いと誤字 (Insert Data のステータスの文は「後に入れる」だが実際は前に入る、Fit Model のステータスの文の誤字と二重の設定、「Movalble」、窓のタイトルの「FormationEditor」の揺れ、句点やファイルのフィルタの揺れ)。(2) データの一覧の X の列が切れる。(3) 保存の確認で Yes を選び、保存のダイアログを取り消すと、変更を捨てて閉じる。(4) 一覧の行を上へドラッグすると示した位置より 1 つ上に入る、一覧の Index の列が編集できる、グリッドの幅のスピンボックスが使われる範囲 (2.0) を超えて 3.0 まで選べる。直さない点は `docs/todo.md` に記録し、マニュアルには今の動きを書く | 2026-11-30 (Phase 3 の中で、Claude が見つけた点を示したとき) |

### 3.2 設計上の判断 (Claude)

計画の確定のときに、ユーザが確かめる。

| # | 内容 | 理由 |
|---|---|---|
| S1 | スナップショット方式: 1 手ごとに、学習データの写し、ロール (名前、種類、対)、フィールドの 1 組、今の番号を積む | Pair Mode で 2 つのデータに触れる操作、置換で足す場合、学習のやり直しなど、逆操作を正しく書くのが難しい。データは最大 128 個 × 12 点 (1 手で約 25 KB) と小さい |
| S2 | 履歴は `FormationEditData` の中に持つ。New、Open formation、Clear All では、作り直すので空になる。Open training data は 1 手 "Open Training Data" として取り消せる | ファイルを開き直したら、前の履歴は意味を持たない。学習データの読み込みは、全データを置き換える破壊的な操作 |
| S3 | 履歴は、Qt を使わない C++ のクラス `FormationEditHistory` (`src/model/formation_edit_history.{h,cpp}`、新規) にする。`QUndoStack` は使わない | model のライブラリは Qt を使わない。窓なしで直接テストできる |
| S4 | 学習データの写しと復元は、`FormationData` のコピー (S17 の L1) で行う。復元の手順: 写しのコピーを学習データにする → ロールを戻す (S5) → 学習と三角形分割をやり直す → フィールドの 1 組と番号を写しのとおりに戻す (`updatePlayerPosition()` は呼ばない) | データを 1 つずつ入れ直す方法は、librcsc の `addData()` の制約に頼ることになる。コピーなら、制約によらず同じものに戻る |
| S5 | ロールの対の番号は、11 人分をまとめて確かめて設定する librcsc の関数 (S17 の L2) で戻す。名前と種類は 1 人ずつ戻す。Apply も、パネルの 11 人分の対を、同じ関数でまとめて設定する (対の入れ替えが効くようになる) | 1 人ずつ設定すると、`setPositionPair()` の制約で、対の入れ替えが黙って失敗する (2.3) |
| S6 | 履歴の上限は 100 手。超えたら古いものから捨てる。新しい編集をすると、Redo の履歴を捨てる | 記憶は最大約 2.5 MB |
| S7 | 1 回の操作は、すべて成功するか、何も変えないかのどちらかにする。記録の始めに写しを取り、操作の一部が失敗したら写しに戻して誤りを出す。`addData()` は最初の誤りを返す。`insertData()` は、Pair Mode でもボールが中央 (\|y\| < 0.5) なら対を入れない (`addData()` と同じ)。Pair Mode の置換で対のデータを足せないときは、置換の全体を誤りにする | 一部だけ成功すると、1 手の内容と画面が食い違う。今の不具合 (2.2) も直る |
| S8 | 1 回の操作を 1 手にする (Pair Mode の 2 つのデータ、Apply の 11 人分のロールと位置)。内容もフィールドも変わらない操作 (失敗した操作、変化のない Apply、Fit Model) は積まない。記録は入れ子にでき (深さを数え、外側の終わりで 1 手にする)、記録の途中の Undo は断る | 1 回の Undo で 1 回の操作が戻る。空の手で Undo が効かないように見えるのを防ぐ。Apply の中でロールの更新が呼ばれる |
| S9 | 変更の有無 (`isModified()`) は、最後に開いた・保存した内容 (データとロール。データの通し番号 `index_` は比べない) と今の内容が違うかで決める。新規は、保存するまで変更あり | Undo で保存した状態に戻ったら、閉じるときに保存を尋ねない。Apply を押すだけで変更ありになる今の動きも直る |
| S10 | Edit メニューの先頭に Undo と Redo を置く (`setShortcuts( QKeySequence::Undo / Redo )`。Linux では Ctrl+Z と Ctrl+Shift+Z)。Ctrl+Y は足さない。項目の名前に、次に取り消す操作の名前を出し ("Undo Add Data")、取り消せないときは無効にする。`objectName` を付ける | 標準のキー。Ctrl+Y は Linux の入力欄が受け取らないので、入力中に Redo が動いてしまう。テストは `findChild()` で取る (public のメンバを増やさない) |
| S11 | ドラッグの間と、一覧の値を編集している間は、Undo/Redo をしない | 途中の状態と履歴が食い違う。開いている編集欄の古い値が、後から書き込まれる |
| S12 | 操作と Undo/Redo の後の表示の更新を 1 つの関数にまとめ、既存のスロットもそれを使う。番号のスピンボックスと一覧のシグナルを止めて (`QSignalBlocker`) から、一覧、番号の範囲と値、パネル、Undo/Redo の項目を更新し、`editorUpdated()` を出す。Undo/Redo の項目は、窓が隠れていても更新する | `setRange()` と一覧の更新が選択のシグナルを出し、戻した状態を上書きする (2.4)。今の番号のずれも直る |
| S13 | 窓のテストは、`test/data/` のフォーメーションの `.conf` を、コマンドラインの `--fedit-conf` と同じ入口で開く (細部は Phase 1 で決める)。テストは、窓を作った後に Pair Mode などの値を決め、終わりに戻す | New はモーダルのダイアログを出す。窓のコンストラクタが、設定から値を読み直す |
| S14 | Phase 2 で、フィールドの操作を次のように記録する。ドラッグは、押したときに記録を始め、離したときに状態が変わっていれば 1 手にする ("Move Ball"、"Move Player 7")。左ボタンを押すだけでは位置を書かない (最初のマウスの移動で、スナップと Pair Mode を通して置く)。離したときにシグナルを出し、Undo の項目を更新する。右ボタンでのボールの移動は、記録するモデルの関数を新しく作って呼ぶ。`moveBallTo()` の中では記録しない。ReverseY は 1 手にする。<br>2026-11-30: ボールの移動は、D7 で、続けた移動を 1 手にまとめることにした | 動かさないクリック (ダブルクリックを含む) で 1 手が積まれない。`moveBallTo()` は Ball Sync Move と Apply からも呼ばれる (D1) |
| S15 | Phase 2 で、Undo/Redo のキーを、FormationEditor を表示している間はメインの窓 (フィールド) でも効くようにする (`Qt::ApplicationShortcut`)。窓を隠すときは項目を無効にする。入力欄、スピンボックス、一覧の編集欄の中では、それらの Undo が優先する | 手の操作はメインの窓で行う (2.4)。Ctrl+Z は今どの窓でも使っていない (Z はズーム)。メニューバーがネイティブのとき (グローバルメニュー) は、隠れていても項目が見えている扱いになる |
| S16 | マニュアルの例と画面の文言は、実際のアプリで確かめて書く。書く中で見つけた、動きと文言の食い違い (例: Insert Data のステータスの文は「今のデータの後に入れる」だが、実際は前に入る) はユーザに示し、直すか `docs/todo.md` に記録するかを決める。Ball Sync Move がオンのときは、Undo の後もボールがログに合わせて動くことを書く | マニュアルと実物を一致させる |
| S17 | librcsc に入れる変更 (§4 の初め): L1 `FormationData` のコピーのコンストラクタと代入を既定のものにする。L2 `Formation` に、11 人分の対の番号をまとめて確かめて設定する関数を足す (範囲 -1〜11、自分を指さない、正の対は互いを指す。正しくなければ何も変えずに false)。L3 `FormationData` の添字の範囲の誤り (2.3) を直す。L1 と L2 は追加なので、librcsc を使うほかのプログラムには影響しない。<br>2026-11-28 (librcsc の前提の作業の中で) の追加: L4 フォーメーションのファイルから読んだ対の番号を、必ず互いを指す形にする。`FormationParser::checkPositionPair()` で、指されている `-1` を、指している選手の番号に置き換え、L2 の関数で確かめる。JSON の形式のパーサもこれを呼ぶ (D6)。L4 で、`-1` の選手が後にあるファイルの対は互いを指す形で読まれ、対が整合しない JSON のファイルは読めなくなる (helios-base のフォーメーションのファイル 42 個は、変更の前後で同じに読める)。<br>実際の形: L1 は、移動のコンストラクタと代入も既定のものにした。L2 は `bool Formation::setPositionPairs( const std::array< int, 11 > & pairs )` で、誰からも指されない `-1` は認め、指されている `-1` は拒む | L1、L2 で、soccerwindow2 の側の回避策 (データの入れ直し、対を 0 にしてからの入れ直し) が要らなくなる。L3 は調べる中で見つけた不具合で、同じファイルなので一緒に直す。L4: 片方向の対が残ると、写しの対を L2 の関数で戻せない (2.3) |
| S19 | L4 の後は、開いたフォーメーション、New の既定のロール、Apply のどれでも、対の番号は L2 の条件を満たす。Apply の前の窓の整合の確かめ (`checkConsistency()`) は、L2 の条件に左右の条件を加えたもので、今のまま使う。そのため、写しの対の復元 (S5) は失敗しない前提で作り、soccerwindow2 の側で対の番号を整える処理は書かない。復元が失敗したら、内部の誤りとして何も変えない。L4 による読み込みの変化 (`-1` の選手が後にあるファイルは互いを指す形で読まれ、何も変えない Apply が誤りにならない。対が整合しない JSON のファイルは開けない) を、RELEASE_NOTES とマニュアルの「困ったとき」に書く | 写しはどれも L2 の条件を満たすので、整える処理は要らない。読み込みの変化は、使う人に見える |
| S20 | Undo の項目に出す操作の名前 (§3.3。Phase 1 の初めに決めた): "Add Data"、"Insert Data"、"Replace Data"、"Delete Data"、"Change Data Index" (並べ替え)、"Edit Ball" と "Edit Player N" (一覧での座標の編集)、"Open Training Data"、"Apply"。Phase 2 の操作は、S14 のとおり "Move Ball" と "Move Player N"、ReverseY は "ReverseY" とする。項目は "Undo <名前>"、"Redo <名前>" とし、戻せないときは "Undo"、"Redo" にする | メニューの項目と同じ語にして、どの操作が戻るかを分かるようにする。UI は英語だけで、model のライブラリは Qt を使わないので、名前は英語の `std::string` で持つ |
| S21 | 窓のテストの入口 (S13 の細部。Phase 1 の初めに決めた): テストの中で `MainData` と `FormationEditorWindow` を作り (メインの窓は作らない)、`Options::parseCmdLine()` に `--fedit-conf test/data/formation_undo.conf` を渡してから、`openFilesByOption()` で開く。モーダルのダイアログ (New の方式の選択、警告) は、テストのタイマで閉じて種類を記録する | コマンドラインと同じ入口で、public のメンバを増やさずに開ける (`parseCmdLine()` はほかのテストも使っている)。警告が出たときに、テストが待ち続けずに失敗する |
| S22 | 写しの比較 (`hasSameContents()`、`isSameAs()`) では、座標をファイルに保存する精度 (`FormationData::PRECISION`、0.01) で比べる。両方の値を `FormationData::round_xy()` で丸めてから `==` で比べる (Phase 1 の確認で、ユーザの指摘を受けて決めた) | 座標は、ファイルからの読み込み (librcsc が `round_xy()` で丸める) とエディタの操作 (同じ式で丸める) で、ふつうは同じ値になる。ただし、グリッドへの吸着は値を「整数 × グリッドの幅」で作るので、同じ位置でも下の桁が違うことがある (グリッド 0.1 で 3 × 0.1 = 0.30000000000000004、ファイルの 0.3 は 0.29999999999999999)。値の `==` では、見た目も保存の内容も変わらない手が積まれ、閉じるときに保存を尋ねる。差の閾値 (\|a − b\| < ε) より、「保存の内容が同じか」という S9 の意味にそのまま合う。吸着の後に丸め直すだけでは、丸めない経路 (Phase 2 で直す `selectObject()` など、2.4) が残る |
| S18 | soccerwindow2 は、librcsc の版を `configure` と CMake で調べない。L1、L2 のない古い librcsc ではコンパイルに失敗することを、RELEASE_NOTES と `docs/build.md` に書く | `docs/plan/2026-11-25-00_rcg-load-in-memory.md` の D4 と同じ。文書は既に最新の librcsc (`develop`) を求めている (2.3) |

### 3.3 Phase の初めに決めること

- Phase 1: Undo の項目に出す操作の名前の文言。窓のテストでフォーメーションを開く入口の細部 (S13)。→ S20、S21 に決めた (2026-11-29)。
- Phase 3: スクリーンショットの撮り方 (offscreen で撮る仕組みを作るか、ユーザの画面で撮るか) と、使うフォーメーション。→ D8、D9 に決めた (2026-11-30)。

## 4. 設計

各 Phase の実装の記録 (`#### 4.N.2 実装 (YYYY-MM-DD)`) は、その Phase の実装と同じコミットで足す。soccerwindow2 に依存するリポジトリはないので、追従 Issue は作らない。

librcsc の前提の作業:

- 内容: S17 の L1〜L4 と、librcsc でのテスト。規模が小さいので、librcsc には計画書を作らず、Issue https://github.com/helios-base/librcsc/issues/124 として扱う。L4 は、作業の中で足した (D6)。
- 結果: librcsc の `develop` の `8684789` に取り込まれた。経過は librcsc の Issue に記録されている。
- 進め方: 作業は librcsc のリポジトリで、librcsc の規則に従って行う (Claude が作業範囲への追加を受けるか、librcsc での別のセッションで行う)。
- Issue の結び方: librcsc の Issue を計画 Issue のサブ Issue にし (この計画と一体の作業のため)、Phase 1 の Issue に blocked by を付ける。Phase 1 は、librcsc の Issue が閉じて `develop` に取り込まれてから始める (soccerwindow2 の CI が librcsc の `develop` を使うため)。
- 手元の確かめ: 取り込みの前に、librcsc の作業ブランチをビルドして `~/.local` に入れ、soccerwindow2 の試しのビルドで確かめてよい。Phase 1 の前に、`~/.local` の librcsc が `8684789` 以降であることを確かめる。

### 4.1 Phase 1: 履歴の仕組みと、データとロールの Undo/Redo

#### 4.1.1 設計

- `FormationEditHistory` (新規):
  - 1 手は {名前、写し}。関数は `push()`、`canUndo()`/`canRedo()`、`undoLabel()`/`redoLabel()`、`takeUndo( 今の写し )`/`takeRedo( 今の写し )`、`clear()`、上限 (S6)。
  - 写しの型 `FormationEditState` は、学習データのコピー (`std::shared_ptr< const FormationData >`)、ロールの 3 つの配列、フィールドの 1 組、今の番号を持つ。
  - 内容 (データとロール) を比べる関数も置く (`RoleType` には `==` がないので、種類と左右を比べる)。
- `FormationEditData` に足すもの:
  - 写しを作る関数と戻す関数 (S4、S5)
  - 記録の始めと終わり (入れ子、失敗したら戻す、変わったときだけ積む。S7、S8)
  - `undo()`、`redo()`、`canUndo()` など
  - 保存した内容の写しと、`isModified()` (S9)
- 記録する操作: 追加、挿入、置換、座標の置換、削除、並べ替え、学習データの読み込み。`addData()` と `insertData()` と置換を直す (S7)。
- `FormationEditorWindow::applyToField()`: ロールと位置の変更を 1 手 "Apply" にし、対の番号は S5 の関数でまとめて設定する。
- 窓:
  - Undo/Redo の項目 (S10)
  - 表示の更新の関数 (S12)
  - 一覧の編集中の判定 (`FormationDataView` に小さな関数を足す。S11)
  - テストのための `objectName` (Undo、Redo、Add Data、番号のスピンボックス、一覧)
- ビルド: `src/model/CMakeLists.txt`、`src/model/Makefile.am`、`test/CMakeLists.txt`、ルートの `Makefile.am` の `EXTRA_DIST` (テストのファイルとデータ)。
- `RELEASE_NOTES.md` に日付つきで足す (Undo/Redo、直した不具合、必要な librcsc (`develop` の `8684789` 以降)、L4 による読み込みの変化。S18、S19)。`docs/build.md` に必要な librcsc を書く。

#### 4.1.2 実装 (2026-11-29)

4.1.1 のとおり実装した。計画から決めたことも書く。

- `FormationEditState` と `FormationEditHistory` (`src/model/formation_edit_history.{h,cpp}`、新規):
  - 写しは、学習データのコピー (`std::shared_ptr< const FormationData >`)、ロールの名前、種類、対の番号の配列、フィールドの 1 組、今の番号を持つ。`hasSameContents()` はデータ (`index_` は比べない) とロールを、`isSameAs()` はフィールドの 1 組と番号も比べる。座標は、ファイルに保存する精度で比べる (S22)。
  - 1 手は {名前、戻る先の写し}。Undo の手の写しは操作の前の写し、Redo の手の写しは Undo する前の写し。100 手を超えたら古い手を捨てる。Undo は `undoState()` で戻す先を見て、戻せたら `undone( 今の写し )` で手を Redo の側に移す (Redo も同じ)。戻すのに失敗したときに履歴が動かないように、見ることと移すことを分けた。
  - 記録 (S7、S8) も履歴が持つ (4.1.1 では `FormationEditData` に置く設計だったが、1 手の作り方を履歴にまとめた)。`beginRecord( 名前、前の写し )` で記録を始め、`endRecord( 今の写し )` で終える。記録は入れ子にでき、内側も前の写しを持つ。外側の終わりで、前の写しと今が違うときだけ 1 手にする。`cancelRecord()` は 1 手にせずに前の写しを返す (内側の取り消しは内側の分だけ)。記録の途中は Undo と Redo をしない (`canUndo()` と `canRedo()` が false)。1 手を積むのは記録の終わりだけで、直接積む関数は private にした。
- `FormationEditData`:
  - `makeState()` と `restoreState()` (S4、S5): 対の番号を先に `setPositionPairs()` で戻し、失敗したら何も変えずに false を返す (S19)。続けて名前と種類、学習データのコピー、学習と三角形分割、フィールドの 1 組と番号を戻す。
  - 記録の `beginEdit( 名前 )`、`endEdit()`、`cancelEdit()` を public にした (Phase 2 で、ドラッグの押す・離すから呼ぶ)。これらは写しを作って履歴の記録に渡し、取り消しでは履歴が返す前の写しに戻す。各操作は、`formation_edit_data.cpp` の中だけのクラス `RecordScope` で包む。`RecordScope` は作るときに記録を始め、`commit()` しないまま消えると取り消すので、途中で誤りを返すと前の状態に戻る (S7)。
  - 記録する操作は、addData、insertData、replaceData、replaceBall、replacePlayer、deleteData、changeDataIndex、openData、applyRolesAndPositions (名前は S20)。Fit Model は内容を変えないので記録しない (S8)。
  - S7 の修正: addData は最初の誤りを返す。insertData は、Pair Mode でもボールが中央 (\|y\| < 0.5) なら対を入れない。replaceDataImpl は、対のデータを足せないと誤りを返す。openData は新しい `FormationData` に読んでから入れ替え、失敗したら何も変えない (三角形分割も消さない)。
  - `M_modified` をやめ、`isModified()` を、開いたとき・保存したときの写しとの `hasSameContents()` で決める (S9)。新規は保存するまで変更あり。
  - `undo()`、`redo()`、`canUndo()` と `canRedo()` (記録の途中は false)、`undoName()`、`redoName()`、`history()` (読むだけ。テストで手の数を見る)。
  - `updateRoleData()` と `updateRoleType()` を消し、Apply のための `applyRolesAndPositions( 名前、種類、対、ボール、11 人の位置 )` を足した。対は `setPositionPairs()` でまとめて設定し、名前と種類は 1 人ずつ設定し、位置は丸める。スナップと Pair Mode は使わない (今までの Apply が、モードを一時的に切って `moveBallTo()` と `movePlayerTo()` を呼んでいたのと同じ)。名前が空なら誤りにし、設定した対も戻す。
- `FormationEditorWindow`:
  - Edit メニューの先頭に Undo と Redo を置き、その後に区切りを置いた (S10)。`objectName` は `formation_editor_undo` と `formation_editor_redo`。項目の名前は `updateUndoActions()` で "Undo <名前>"、"Redo <名前>" にし、戻せないときは "Undo"、"Redo" で無効にする。
  - `updateViewsAfterEdit()` (S12): 番号のスピンボックスと一覧のシグナルを `QSignalBlocker` で止めてから、一覧、番号の範囲と値、一覧の選択を直す。続けてパネル、Undo と Redo の項目を更新し、`editorUpdated()` を出す。データの操作、Undo、Redo、Apply、Fit Model、Open formation、Open training data、New のスロットはこれを使う。Clear All と、窓を表示したとき (`showEvent()`) は、Undo と Redo の項目を更新する。
  - Undo と Redo のスロットは、一覧の値を編集している間 (`FormationDataView::isEditing()`、新規) は戻さず、ステータスバーに知らせる (S11)。戻したら、ステータスバーに "Undo <名前>" を出す。
  - Apply (`applyToField()`): `checkConsistency()` の後、パネルの値を集めて `applyRolesAndPositions()` を 1 回呼ぶ。数でない座標は今の位置のままにする (今までと同じ)。
  - テストのための `objectName`: Add Data (`formation_editor_add_data`)、Delete Data (`formation_editor_delete_data`)、番号のスピンボックス (`formation_editor_index`)、一覧 (`formation_editor_data_view`)、Apply のボタン (`formation_editor_apply`)。Delete Data と Apply のボタンは、4.1.1 の一覧に足した。
  - Delete Data のスロットの `setCurrentIndex( -1 )` は、モデルの deleteData が番号を -1 にするので消した。
- テストのデータ `test/data/formation_undo.conf` (JSON。左右対称の 5 つのデータ。3 の対は -1 で、3 を指す 2 より後にある。§6)。
- テスト `formation_edit_history` (新規、20 の試験) と `formation_editor_window` (新規、8 の試験)。窓のテストは S21 の入口で開く。New の後は、古いデータが破棄されたことを `std::weak_ptr` で確かめる (新しいデータが同じアドレスに作られることがあり、ポインタの比較では確かめられない)。
- ビルド: `src/model/CMakeLists.txt`、`src/model/Makefile.am`、`test/CMakeLists.txt`、ルートの `Makefile.am` の `EXTRA_DIST`。
- 文書: `RELEASE_NOTES.md` (2026-11-29)、`docs/build.md` (必要な librcsc を 2026-11-28 (PR #125) 以降にし、テストの一覧に 2 つを足した)。
- 確かめたこと (2026-11-29):
  - CMake の Qt 6.4.2 と Qt 5.15.13 のビルドで、警告なしにビルドでき、`ctest` のテスト 22 個 (新しい 2 つを含む。`monitor_client_live` は飛ばす) がすべて通った。`gui_smoke` のショートカットの重なりの試験も通った。窓のテストを 15 回続けて走らせ、毎回通った。
  - 修正を外すとテストが失敗することを確かめた: 表示の更新でシグナルを止めない (`fieldKeptAfterUndo`、`undoRedoAddData`)、編集中の判定をしない (`noUndoWhileEditing`)、Pair Mode の挿入で \|y\| を見ない (`pairModeInsertOnCenter`)、Pair Mode の追加の誤りを捨てる (`failedAdd`)、座標を値の `==` で比べる (`positionPrecision`。グリッド 0.1 に吸着した 0.3 で置換すると、1 手が積まれる)、入れ子の内側の終わりで 1 手にし、記録の途中でも Undo を許す (`historyRecord`、`nestedRecord`、`cancelledRecord`)。
  - Autotools (Qt 6) で、作業ツリーの写しを `./bootstrap`、`./configure` からビルドでき (コンパイルの警告なし)、`make check` の 4 つと `make distcheck` が通った。配布物に、新しいソース、テスト、テストのデータが入る。

### 4.2 Phase 2: フィールドの操作の Undo/Redo と、メインの窓からのキー

#### 4.2.1 設計

- フィールドの操作の記録 (S14): `selectObject()`、`releaseObject()`、`FieldCanvas` の押す・離すの処理、右ボタンで使う記録するボールの移動の関数、ReverseY。
- キーの文脈と、窓を隠すときの無効化 (S15)。ドラッグ中の判定 (S11)。
- `RELEASE_NOTES.md` に足す。

#### 4.2.2 実装 (2026-11-30)

4.2.1 のとおり実装した。計画から決めたことも書く。

- `FormationEditData` (S14):
  - `selectObject()` は、近くのボールか選手を選び、選べたら記録 "Move Ball" か "Move Player N" を始める。押した位置は書かない (最初のマウスの移動で、`moveSelectObjectTo()` がスナップと Pair Mode を通して置く)。前のドラッグが離されていなければ、先に `releaseObject()` で終える (離したことが届かなかったときのため)。
  - `releaseObject()` は、選んでいたら選択を解き、記録を終える。変化があったときだけ 1 手になる (S8) ので、動かさないクリックは積まない。
  - 右ボタンのための `placeBallAt()` (新規) は、`moveBallTo()` を "Move Ball" として記録する。`moveBallTo()` は、Ball Sync Move と Apply からも呼ばれるので記録しない (D1)。
  - ボールのドラッグと `placeBallAt()` は、「続けた記録を 1 手にまとめる」記録にした (D7)。`beginEdit()` と `FormationEditHistory::beginRecord()` に、まとめるかどうかの引数を足した。履歴は、直前の手が同じ名前のまとめる記録で作られ、その後に記録、Undo、Redo がなければ、次のまとめる記録を新しい手にせず、直前の手に続ける (直前の手は、最初の移動の前の写しを持ったまま)。続けた結果、直前の手の写しと同じ状態に戻ったら、その手を消す。記録しない操作 (データの選択、Ball Sync Move など) は、まとめを切らない。
  - `reverseY()` は 1 手 "ReverseY" にした (呼ぶのは窓の ReverseY だけ)。
  - `init()` で選択も解く (`M_select_type` の行がコメントになっていた)。履歴の記録を消すのと合わせ、選択と記録が食い違わないようにした。
- `FieldCanvas`: 右ボタンは `placeBallAt()` を呼ぶ。左ボタンを離したときは、編集のモードでなくても `releaseObject()` を呼ぶ (ドラッグの途中でエディタが隠されたとき、記録が開いたまま残らないように)。ドラッグを離したときと右ボタンの後に、新しいシグナル `feditEdited()` を出す。メインの窓が、これをエディタの `updateUndoActions()` (public の slot にした) につなぐ。
- `FormationEditorWindow`:
  - Undo と Redo を `Qt::ApplicationShortcut` にした (S15)。入力欄やスピンボックスにフォーカスがあるときは、それらが Ctrl+Z を自分の Undo に使う (Qt の ShortcutOverride による)。
  - `updateUndoActions()` は、窓が隠れていると項目を無効にする (項目の名前は更新する。S12)。`hideEvent()` でも呼ぶ。
  - Undo と Redo のスロットは、フィールドでのドラッグ中 (記録の途中) は戻さず、ステータスバーに知らせる (S11)。
  - ReverseY のスロットは、`updateViewsAfterEdit()` で表示を更新する (今まではパネルを更新していなかった)。ReverseY の項目に `objectName` (`formation_editor_reverse_y`) を付けた。
- テスト:
  - `formation_edit_history` に 7 つの試験を足した (計 27): 履歴の、続けた記録のまとめ (`historyMerge`)、ドラッグ (押すだけでは位置が変わらない、動かさないクリックは 0 手、ドラッグ中は Undo しない)、Pair Mode のドラッグ、ボールのドラッグ (Data Auto Select で変わった番号も戻る)、右ボタンとボールのドラッグ (続けた移動は 1 手、Undo で動かし始める前に戻る、ほかの操作をはさむと新しい手、動かし始めの状態に戻ると手が消える)、ReverseY、離されなかったドラッグ。
  - `formation_editor_window` に 4 つの試験を足した (計 12): ほかの窓 (メインの窓の代わり) での Ctrl+Z と Ctrl+Shift+Z、その窓の入力欄では入力欄の Undo になる、エディタを隠すと無効になりキーも効かない、ReverseY の項目、`FieldCanvas` でのドラッグと右ボタン (`feditEdited()` で Undo の項目が更新される。右ボタンの 2 回の移動は 1 手)。`FieldCanvas` は、押した後の 2 回目のマウスの移動からドラッグとして扱うので、テストでも 2 回動かす。
  - `gui_smoke` に、すべての窓で効くキー (`Qt::ApplicationShortcut`) が、ほかの窓の項目に割り当てられていないことを確かめる試験を足した (§9 の S15 のリスク)。
- 文書: `RELEASE_NOTES.md` (2026-11-30)。
- 確かめたこと (2026-11-30):
  - CMake の Qt 6.4.2 と Qt 5.15.13 のビルド (scratchpad に一から作った) で、警告なしにビルドでき、`ctest` の 22 個がすべて通った (`monitor_client_live` は飛ばす)。
  - 修正を外すとテストが失敗することを確かめた: 押したときに位置を書く (`dragPlayer`、`dragBall`、`fieldCanvas`)、離されていないドラッグを終えない (`unreleasedDrag`)、右ボタンで記録しない (`fieldCanvas`)、離したときに `feditEdited()` を出さない (`fieldCanvas`)、Undo を窓の中だけのキーにする (`keysInOtherWindow`)、隠れていても有効にする (`keysDisabledWhileHidden`)、ReverseY の後に表示を更新しない (`reverseY`)。D7 のまとめについても、右ボタンとボールのドラッグをまとめない (`placeBall`、`fieldCanvas`)、動かし始めの状態に戻っても手を消さない、Undo でまとめを切らない、名前が違ってもまとめる (`historyMerge`) と、失敗することを確かめた。
  - Autotools (Qt 6) で、作業ツリーの写しをビルドでき (コンパイルの警告なし)、`make check` の 4 つが通った。

### 4.3 Phase 3: 操作マニュアル

#### 4.3.1 設計

- `docs/formation-editor.md` (日本語) と `docs/formation-editor.en.md` (英語)。冒頭で互いにリンクする (`docs/icons.md` と同じ)。
- 章:
  - 概要 (考え方: ボールの位置に対する配置、三角形分割、線形補間、ファイル)
  - 起動 (Editor > Formation Editor、Ctrl+Alt+F、`--fedit-conf`/`--fedit-data`/`--fedit-back`/`--fedit-opacity`)
  - 画面の構成 (ツールバー、パネル、データの一覧、フィールド)
  - フィールドでの操作
  - モード (Ball Sync Move、Player Auto Move、Data Auto Select、Pair Mode、Snap とグリッド)
  - データの編集 (Add、Insert、Replace、Delete、並べ替え、一覧での座標の編集、Fit Model)
  - ロールの編集 (Pair、Type、Side、Role Name、Apply、Reset、整合の条件)
  - Undo/Redo
  - 表示 (View)
  - ファイル (New、Open、Save、学習データ、背景のフォーメーション、自動のバックアップ)
  - 作業の流れの例
  - キーの一覧
  - 困ったとき ("Too near data"、"Too many data"、"Inconsistency detected."、対が整合しない JSON のファイルを開けないこと (S19) など)
- スクリーンショットは `docs/images/formation-editor-*.png` (撮り方は §3.3)。
- `README.md` に節とリンクを足し、ルートの `Makefile.am` の `EXTRA_DIST` に文書と画像を足す。

#### 4.3.2 実装 (2026-11-30)

4.3.1 のとおり進めた。計画から決めたことも書く。

S16 で見つけた点の修正 (D10):

- 保存の確認 (`FormationEditorWindow::saveChanges()`): Yes で保存できなかったとき (保存のダイアログを取り消したとき、書き込みに失敗したとき) は、Cancel と同じく false を返す。そのために `saveConf()` と `saveConfAs()` が、保存できたかを返すようにした。
- データの一覧 (`FormationDataView`):
  - X と Y の列は、表示したときだけでなく、大きさが変わるたびに、残りの幅を二等分する。ただし、「-12.3456」の幅 + 32 px (もとの設計の幅) より狭くしない (狭い窓では横のスクロールバーが出る)。
  - `sizeHint()` を、3 つの列が収まる幅にした。エディタの窓の最初の大きさ (大きな画面のとき) が、一覧の値を切らない幅になる (例: 600 px から 718 px)。
  - Index の列 (と p1〜p11) は編集しない (`edit()` を上書きし、列 0 では編集を始めない)。ダブルクリックは、データの展開になる。
  - ドロップの位置の計算を、純粋な関数 `droppedIndex()` に分けた。ドロップの印の「後」に入れ、上へ動かすときに 1 つずらす。モデルの `changeDataIndex()` は「新しい位置」を受け取る形なので変えていない。
- ツールバーのグリッドの幅のスピンボックスの範囲を、`setGridSize()` が受け付ける 0.1〜2.0 にした。
- 文言: Insert Data のステータスの文 (「before the current index data」)、Fit Model のツールチップとステータスの文 (二重の `setStatusTip()` の 1 つめをツールチップに、「trainig」を「training」に)、「Show Goalie Movable Area」、窓のタイトル (Save formation as... と New formation の後も「Formation Editor - ... -」、Clear All で「Formation Editor」に戻す)、「Save the training data to a new file.」と「Show/Hide background data.」の句点、「No such file or not readable.」(3 か所。前の空白を除き、文法も直した)、学習データのファイルのフィルタの「Formation data file」、コマンドラインの使い方の「[Formation2nd]」。
- 直さない点は `docs/todo.md` に記録した (D10)。
- テスト (`formation_editor_window` に 5 つの試験を足した。計 17): 一覧の列の幅 (最小幅の窓でも値が切れない、推奨の大きさの窓では 3 つの列が収まる、広げると X と Y が等分する)、ドロップの位置、Index の列を編集しないこととダブルクリックでの展開、保存の確認で Yes の後に保存のダイアログを取り消したとき、グリッドの幅の範囲。保存の確認のテストは、ファイルのない新規のフォーメーションで行う (`test/data/` のファイルに書き込まないように)。テストの、モーダルのダイアログを閉じる仕組みに、メッセージボックスに答えるボタンを足した。Qt 6.4 の `QTest::mouseDClick()` はダブルクリックの事件だけを送るので、展開のテストでは、押す・離す・ダブルクリック・離すの順に送る。展開のテストでは、その前に窓を推奨の大きさにする (offscreen の最小の 600 px の窓では、フォントによって一覧が Index の列より狭くなり、クリックした点が一覧の外になる)。
- 確かめたこと (2026-11-30):
  - CMake の Qt 6.4.2 と Qt 5.15.13 のビルド (librcsc は `develop` の `8684789` を scratchpad に入れて使った) で、警告なしにビルドでき、`ctest` の 22 個がすべて通った (`monitor_client_live` は飛ばす)。この修正のコミットに入れるファイルだけを、HEAD の写しに置いて確かめた。
  - 修正を外すとテストが失敗することを確かめた: X と Y の列の下限をなくす、大きさが変わったときに幅を決め直さない、`sizeHint()` を上書きしない (`columnWidths`)、もとのドロップの位置 (`droppedIndex`)、Index の列を編集する (`indexColumnNotEdited`)、保存の確認で保存の結果を見ない (`savePromptCancelled`)、グリッドの幅を 3.0 まで (`gridSizeRange`)。

撮るプログラムとマニュアル (D8、D9):

- 撮るプログラム `test/capture_formation_editor.cpp` (新規。`capture_formation_editor FORMATION_CONF OUTPUT_DIR`):
  - テストと同じく、一時的なホームディレクトリと offscreen で動く (`set_test_environment()`)。`main()` と同じ手順で `MainWindow` を作り、`--geometry 960x720`、`--ui-color-scheme light`、`--fedit-conf` を渡す。
  - 3 番めのデータ (`normal-formation.conf` ではボールが中央) を選び、エディタの窓を推奨の大きさ (大きな画面で最初に開く大きさ) にして、入力欄のフォーカスを外してから撮る。
  - 撮るもの: エディタの窓 (`formation-editor-window.png`)、フィールド (`formation-editor-field.png`)、ツールバー (`formation-editor-toolbar.png`)、中央を 2 回拡大したフィールド (`formation-editor-field-detail.png`)。拡大の図は、計画から足した (全体の図では、選んでいるデータの四角やボールを含む三角形が小さい)。
  - CMake のビルドだけで作る (Autotools ではソースを配布物に入れるだけ)。テスト `formation_editor_capture` が、テストのフォーメーションで撮り、動き続けることを確かめる。
  - `MainWindow` の中の `MainData` を外から取らない (public のメンバを増やさない) ため、拡大の中心は、ボールの位置ではなく、フィールドの中央にした。
- 画像: `docs/images/` の 4 つ (合わせて約 260 KB)。HELIOS-Base の `normal-formation.conf` で撮った (D9)。
- マニュアル: `docs/formation-editor.md` (日本語) と `docs/formation-editor.en.md` (英語)。4.3.1 の章に、「スクリーンショットの撮り直し」の章と、概要の中の「対の選手」の節 (左右対称の考え方、対の例、Pair Mode と ReverseY での使われ方、フィールドの選手の色の意味。ユーザの指摘を受けて足した) を足した。両方の版で、見出しの並び、表の行の数、画像を同じにした。書いた内容は、画面の項目の一覧と、コードで確かめた事実による。今の動きのうち、直さなかったもの (`docs/todo.md`) も、そのとおりに書いた (例: Add Data で Pair Mode の反転のデータも足すと、反転のデータが選ばれる)。
- `README.md` に「Formation editor」の節、`docs/build.md` のテストの一覧 (Phase 2 で足したフィールドの操作の試験も書き足した)、ルートの `Makefile.am` の `EXTRA_DIST` (マニュアル、画像、撮るプログラム)、`RELEASE_NOTES.md` (2026-11-30)。
- 確かめたこと (2026-11-30):
  - CMake の Qt6 と Qt5 で、警告なしにビルドでき、`ctest` の 23 個 (`formation_editor_capture` を含む) が通った。
  - マニュアルに出てくる画面の文言 (メニュー、ボタン、モード、メッセージ、Undo の操作の名前、コマンドラインの引数) が、すべて soccerwindow2 か librcsc のコードにあることを、文字列の検索で確かめた。目次と文中のリンク (各 28 個) と画像のパスが、すべて行き先を持つ。
  - Autotools (Qt 6) で、作業ツリーの写しからビルドでき (警告なし)、`make distcheck` が通った。配布物に、マニュアル、画像、撮るプログラムのソースが入る。

## 5. Phase

どの Phase も、ビルドでき、CI が通る。Phase 1 の前に、librcsc の前提の作業 (§4 の初め) が librcsc の `develop` に入っている。

| # | 作業 | 完了条件 |
|---|---|---|
| 1 | `FormationEditHistory`、`FormationEditData` の記録・復元・`isModified()`、操作の all-or-nothing、Apply の記録と対の番号のまとめての設定、表示の更新の関数、Edit > Undo/Redo | 各操作の Undo で前の状態 (データ、ロール、フィールドの 1 組、番号、学習した配置) に戻り、Redo で後の状態に戻るテストが、CMake の Qt5 と Qt6 で通る。Autotools でもビルドできる。ユーザが画面で確かめる |
| 2 | ドラッグ、右ボタンのボールの移動、ReverseY の記録、メインの窓からのキー | フィールドの操作のテストが通る。ユーザが、フィールドで動かした後、メインの窓で Ctrl+Z を押すと戻ることを確かめる |
| 3 | `docs/formation-editor.md`、`docs/formation-editor.en.md`、スクリーンショット、README | 書いた操作と画面の文言が、実際のアプリと一致する。ユーザが読んで確かめる |

## 6. テスト

- 新しいテストは `soccerwindow2_add_qt_test( NAME )` で足す。手元では `./cmake-helper.sh test qt6` か、ビルドのディレクトリで `ctest -R formation --output-on-failure` で動かせる。
- HOME と XDG_CONFIG_HOME は一時ディレクトリにする。
- Pair Mode、Snap とグリッド、Player Auto Move、Data Auto Select、Ball Sync Move (オフ)、自動のバックアップ (オフ) は、テストの中で値を決める。
- librcsc の L1〜L4 のテストは、librcsc の側で足した (`run_test_formation`)。
- 窓のテストで開くフォーメーションの `.conf` には、`-1` の選手が、それを指す選手より後にある対を 1 組入れる。開いた直後に、何も変えない Apply が誤りを出さず、1 手も積まないことを確かめる (L4、S19)。

| テスト | Phase | 内容 |
|---|---|---|
| `formation_edit_history` | 1、2 | 各操作の Undo と Redo で状態が戻る。Pair Mode の 2 つのデータが 1 手になる。失敗した操作は何も変えず、積まない (近すぎるデータ、中央での Pair Mode の挿入、対を足せない置換)。変化のない操作は積まない。入れ子の記録。Undo の後の新しい操作で Redo が消える。上限。操作の名前。対の入れ替えの復元と Apply。`isModified()` (開く・保存・編集・Undo で保存の状態に戻る・新規)。復元した模型の配置が前と同じ。学習データの読み込みの取り消し。Phase 2: ドラッグ (動かさないクリックは 0 手、Pair Mode で対の選手も戻る)、右ボタン、ReverseY |
| `formation_editor_window` | 1、2 | Edit メニューの先頭の Undo/Redo、キー、有効・無効、項目の名前。Undo/Redo で一覧の数と番号の範囲が戻る。Player Auto Move がオンでも、Undo の後のフィールドの 1 組が上書きされない。New で履歴が消える。開いた直後の何も変えない Apply (`-1` の対を含むファイル)。Phase 2: キーの文脈、窓を隠すと無効、メインの窓からの Undo |

手で確かめること: 実際のフォーメーション (HELIOS-Base の `.conf`) で、データの操作、ロールの変更 (対の入れ替えを含む)、ドラッグを混ぜて Undo/Redo する。保存の後に Undo して閉じるときの確認。Qt5 と Qt6。

## 7. 変更するファイル (見込み)

| ファイル | 内容 |
|---|---|
| `src/model/formation_edit_history.{h,cpp}` (新規) | 履歴と写し |
| `src/model/formation_edit_data.{h,cpp}` | 記録、復元、ロールの設定、`isModified()`、操作の all-or-nothing |
| `src/qt/formation_editor_window.{h,cpp}` | Undo/Redo の項目、Apply、表示の更新 |
| `src/qt/formation_data_view.{h,cpp}` | 編集中の判定、`objectName` |
| `src/qt/field_canvas.cpp` | ドラッグと右ボタンの記録、離したときのシグナル (Phase 2) |
| `src/model/CMakeLists.txt`、`src/model/Makefile.am`、`Makefile.am` | ビルドと配布物 |
| `test/CMakeLists.txt`、`test/test_formation_edit_history.cpp`、`test/test_formation_editor_window.cpp` (新規)、`test/data/` | §6 |
| `docs/formation-editor.md`、`docs/formation-editor.en.md`、`docs/images/` (新規)、`README.md`、`docs/build.md`、`RELEASE_NOTES.md`、`docs/todo.md` | 文書 |
| (librcsc) `rcsc/formation/formation_data.{h,cpp}`、`rcsc/formation/formation.{h,cpp}`、`rcsc/formation/formation_parser.{h,cpp}`、`rcsc/formation/formation_parser_json.cpp` と librcsc のテスト | librcsc の前提の作業 (librcsc の Issue。この計画のコミットには含まない。`8684789` で取り込まれた) |

## 8. 対象外

次は扱わない。`docs/todo.md` に記録した。

- ツールバーの Undo/Redo のボタン (D2)。
- 履歴の一覧の表示 (`QUndoView` のようなもの)。
- 窓のタイトルに、変更があることの印 (`*`) を出すこと。
- 履歴をファイルに残して、次の起動で戻すこと。
- 背景のフォーメーションの読み込みと、表示やモードの切り替えの取り消し。
- Ball Sync Move による移動と、データの選択の取り消し (D1)。
- soccerwindow2 の `configure` と CMake で、librcsc の版や関数を調べること (S18)。

## 9. リスク

- librcsc の前提の作業が `develop` に入るまで、Phase 1 を始められない (CI が librcsc の `develop` を使う)。前提の作業は `8684789` で取り込まれた。
- 古い librcsc ではビルドできなくなる (S18)。RELEASE_NOTES と `docs/build.md` に書く。
- L4 で、対が整合しない JSON のフォーメーションのファイルは、FormationEditor でも開けなくなる (S19)。背景のフォーメーションも同じパーサで読むので、同じく開けない。RELEASE_NOTES とマニュアルに書く。
- 操作を all-or-nothing にすると、今まで一部だけ成功していた操作 (Pair Mode の置換など) が誤りになる (S7)。RELEASE_NOTES とマニュアルに書く。
- 左ボタンを押すだけでは位置を書かなくなる (S14)。クリックで選手を寄せていた使い方が変わる。
- `Qt::ApplicationShortcut` が、ほかの窓の入力とぶつかる可能性がある (S15)。

## 10. 記録

### 2026-11-28: 計画の作成

- FormationEditor のモデル、窓、フィールドの操作、データの一覧、librcsc の `Formation` と `FormationData`、テストと文書を調べ、設計を立てた (§2、§4)。
- 調べて分かった不具合 (2.2〜2.4) を、Undo の 1 手と画面を食い違わせないために、この計画で直すことにした (S5、S7、S12、S17)。
- 計画の作成の前に、ユーザが D1〜D4 を選んだ。計画の案を確かめたときに、ユーザが librcsc を変えてよいと指示し (D5)、librcsc の前提の作業 (S17) を入れた。
- 対象外にしたもの (§8) を `docs/todo.md` に記録した。
- この後: ユーザが計画書を確かめる。確かめられたら、計画 Issue、Phase のサブ Issue、librcsc の Issue の案を示す。

### 2026-11-28: 計画の確定と Issue

- ユーザが GitHub で、`develop` の `206160e` から `feature/formation-undo` を作った。
- ユーザが計画書を確かめた。計画 ID を SW2-02 にした。
- 計画 Issue https://github.com/helios-base/soccerwindow2/issues/109 (ラベル `plan`) と、Phase 1〜3 のサブ Issue https://github.com/helios-base/soccerwindow2/issues/110 〜 https://github.com/helios-base/soccerwindow2/issues/112 を、日本語で作った。
- librcsc の前提の作業の Issue https://github.com/helios-base/librcsc/issues/124 を、librcsc の規則に従って日本語で作り、計画 Issue のサブ Issue にした。タイトルは、規則どおり `[SW2-02] Follow-up: …` にした (前提の作業だが、語は `Follow-up` のままにする。ユーザの指示)。Phase 1 の Issue に、librcsc の Issue への blocked by を付けた。
- 5 つとも常設の Project (helios-base の 9) に追加し、Status を Todo にした。冒頭の表、「Phase と Issue」の表、§4 の初めに URL を書いた。
- この後: librcsc の前提の作業 (https://github.com/helios-base/librcsc/issues/124) を、librcsc のリポジトリで行う。librcsc の `develop` に取り込まれた後、ユーザの確認を受けて Phase 1 を始める。

### 2026-11-29: librcsc の前提の作業 (L4 の追加) の反映

- librcsc の前提の作業は、librcsc での別のセッションで行われ、librcsc の `develop` の `8684789` に取り込まれた。作業の中で、片方向の対の問題 (2.3) が見つかり、ユーザの指示で L4 が足された (D6)。
- librcsc の `develop` のコードを読んで確かめた。
  - L2 は `bool Formation::setPositionPairs( const std::array< int, 11 > & pairs )`。すべての値を確かめてから書き、正しくなければ何も変えずに false を返す。
  - L4 の `FormationParser::checkPositionPair()` は、指されている `-1` を、指している選手の番号に置き換えてから、L2 の関数で確かめる。v1、v2、v3、CSV、JSON の形式のパーサが呼ぶ (static の形式は対を持たない)。
  - 保存 (`Formation::printRoles()`) は、対の番号をそのまま書く。
- soccerwindow2 への影響を調べた。
  - `FormationEditData` は、フォーメーションと背景のフォーメーションを `FormationParser::parse()` で読むので、L4 の整えを受ける。
  - New の既定のロールは互いを指す。窓の `checkConsistency()` は、指されている `-1` を拒む。
  - 以上から、写しの対はいつも L2 の条件を満たすと判断し、S19 にした。
- 反映した節: 冒頭の表、「Phase と Issue」の表の内容、§1、§2.3、D6、S17 (経緯の書き足し)、S19、§4 の初め、§4.1.1、§4.3.1、§6、§7、§9。
- `~/.local` の librcsc に `setPositionPairs()` があることを確かめた。Phase 1 の blocked by (https://github.com/helios-base/librcsc/issues/124) は閉じている。
- この後: ユーザの確認を受けて Phase 1 を始める。

### 2026-11-29: Phase 1 の実装

- ユーザの確認を受けて Phase 1 を始めた。§3.3 の Phase 1 の 2 点を、S20 (操作の名前) と S21 (窓のテストの入口) に決めた。
- 4.1.2 のとおり実装した。計画から決めたこと: 記録の関数を public にした (Phase 2 で使う)、Fit Model は記録しない、`updateRoleData()` と `updateRoleType()` を `applyRolesAndPositions()` に置き換えた、テストのための `objectName` に Delete Data と Apply のボタンを足した。
- ユーザの確認の中で、写しの座標を値の `==` で比べているとの指摘を受けた。グリッドへの吸着で、同じ位置でも下の桁が違う値ができることを確かめ (0.1 から 3.0 のグリッドの幅のうち、0.5 の倍数でない幅で起きる)、座標をファイルの精度で比べることにした (S22)。この場合を確かめる試験 `positionPrecision` を足した。
- 同じく、ユーザの指摘を受けて、記録中の操作の列を `FormationEditData` から `FormationEditHistory` に移した。1 手の作り方 (入れ子、変化のない記録は積まない、記録の途中は Undo しない) を履歴にまとめ、`FormationEditData` は写しを作って戻すことだけを受け持つ (4.1.2)。履歴だけで記録を確かめる試験 `historyRecord` を足した。あわせて、比べる関数の名前を `hasSameContents()` と `isSameAs()` にした (bool を返す関数の名前の付け方に合わせた)。`RecordScope` は public の関数だけを使うので、`FormationEditData` の中のクラスをやめ、`formation_edit_data.cpp` の中だけのクラスにした。写しのフィールドの 1 組のメンバは、構造体の名前と "state" が重ならないように `field_data_` にした (`current_data_` は、一覧で選んでいるデータと紛らわしい)。
- 確かめたこと: CMake の Qt6 と Qt5 で `ctest` の 22 個 (新しい `formation_edit_history` の 20 の試験と `formation_editor_window` の 8 の試験を含む) が通った。修正を外すとテストが失敗する。Autotools の `make check` と `make distcheck` が通った (4.1.2)。
- この後: ユーザが変更と画面の動きを確かめる (§5 の完了条件)。コミットしてプッシュし、CI を見る。

### 2026-11-30: Phase 2 の実装

- ユーザが Phase 1 の完了を確かめ、Phase 2 を始めた (Phase 2 には §3.3 で決めることはない)。
- 4.2.2 のとおり実装した。計画から決めたこと: 右ボタンのための `placeBallAt()` を足した、ドラッグの記録の始めと終わりを `selectObject()` と `releaseObject()` の中に置いた (`FieldCanvas` からは今までの関数を呼ぶだけ)、離されていないドラッグは次の選択で終える、左ボタンを離したときは編集のモードでなくても選択を解く、`init()` で選択も解く、フィールドの操作の後のシグナル `feditEdited()` を足した、ReverseY の後に表示を更新する、`gui_smoke` にキーの重なりの試験を足した。
- 手元の `build-qt6` と `build-qt5` がなくなっていたので、scratchpad に Qt6 と Qt5 のビルドを一から作って確かめた。
- ユーザが画面で確かめたときに、モデルの動きを確かめるためにボールを動かすことが多く、ボールの移動を Undo の対象にすることに違和感があると指摘した。ボールの移動を記録しない案と、続けた移動を 1 手にまとめる案を示し、ユーザがまとめる案を選んだ (D7)。手で並べた選手の位置を、ボールの移動で失っても戻せるようにするため。
- 確かめたこと: CMake の Qt6 と Qt5 で `ctest` の 22 個が通った (`formation_edit_history` は 27 の試験、`formation_editor_window` は 12 の試験)。修正を外すとテストが失敗する。Autotools の `make check` が通った (4.2.2)。
- この後: ユーザが、フィールドで動かした後にメインの窓で Ctrl+Z を押すと戻ることを確かめる (§5 の完了条件)。コミットしてプッシュし、CI を見る。

### 2026-11-30: Phase 3 の開始と、S16 で見つけた点の修正

- 作業の環境が変わった。`~/.local` の librcsc が PR #125 より前のものだったので、librcsc の `develop` (`8684789`) を scratchpad に入れてビルドした (その後、ユーザが `~/.local` の librcsc を入れ直した)。gh も、Ubuntu のパッケージの 2.45.0 から、ユーザが新しい版に上げた。
- ユーザの確認を受けて Phase 3 を始めた。§3.3 の 2 点を、D8 (offscreen で撮るプログラム) と D9 (HELIOS-Base の `normal-formation.conf`) に決めた。
- 画面の項目の一覧 (メニュー、ツールバー、パネル、一覧、フィールドの操作、モード、ファイル、メッセージ、誤りの文) をコードから作り、主な点はコードで確かめた。見つけた点を示し、ユーザが直すものを選んだ (D10)。直さない点は `docs/todo.md` に記録した。
- 4.3.2 のとおり、D10 の点を直した。
- 確かめたこと: CMake の Qt6 と Qt5 で `ctest` の 22 個が通った (`formation_editor_window` は 17 の試験)。修正を外すとテストが失敗する (4.3.2)。
- この後: 撮るプログラムと、マニュアル (日本語と英語) を書く。

### 2026-11-30: Phase 3 の操作マニュアル

- 4.3.2 のとおり、撮るプログラム、スクリーンショット、マニュアル (日本語と英語) を作り、README、`docs/build.md`、`EXTRA_DIST`、`RELEASE_NOTES.md` を直した。計画から決めたこと: 拡大したフィールドの図と、「スクリーンショットの撮り直し」の章を足した。拡大の中心はフィールドの中央にした。
- ユーザがマニュアルを読み、選手の色が違う理由を最初に疑問に思う人が多いので、対の選手の考え方と意味を早いうちに説明するよう指摘した。概要の中に「対の選手」の節を足し、目次、ロールの説明、フィールドの説明からリンクした。
- 確かめたこと: CMake の Qt6 と Qt5 で `ctest` の 23 個が通った。マニュアルの文言がコードにあり、リンクと画像の行き先がある。Autotools の `make distcheck` が通った (4.3.2)。
- この後: ユーザがマニュアルを読んで確かめる (§5 の完了条件)。コミットし、CMake の `distcheck` の後にプッシュして、CI を見る。計画の最後の Phase なので、PR の案を示す。

### 2026-11-30: Index の列の展開のテストの、フォントによる失敗の修正

- `indexColumnNotEdited` (Index の列のダブルクリックで展開する) が、手元では通り、フォントが手元と違う環境で失敗することが分かった。テストの窓は offscreen の仮の画面のため最小の 600 px で、DejaVu のフォントだけのときはデータの一覧が 69 px (Index の列は 174 px) になり、クリックした点が一覧の外になっていた。手元でも、`FONTCONFIG_FILE` でフォントを DejaVu だけにすると再現した。
- 狭い窓で一覧が狭くなるのは、一覧の推奨の幅を変える前からの動き (変えない場合も同じ幅) で、修正による悪化ではない。`docs/todo.md` に記録した。
- テストで、ダブルクリックの前に窓を推奨の大きさにし、クリックする点が一覧の中にあること (`itemAt()` がその行) も確かめるようにした (4.3.2)。
- 確かめたこと: Qt5 と Qt6 で、フォントを DejaVu だけ、なし、手元の 3 通りにして `formation_editor_window` が通った。DejaVu だけと手元のフォントで、`ctest` の 23 個が Qt5 と Qt6 で通った。
- この後: ユーザの確認を受けてコミットし、プッシュして CI を見る。
