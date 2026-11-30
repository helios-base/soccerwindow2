# 後で対応する作業

計画書で対象外にしたり見送ったりした作業と、後で対応することになった作業を記録する。
各項目には、記録した日付と、元の計画書の節や決定事項の番号を書く。
対応したら、その項目に、対応した計画書や PR を書き添える。

## ゲームログ (RCG) の読み込みの高速化 (`docs/plan/2026-11-25-00_rcg-load-in-memory.md`)

- (2026-11-25) ファイルのダイアログのフィルタ (`*.rcg.gz`) は、soccerwindow2 の zlib (`HAVE_LIBZ`) で決めている。gzip のログを読むのは librcsc (`rcsc::gzread_file()`) なので、soccerwindow2 を zlib なしでビルドすると、librcsc が gzip を読める場合でも、フィルタに `*.rcg.gz` が出ない (「All files」で選べば読める)。まれな場合のため見送った。(§8)
- (2026-11-26) librcsc の `rcsc::gzread_file()` が、通常のファイルでないもの (ディレクトリなど) を拒むようにすること。ext4 のディレクトリでは `std::length_error` を投げる。soccerwindow2 では `MainData::openRCG()` で try/catch で守った。librcsc の作業で、librcsc の `docs/todo.md` に記録した。(D14、§8)
- (2026-11-26) コマンドラインに置いたファイル (`-l` を付けないもの) を、`.rcg`・`.rcg.gz`・`.conf` 以外の名前でも受け付けること。`src/model/options.cpp` は拡張子で振り分けていて、rcgverconv で JSON に変換したログを `.json` の名前にすると、`Unsupported file: [...]` を出して終了する (rcssmonitor は拡張子によらず読む)。回避策は、`-l` を付けて渡すか、`.rcg` (`.rcg.gz`) の名前にすること。直すなら、`.conf` 以外をすべてゲームログとして扱うか、`.json`・`.json.gz` を足し、「Open」のダイアログのフィルタ (`*.rcg *.rcg.gz`) も直す。今回は対応しないことにした。(D15、§8)
- (2026-11-25) ゲームログでないファイルが、0 フレームで「開けた」ことになる (librcsc の `Parser::create()` がバージョン 1 と判定する)。変更前と同じで、この計画では扱わなかった。(§8)
- (2026-11-25) librcsc の `docs/todo.md` の「RCG パーサの高速化」の最初の項目 (soccerwindow2 の読み込みの切り替え) に、この計画書と PR を書き添える。PR の番号が決まった後に、librcsc のリポジトリで行う。(§8)

## 2D 表示の画像と動画の出力 (`docs/plan/2026-11-28-00_frame-export.md`)

- (2026-11-28) 3D 表示の出力。soccerwindow2 には 3D 表示がないため対象外にした。(D2、§8)
- (2026-11-28) Qt Multimedia (Qt 6.8 以上) による直接の動画化。移植の元の rcssmonitor でも見送り、rcssmonitor の `docs/dev/todo.md` の T1 にした。外部の ffmpeg だけにした。(§8)
- (2026-11-28) 再生しながらの画面の録画。OBS などの画面の録画のソフトに任せる。(§8)
- (2026-11-28) 動画への音声。(§8)
- (2026-11-28) 止まっているフレームを飛ばす出力。(§8)
- (2026-11-28) 複数の範囲を 1 つの動画にまとめるときの、つなぎの効果 (フェード、字幕など)。後からの ffmpeg での加工を、出力のマニュアルの Tips に書く。(§8)
- (2026-11-28) 範囲の一覧をファイルに保存すること。(§8)
- (2026-11-28) エージェントのデバッグログ (`DebugLogHolder`) の重ね描きを、出力のコマごとに追従させること。画面と同じく、デバッグメッセージの窓で同期したフレームでだけ描く。追従させるには、出力のコマごとに `MainData::seekDebugLogData()` でログを読み直し、終わった後にデバッグメッセージの窓の状態を戻す必要がある。(S6、§8)
- (2026-11-28) `--export-range` の値を集めるために、`Options::parseCmdLine()` が librcsc の `CmdLineParser` をもう 1 つ作っている (librcsc の `ParamEntity::analyze()` は仮想関数でなく、値の型に `std::vector< std::string >` がないので、繰り返しを `ParamMap` で受けられない)。ユーザの判断で、今はこのままにした。直し方の案: (1) 同じ `parser` の `args()` を、最初の `parse()` の前に読んで集める (soccerwindow2 だけで直る)、(2) librcsc の `ParamEntity::ValuePtr` に繰り返しを受ける型を足す (librcsc の作業。他のプログラムでも使える)。`ExportBatch::isAsked()` も、`QApplication` を作る前に `CmdLineParser` を作る。(S13、D18)

## フォーメーションエディタの Undo と操作マニュアル (`docs/plan/2026-11-28-01_formation-editor-undo.md`)

- (2026-11-28) ツールバーの Undo/Redo のボタン。Edit メニューとキーだけにした。置くなら、`icons/svg/` に `undo.svg` と `redo.svg` を描き、`docs/icons.md` の手順で PNG を作る。(D2、§8)
- (2026-11-28) 履歴の一覧の表示 (`QUndoView` のようなもの)。(§8)
- (2026-11-28) 窓のタイトルに、変更があることの印 (`*`) を出すこと。変更の有無の判定 (`isModified()`) は、この計画で、保存した内容と比べる形に直す。(S9、§8)
- (2026-11-28) 履歴をファイルに残して、次の起動で戻すこと。(§8)
- (2026-11-28) 背景のフォーメーションの読み込みと、表示やモードの切り替えの取り消し。(§8)
- (2026-11-28) Ball Sync Move による移動と、データの選択 (一覧と番号) の取り消し。データの選択は、Player Auto Move がオンならフィールドの 1 組を上書きするが、取り消しの対象にしなかった。(D1、§8)
- (2026-11-28) soccerwindow2 の `configure` と CMake で、librcsc の版や関数 (`FormationData` のコピー、対の番号のまとめての設定) を調べること。古い librcsc ではコンパイルに失敗することを、文書に書くだけにした。(S18、§8)
- (2026-11-30) マニュアルを書くために画面とコードを照らし合わせて見つけた点のうち、Phase 3 で直さなかったもの。マニュアルには今の動きを書いた。(D10、S16)
  - データの番号の数え方が混ざっている。データの一覧の Index の列とフィールドの番号は 0 から、ツールバーの番号のスピンボックスと一覧の「Change Index」は 1 から数える (0 は選んでいない)。
  - パネルの入力欄の範囲 (X は ±57.5、Y は ±39) と、Apply やフィールドの操作で丸める範囲 (X は ±54.5、Y は ±36) が違う。
  - パネルの Pair の欄は `QIntValidator( -1, 11 )` で、12 などを入力の途中として受け付ける。Apply の整合の確かめ (`checkConsistency()`) を通り、librcsc の `setPositionPairs()` で「Illegal paired numbers」になる。
  - Ball Sync Move は、エディタを隠していても動き、ログのフレームに合わせてエディタのボールを動かし続ける (`MainData::syncFormationEditBall()` は編集のモードを見ない)。
  - Fit Model は、学習をやり直してフィールドの選手を模型の位置に動かすが、Undo の対象にしていない。
  - Editor メニューの「Formation Editor」(Ctrl+Alt+F) でエディタを隠すときは、保存を尋ねない (Close では尋ねる)。データは残り、次に表示したときに戻る。
  - 保存 (Save formation) で、既存のファイルへの書き込みに失敗すると、知らせずに「Save formation as...」のダイアログを開く。
  - 自動のバックアップ (保存の前後にファイルの写しを作る) は常にオンで、切り替える UI もコマンドラインの引数もない (`Options::M_fedit_auto_backup` のコメントはモードの選択肢としている)。
  - `DrawConfig` の `fedit_*` の色とフォントは、設定から読むだけで使われていない。描画 (`FormationEditorPainter`) は固定の色を使う。三角形分割を消したときは、背景のフォーメーションの頂点を前景の赤のペンで描く。`M_background_font_pen` も使われていない。Show Circumcircle は、Show Triangulation がオンのときだけ描かれる。
  - ファイルのダイアログの始めの場所 (`last_filepath`) は、Open formation でだけ覚える。保存、背景のフォーメーション、学習データのダイアログは場所を覚えない。
  - View の「Tool Bar」の項目は、ツールバーをほかの方法で隠したときに、チェックが合わなくなる。
  - 題が「Error」のメッセージボックスの一部が、警告のアイコン (`QMessageBox::warning()`) を使う。
  - ツールバーのグリッドの幅のスピンボックスには、ラベルもツールチップもない。
  - エディタの窓が推奨の大きさより狭いと、足りない幅をおもにデータの一覧が受け持ち、一覧がとても狭くなる (最小の 600 px の窓で 70〜95 px。フォントによる)。値は切れず、横のスクロールバーが出る。パネルとの幅の分け方 (伸び縮みの割合や最小の幅) を決めれば直せる。
  - `Options` のコンストラクタで、`M_fedit_show_goalie_movable_area` を初期化していない (静的な初期化で偽になっている)。
  - 使われていない UI のコード: Data List の窓と項目、Edit メニューの Data のサブメニュー、ツールバーの Fit Model、Delete Data の Delete キー、`createMenuOptions()` (宣言だけ)、New のダイアログのほかの方式、一覧の `doubleClickItem()` と `dropMimeData()`、`SELECT_SAMPLE`。
  - Label Editor にも、同じ文言の揺れ (`No such a file or not readable. \n`) がある (フォーメーションエディタの外なので直さなかった)。
