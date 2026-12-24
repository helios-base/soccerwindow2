# 後で対応する作業

計画書で対象外にしたり見送ったりした作業と、後で対応することになった作業を記録する。

## 書き方

- 項目は、チェックボックスのリスト (`- [ ]`) で書く。記録した日付と、元の計画書の節や決定事項の番号を書く。
- 1 つの項目には 1 つの作業を書く。別の作業は、別の項目にする。
- 調べたことや経緯は、項目の下に、字下げしたチェックボックスのないリストで、日付を付けて書き足す。
- 計画で対応することになったら、その計画書と Phase を書き足す。チェックはまだ入れない。
- 対応を終えたら、チェックを入れ (`- [x]`)、対応した計画書の節を書き足す。チェックは、対応した作業と同じコミットで入れる。
- チェックを入れた項目は、対応した計画の計画 Issue が閉じた後、todo.md を整理するときに消す。経緯は計画書と Issue に残る。
- 古くなった項目 (ほかの所で対応したもの、状況が変わって要らなくなったもの、作業ではなく決定の記録になっているもの) は消す。消した理由は、そのコミットの計画書の記録 (計画書がなければコミットメッセージ) に書く。

## ゲームログ (RCG) の読み込みの高速化 (`docs/plan/2026-11-25-00_rcg-load-in-memory.md`)

- [ ] (2026-11-25) ファイルのダイアログのフィルタ (`*.rcg.gz`) は、soccerwindow2 の zlib (`HAVE_LIBZ`) で決めている。gzip のログを読むのは librcsc (`rcsc::gzread_file()`) なので、soccerwindow2 を zlib なしでビルドすると、librcsc が gzip を読める場合でも、フィルタに `*.rcg.gz` が出ない (「All files」で選べば読める)。まれな場合のため見送った。(§8)
- [ ] (2026-11-26) コマンドラインに置いたファイル (`-l` を付けないもの) を、`.rcg`・`.rcg.gz`・`.conf` 以外の名前でも受け付けること。`src/model/options.cpp` は拡張子で振り分けていて、rcgverconv で JSON に変換したログを `.json` の名前にすると、`Unsupported file: [...]` を出して終了する (rcssmonitor は拡張子によらず読む)。回避策は、`-l` を付けて渡すか、`.rcg` (`.rcg.gz`) の名前にすること。直すなら、`.conf` 以外をすべてゲームログとして扱うか、`.json`・`.json.gz` を足し、「Open」のダイアログのフィルタ (`*.rcg *.rcg.gz`) も直す。今回は対応しないことにした。(D15、§8)
- [ ] (2026-11-25) ゲームログでないファイルが、0 フレームで「開けた」ことになる (librcsc の `Parser::create()` がバージョン 1 と判定する)。変更前と同じで、この計画では扱わなかった。(§8)

## 2D 表示の画像と動画の出力 (`docs/plan/2026-11-28-00_frame-export.md`)

- [ ] (2026-11-28) Qt Multimedia (Qt 6.8 以上) による直接の動画化。移植の元の rcssmonitor でも見送り、rcssmonitor の `docs/dev/todo.md` の T1 にした。外部の ffmpeg だけにした。(§8)
- [ ] (2026-11-28) 動画への音声。(§8)
- [ ] (2026-11-28) 止まっているフレームを飛ばす出力。(§8)
- [ ] (2026-11-28) 複数の範囲を 1 つの動画にまとめるときの、つなぎの効果 (フェード、字幕など)。後からの ffmpeg での加工を、出力のマニュアルの Tips に書く。(§8)
- [ ] (2026-11-28) 範囲の一覧をファイルに保存すること。(§8)
- [ ] (2026-11-28) エージェントのデバッグログ (`DebugLogHolder`) の重ね描きを、出力のコマごとに追従させること。画面と同じく、デバッグメッセージの窓で同期したフレームでだけ描く。追従させるには、出力のコマごとに `MainData::seekDebugLogData()` でログを読み直し、終わった後にデバッグメッセージの窓の状態を戻す必要がある。(S6、§8)
- [x] (2026-11-28) `--export-range` の値を集めるために、`Options::parseCmdLine()` が librcsc の `CmdLineParser` をもう 1 つ作っている (librcsc の `ParamEntity::analyze()` は仮想関数でなく、値の型に `std::vector< std::string >` がないので、繰り返しを `ParamMap` で受けられない)。ユーザの判断で、今はこのままにした。直し方の案: (1) 同じ `parser` の `args()` を、最初の `parse()` の前に読んで集める (soccerwindow2 だけで直る)、(2) librcsc の `ParamEntity::ValuePtr` に繰り返しを受ける型を足す (librcsc の作業。他のプログラムでも使える)。(S13、D18)
  - (2026-12-23) librcsc の LIB-02 の Phase 4 で、`ParamEntity::ValuePtr` に `std::vector< std::string > *` が加わり、案 (2) で直せるようになった。追従 Issue は https://github.com/helios-base/soccerwindow2/issues/131 。
  - (2026-12-23) `docs/plan/2026-12-23-00_export-range-param-map.md` の Phase 1 で対応する。(S1、§4.1)
  - (2026-12-23) 対応した: `docs/plan/2026-12-23-00_export-range-param-map.md` の Phase 1 で、`--export-range` を `std::vector< std::string >` のオプションとして `ParamMap` に登録し、値を集める 2 つ目の `CmdLineParser` を消した。(S1、S2、4.1.2)
- [x] (2026-11-28) `ExportBatch::isAsked()` も、`QApplication` を作る前に `CmdLineParser` を作る。(S13、D18)
  - (2026-12-23) `docs/plan/2026-12-23-00_export-range-param-map.md` の Phase 1 で見直す。(S3、§4.1)
  - (2026-12-23) 対応した: `docs/plan/2026-12-23-00_export-range-param-map.md` の Phase 1 で見直し、今の形を残した。`QApplication` の前に、Qt のオプションを含む引数の名前を見る必要があり、`Options::parseCmdLine()` では代えられないため。`CmdLineParser` は引数を分けるだけに使う。理由を `isAsked()` のコメントに書いた。(S3、4.1.2)

## フォーメーションエディタの Undo と操作マニュアル (`docs/plan/2026-11-28-01_formation-editor-undo.md`)

- [ ] (2026-11-28) ツールバーの Undo/Redo のボタン。Edit メニューとキーだけにした。置くなら、`icons/svg/` に `undo.svg` と `redo.svg` を描き、`docs/icons.md` の手順で PNG を作る。(D2、§8)
- [ ] (2026-11-28) 履歴の一覧の表示 (`QUndoView` のようなもの)。(§8)
- [ ] (2026-11-28) 窓のタイトルに、変更があることの印 (`*`) を出すこと。変更の有無の判定 (`isModified()`) は、この計画で、保存した内容と比べる形に直す。(S9、§8)
- [ ] (2026-11-28) 履歴をファイルに残して、次の起動で戻すこと。(§8)
- [ ] (2026-11-28) 背景のフォーメーションの読み込みの取り消し。(§8)
- [ ] (2026-11-28) 表示やモードの切り替えの取り消し。(§8)
- [ ] (2026-11-28) Ball Sync Move による移動の取り消し。(D1、§8)
- [ ] (2026-11-28) データの選択 (一覧と番号) の取り消し。データの選択は、Player Auto Move がオンならフィールドの 1 組を上書きするが、取り消しの対象にしなかった。(D1、§8)
- [ ] (2026-11-28) soccerwindow2 の `configure` と CMake で、librcsc の版や関数 (`FormationData` のコピー、対の番号のまとめての設定) を調べること。古い librcsc ではコンパイルに失敗することを、文書に書くだけにした。(S18、§8)
  - (2026-12-23) `docs/plan/2026-12-23-00_export-range-param-map.md` の Phase 1 で、LIB-02 の後の librcsc (2026-12-23、librcsc の PR https://github.com/helios-base/librcsc/pull/144 以降。`std::vector< std::string >` のオプション) も要るようになった。これも文書に書くだけにした。(S4、§8)

### マニュアルを書くときに見つけた点 (D10、S16)

マニュアルを書くために画面とコードを照らし合わせて見つけた点のうち、Phase 3 で直さなかったもの。マニュアルには今の動きを書いた。

- [ ] (2026-11-30) データの番号の数え方が混ざっている。データの一覧の Index の列とフィールドの番号は 0 から、ツールバーの番号のスピンボックスと一覧の「Change Index」は 1 から数える (0 は選んでいない)。(D10、S16)
- [ ] (2026-11-30) パネルの入力欄の範囲 (X は ±57.5、Y は ±39) と、Apply やフィールドの操作で丸める範囲 (X は ±54.5、Y は ±36) が違う。(D10、S16)
- [ ] (2026-11-30) パネルの Pair の欄は `QIntValidator( -1, 11 )` で、12 などを入力の途中として受け付ける。Apply の整合の確かめ (`checkConsistency()`) を通り、librcsc の `setPositionPairs()` で「Illegal paired numbers」になる。(D10、S16)
- [ ] (2026-11-30) Ball Sync Move は、エディタを隠していても動き、ログのフレームに合わせてエディタのボールを動かし続ける (`MainData::syncFormationEditBall()` は編集のモードを見ない)。(D10、S16)
- [ ] (2026-11-30) Fit Model は、学習をやり直してフィールドの選手を模型の位置に動かすが、Undo の対象にしていない。(D10、S16)
- [ ] (2026-11-30) Editor メニューの「Formation Editor」(Ctrl+Alt+F) でエディタを隠すときは、保存を尋ねない (Close では尋ねる)。データは残り、次に表示したときに戻る。(D10、S16)
- [ ] (2026-11-30) 保存 (Save formation) で、既存のファイルへの書き込みに失敗すると、知らせずに「Save formation as...」のダイアログを開く。(D10、S16)
- [ ] (2026-11-30) `DrawConfig` の `fedit_*` の色とフォントは、設定から読むだけで使われていない。描画 (`FormationEditorPainter`) は固定の色を使う。三角形分割を消したときは、背景のフォーメーションの頂点を前景の赤のペンで描く。`M_background_font_pen` も使われていない。Show Circumcircle は、Show Triangulation がオンのときだけ描かれる。(D10、S16)
- [ ] (2026-11-30) ファイルのダイアログの始めの場所 (`last_filepath`) は、Open formation でだけ覚える。保存、背景のフォーメーション、学習データのダイアログは場所を覚えない。(D10、S16)
- [ ] (2026-11-30) View の「Tool Bar」の項目は、ツールバーをほかの方法で隠したときに、チェックが合わなくなる。(D10、S16)
- [ ] (2026-11-30) 題が「Error」のメッセージボックスの一部が、警告のアイコン (`QMessageBox::warning()`) を使う。(D10、S16)
- [ ] (2026-11-30) ツールバーのグリッドの幅のスピンボックスには、ラベルもツールチップもない。(D10、S16)
- [ ] (2026-11-30) エディタの窓が推奨の大きさより狭いと、足りない幅をおもにデータの一覧が受け持ち、一覧がとても狭くなる (最小の 600 px の窓で 70〜95 px。フォントによる)。値は切れず、横のスクロールバーが出る。パネルとの幅の分け方 (伸び縮みの割合や最小の幅) を決めれば直せる。(D10、S16)
- [ ] (2026-11-30) `Options` のコンストラクタで、`M_fedit_show_goalie_movable_area` を初期化していない (静的な初期化で偽になっている)。(D10、S16)
- [ ] (2026-11-30) 使われていない UI のコード: Data List の窓と項目、Edit メニューの Data のサブメニュー、ツールバーの Fit Model、Delete Data の Delete キー、`createMenuOptions()` (宣言だけ)、New のダイアログのほかの方式、一覧の `doubleClickItem()` と `dropMimeData()`、`SELECT_SAMPLE`。(D10、S16)
- [ ] (2026-11-30) Label Editor にも、同じ文言の揺れ (`No such a file or not readable. \n`) がある (フォーメーションエディタの外なので直さなかった)。(D10、S16)

## フォーメーションの版の履歴とメモ (`docs/plan/2026-11-30-00_formation-revision-history.md`)

- [ ] (2026-11-30) 履歴の置き場を、`.conf` の隣の `.formation-history/` のほかの場所 (ユーザのデータの場所など) にも指定できるようにすること。版の置き場 (`FormationRevisionStore`) は根を引数で受け取るので、`.conf` から置き場を決める部分と、設定 (メニュー、`~/.soccerwindow2`、コマンドラインの引数) を足せばよい。見積もりはコード 150〜250 行。場所を切り替えても、それまでの履歴は移らない。(D2、§8)
- [ ] (2026-11-30) `.conf` の名前の変更や移動 (`git mv`) の後に、履歴を付け替えること。今は、新しい名前のファイルの履歴が新しく始まる。(§8)
- [ ] (2026-11-30) ほかの人の履歴を取り込んだとき (`git pull`) などに、履歴の一覧を自動で更新すること (`QFileSystemWatcher`)。今回は Refresh で読み直す。(§8)
- [ ] (2026-11-30) 版どうしの詳しい差分の表示と、変わったデータのフィールドでの強調。今回は変更の要約 (数とロールの変化) だけを出す。(S13、§8)
- [ ] (2026-11-30) 版の `origin` (Save As の元のファイル) をたどって、別のファイルの履歴に移ること。(S10、§8)
- [ ] (2026-11-30) 古い版の自動の整理 (保持の上限)。(S17、§8)
- [ ] (2026-11-30) 版の書き手の名前を設定する UI。今は OS のログイン名 (`USER` か `USERNAME`) を使う。(S23、§8)
- [ ] (2026-11-30) `.conf` の書き込みを原子的にすること (一時ファイルに書いてから名前を変える)。今は `std::ofstream` で上書きする。(§8)
- [ ] (2026-11-30) 保存のときのメモのダイアログを出さない設定。(D4、§8)
- [ ] (2026-11-30) メモのダイアログに、前の保存からの Undo の操作の名前を並べること。`FormationEditHistory` は手の一覧を外に見せないので、それを見せる関数が要る。(§8)
- [ ] (2026-11-30) 版の検索と絞り込み (メモの文、書き手、期間など)。(§8)
- [ ] (2026-11-30) 学習データ (`.dat`) の履歴。(§8)
- [ ] (2026-11-30) 履歴をコマンドラインから扱う道具 (一覧、書き出しなど)。(§8)
- [ ] (2026-11-30) 学習データの 1 組ごとのメモ。(§8)
- [ ] (2026-11-30) 試合の結果 (ゲームログ、得点など) を、構造のある形で版に紐付けること。今回は、メモとノートの文で書く。(§8)
- [ ] (2026-11-30) 複数の `.conf` をまとめた 1 つの変更 (1 つのメモで、複数のファイルの版を作ること)。(§8)

## C++20 への移行 (`docs/plan/2026-12-18-00_cxx20-migration.md`)

- [ ] (2026-12-18) 文字列の解析と書式の置き換え。`sscanf` (約 82 行)、`std::strtod`・`std::strcmp` など (約 69 行) を `std::from_chars`・`std::string_view` に、`snprintf` など (約 97 行) を `std::format`・`QString` にする。解析の結果や表示の書式が変わりやすいため、回帰テストを用意してから別の計画で行う。librcsc の C++20 への移行 (LIB-01) の D5 と同じ判断。(D4、§8)
- [ ] (2026-12-18) `src/model/formation_edit_data.cpp` の `std::time()`・`std::localtime()` を、C++20 の chrono のタイムゾーン (`std::chrono::current_zone()`、`std::chrono::zoned_time`) にすること。GCC 14 から使え、CI の Ubuntu 24.04 の GCC 13.3 にはない。(§2.4、§8)
- [ ] (2026-12-18) `std::sort( v.begin(), v.end() )` などのアルゴリズムの呼び出しを、`std::ranges` のアルゴリズムにすること。LIB-01 と同じく扱わなかった。(§8)
- [ ] (2026-12-18) ビルドに入らない `src/qt/obsolete/` を消すか、残すか。C++20 の置き換えの対象から外した。(S6、§8)
- [ ] (2026-12-19) `#if 0` の中のコードと、呼ぶ所が `#if 0` の中にしかない関数 (`DebugMessageWindow::openFile()`・`createFile()` など) を消すか、残すか。C++20 の置き換えの対象から外し、置き換えずに残した。(S7、§8)
- [ ] (2026-12-18) C++ の機能に関わらない古いコードの整理。たとえば `src/qt/connect_dialog.cpp` の `QT_VERSION_CHECK(5, 0, 0)` の分岐 (今は Qt 5.15 以上が要るため、常に真)。(§8)
  - (2026-12-19) `player_type_dialog.cpp` のマクロ `HORIZONTAL_ADVANCE` も、Qt 5.15 以上では要らない。
- [ ] (2026-12-19) 既存の `auto` (約 67 行) を、型を書く形にすること。この計画で書くコードだけ、LIB-01 の D18 に合わせて型を書く。多くはラムダを受ける変数など、型を書けないもの。(S8、§8)
- [ ] (2026-12-19) 警告のフラグ (`-Wsuggest-override`、`-Wzero-as-null-pointer-constant`、`-Wvla`、`-Wextra-semi`) を、ビルドに常に付けること。Autotools は Qt のヘッダを `-I` で読むため、Qt のヘッダからの警告も出る。この計画では、手元のスクリプトで確かめる。(S15、§8)
- [ ] (2026-12-19) automake の警告 `'%'-style pattern rules are a GNU make extension` (`src/qt/Makefile.am` の moc の規則)。(§8)
- [ ] (2026-12-19) GCC 15 (Ubuntu 26.04) の警告 `'<anonymous>' may be used uninitialized [-Wmaybe-uninitialized]` (libstdc++ の `bits/std_function.h:393`)。`test/test_formation_contents.cpp` の 288 行目 (何も捕まえないラムダを、`replaceAt()` の `std::function` の引数に渡す所) から出る。C++20 への移行の前 (C++17) から出ていて、libstdc++ の中で出る誤検知とみられる。CI の Ubuntu 26.04 の CMake の job で出て、手元の GCC 13.3 では出ない。消すなら、ラムダを変数に受けてから渡すか、その所だけ警告を抑える。(D10、§2.3、§8)
- [ ] (2026-12-20) `ActionSequenceSelector::saveCurrentClickRank()` (`src/qt/action_sequence_selector.cpp`、「Save CLICK Rank」) で、書く数のクリックしていない項目が見つからないと、ループが終わらない。「1:n」でクリックしていない項目が指定した数より少ないとき、「Normal」で残りの項目がすべてクリック済みのとき、どのモードでもすべての項目をクリックしたときに起きる。「1:nRandom」の範囲外の読み出しは、この計画で直した。(D15、§8)
- [ ] (2026-12-20) `ActionSequenceSelector` が作るオプションの窓 (`ActionSequenceOptionWindow`) は親を持たず、どこでも消していない。テスト `action_sequence_selector` では、テストの後に消している。(D15、§8)
- [ ] (2026-12-20) 既存の `.first`・`.second` (約 94 か所) を構造化束縛にすること。この計画で書くコードでは、`std::pair` を受け取るときに構造化束縛を使ってよいことにした。(D11、§8)
