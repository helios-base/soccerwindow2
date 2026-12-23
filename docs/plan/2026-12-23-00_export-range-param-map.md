# `--export-range` を librcsc の `ParamMap` で受ける 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-12-23 |
| 最終更新日 | 2026-12-23 |
| 対象 | `develop` (`e562fa5`)。librcsc は `develop` の `3ff0661` (LIB-02 の取り込み、2026-12-23) |
| ブランチ | `feature/export-range-param-map`。`develop` の `e562fa5` から、ユーザが GitHub で作った |
| 計画 ID | SW2-05 |
| 計画 Issue | https://github.com/helios-base/soccerwindow2/issues/132 (https://github.com/helios-base/soccerwindow2/issues/131 のサブ Issue。S6) |
| 関連 | librcsc の LIB-02 が soccerwindow2 に作った追従 Issue https://github.com/helios-base/soccerwindow2/issues/131 (https://github.com/helios-base/librcsc/issues/142 に blocked by)。librcsc の計画書 https://github.com/helios-base/librcsc/blob/develop/docs/plan/2026-12-21-00_maintenance.md (4.4.2、D9、S10、S11。計画 Issue https://github.com/helios-base/librcsc/issues/138 、PR https://github.com/helios-base/librcsc/pull/144 )。`docs/plan/2026-11-28-00_frame-export.md` (S13、S14、S21、D18)。`docs/plan/2026-11-25-00_rcg-load-in-memory.md` (D14) |

## Phase と Issue

| Phase | 内容 | 実装の記録 | Issue |
|---|---|---|---|
| 1 | `--export-range` を `ParamMap` で受け、2 つ目の `CmdLineParser` をなくす (§4.1。D1、D3、S1〜S5) | 4.1.2 (2026-12-23) | https://github.com/helios-base/soccerwindow2/issues/132 |

## 1. 目的と方針

- Issue https://github.com/helios-base/soccerwindow2/issues/131 に対応する (D1)。librcsc の LIB-02 で、`rcsc::ParamEntity::ValuePtr` に `std::vector< std::string > *` が加わり、同じオプションを何度でも `ParamMap` で受けられるようになった (LIB-02 の D9)。`--export-range` をこの型で登録し、値を集めるために `Options::parseCmdLine()` が作っている 2 つ目の `CmdLineParser` をなくす。
- `ExportBatch::isAsked()` が `QApplication` を作る前に `CmdLineParser` を作る件も見直す。見直した結果、今の形を残し、理由をコメントに書く (S3)。
- 挙動 (受け付けるコマンドライン、範囲の順、ヘルプの文、誤りの扱い) は変えない。既存のテストは、そのまま通るようにする。
- この計画の後の soccerwindow2 は、LIB-02 の後の librcsc (2026-12-23 以降の `develop`) を要る (S4)。LIB-02 で直った `rcsc::gzread_file()` の例外への備え (`MainData::openRCG()` の try/catch) も、あわせて整理する (S5)。
- `docs/todo.md` を、冒頭の「書き方」(ユーザが足した) に合わせて書き直す (D2、§2.5)。

## 2. 現状 (`e562fa5`、2026-12-23 に調べた)

### 2.1 `--export-range` の受け方

- `Options::parseCmdLine()` (`src/model/options.cpp`) は、`--export-range` を、局所変数 `std::string export_range` で群 `Export Options` に登録する (632 行、641〜648 行)。登録は、ヘルプに出すことと、知らないオプションとして解析の誤りにしないためで、`ParamMap` は後の値で上書きするため、この変数は使わない。
- 値は、解析の後に 2 つ目の `rcsc::CmdLineParser split( argc, argv )` を作り、その `args()` (librcsc と同じ分け方の引数の列。`--name=value` は 2 つに分かれる) から、`--export-range` の次の引数を与えた順にすべて集めて、`ExportOptions::ranges` に入れる (780〜793 行)。frame-export の計画の S13 で決め、D18 でこのままにして `docs/todo.md` に記録した。
- 与えた出力のオプションの名前は、`parser.parsedOptionNames()` から `ExportOptions::given` に入れる (773〜779 行)。`--export-range` を繰り返すと、名前も繰り返して入る。
- `M_export_options = ExportOptions();` で、呼ぶたびに作り直す (631 行)。テストは `parseCmdLine()` を何度も呼ぶ。
- 解析と集め方は同じ分け方を使うため、ふつうの使い方では結果が一致する。ただし、集め方は引数の列を自分で見るため、`--export-range` という文字列がほかのオプションの値になっているとき (例: `--export-image-prefix --export-range --export-join`) にも、その次の引数を範囲として集める。解析は `--export-range` を名前の頭の値として読み、`--export-join` をスイッチとして読む。

### 2.2 `ExportBatch::isAsked()`

- `main()` (`src/qt/main.cpp`) は、`QApplication` を作る前に `ExportBatch::isAsked()` (`src/qt/export_batch.cpp`) を呼び、コマンドラインからの出力なら、プラットフォームを offscreen にする (frame-export の S14、S21)。
- `isAsked()` は、`rcsc::CmdLineParser split( argc, argv )` を、引数を librcsc と同じに分けるためだけに作る。`ParamMap` は使わない。`--` で始まる引数のうち、名前が `export-video`、`export-images`、`OPTION_NAMES` (コマンドラインからの出力にだけ使うオプション) のどれかであれば真を返す。値は解釈しない (`--debug-log-dir export-video` は出力にならない。テスト `export_batch` の `isAsked()`)。
- `isAsked()` の代わりに `Options::parseCmdLine()` を `QApplication` の前に呼ぶことはできない。
  - `QApplication` は、Qt のオプション (`-platform`、`-style` など) を `argv` から取り除く。`parseCmdLine()` は、`QApplication` の後に呼ぶことで、これらを見ずに済んでいる。前に呼ぶと、知らないオプションとして解析の誤り (`CmdLineParser::failed()`) になり、ヘルプを出して終わる。
  - 窓を出す起動では、`MainWindow` のコンストラクタが保存した設定を `Options` に読み (`MainWindow::readSettings()`)、その後の `parseCmdLine()` がコマンドラインの値で上書きする。順を変えると、保存した設定がコマンドラインより優先される。

### 2.3 librcsc の LIB-02

- LIB-02 は 2026-12-23 に librcsc の `develop` に入った (`3ff0661`、PR https://github.com/helios-base/librcsc/pull/144 )。https://github.com/helios-base/soccerwindow2/issues/131 の blocked by の https://github.com/helios-base/librcsc/issues/142 (LIB-02 の Phase 4) は閉じている (2026-12-23 に確かめた)。
- `std::vector< std::string > *` のオプションは、値が現れるたびに `push_back()` で後ろに足す。登録の前に入っていた値は消さない。値を出力するとき (`printValues()`、`printHelp()` の既定値) は、カンマで区切って 1 つにする (LIB-02 の D9)。
- ヘルプのオプションの書式 (`ParamEntity::printFormat()`) は、スイッチでない型と同じく `--export-range <Value>` になる。soccerwindow2 は群 `Export Options` のヘルプを既定値なし (`printHelp( std::cout, false )`) で出すため、ヘルプの文は変わらない見込み。
- librcsc には版を表すマクロがない (`rcsc/version.h` は `rcsc::version()` の関数だけ)。LIB-02 の前の librcsc では、`std::vector< std::string > *` を `ValuePtr` にできず、`options.cpp` のコンパイルが失敗する。
- LIB-02 の Phase 4 で、`rcsc::gzread_file()` は、通常のファイルでないパスに false を返し、読む所で出た例外も捕まえて false を返すようになった (LIB-02 の S11)。soccerwindow2 の `MainData::openRCG()` (`src/model/main_data.cpp` の 115〜134 行) は、前の librcsc がディレクトリで `std::length_error` を投げたため、`gzread_file()` を try/catch で囲んでいる (rcg-load-in-memory の計画の D14)。テスト `rcg_loading` (`test/test_rcg_loading.cpp` の 168〜172 行) のコメントも、例外を投げることを書いている。

### 2.4 テスト

- `export_batch` (`test/test_export_batch.cpp`) の `options()` は、`--export-range` の繰り返し、`--name=value` の形、`-` で始まる値 (`-50`) を、与えた順に受けることを確かめる。続けて別のコマンドラインで `parseCmdLine()` を呼び、前の範囲が残らないことも確かめる。`isAsked()` は、出力のオプションの有無の判定を確かめる。
- `soccerwindow2_export` (`test/smoke_export.sh`) は、`--export-range` を 2 回 (`--name=value` の形を含む) 与えて、2 つの範囲の画像を書くことを確かめる。
- `soccerwindow2_help` (`test/smoke_help.sh`) は、`--help` がヘルプを出すことを確かめる。

### 2.5 `docs/todo.md` の項目の分類

ユーザが、todo.md の冒頭に「書き方」の節を足した (D2)。今の項目はチェックボックスのない形で、いくつかの項目に複数の作業がある。項目を次のとおり分類した。ここに挙げない項目は、チェックボックスを付けて残す。

| 項目 | 扱い | 理由 |
|---|---|---|
| `--export-range` の値を集める 2 つ目の `CmdLineParser` (frame-export の S13、D18) | この計画の Phase 1 で対応する | Issue https://github.com/helios-base/soccerwindow2/issues/131 。`ExportBatch::isAsked()` の件を、別の項目に分ける |
| librcsc の `gzread_file()` が通常のファイルでないものを拒むこと (rcg-load-in-memory の D14) | 消す | librcsc の LIB-02 の Phase 4 で対応した (LIB-02 の S11)。soccerwindow2 の備えは、この計画で整理する (S5) |
| librcsc の todo.md の「RCG パーサの高速化」の最初の項目に、計画書と PR を書き添えること | 消す | librcsc の LIB-02 で、その項目が消えた (soccerwindow2 で対応したため。LIB-02 の §2.6) |
| 3D 表示の出力 (frame-export の D2) | 消す | soccerwindow2 には 3D 表示がない。作業ではなく、対象外にした決定の記録 |
| 再生しながらの画面の録画 (frame-export の §8) | 消す | OBS などに任せると決めた。作業ではなく決定の記録 |
| フォーメーションエディタのマニュアルで見つけた点のうち、自動のバックアップ (formation-editor-undo の D10、S16) | 消す | 版の履歴の計画の Phase 2 で、版の履歴に置き換えた (その計画の D6、S20) |
| 版を消した後に、子の版の親を付け替えること (formation-revision-history の S17) | 消す | 2026-12-01 にユーザが要らないと判断した (その計画の D17)。同じ項目の「古い版の自動の整理」は残す |
| `static constexpr` にしない `static const` のメンバ (cxx20-migration の D7、S14) | 消す | `.cpp` に残すこと、`constexpr` にできないことの決定の記録。その計画の D7、D12、S14 に残る |
| 複数の作業を書いた項目 | 分ける | 「書き方」の 1 つの項目に 1 つの作業。フォーメーションエディタのマニュアルで見つけた 16 の点、`ExportBatch::isAsked()`、背景のフォーメーションの読み込みと表示やモードの切り替えの取り消し、Ball Sync Move とデータの選択の取り消し、`src/qt/obsolete/` と `#if 0` の中のコード |
| 項目の後に日付を付けて書き足した文 | 字下げしたリストにする | 「書き方」の調べたことや経緯の書き方 (Qt 5.15 より古い Qt のための `HORIZONTAL_ADVANCE` など) |

## 3. 決定事項

### 3.1 メンテナの決定

| # | 決定 | 決めた日 | いつ決めたか |
|---|---|---|---|
| D1 | Issue https://github.com/helios-base/soccerwindow2/issues/131 に対応する計画を作る | 2026-12-23 | 計画の依頼 |
| D2 | `docs/todo.md` の冒頭に「書き方」の節を足した (ユーザ)。todo.md は、CLAUDE.md の規則とこの節に従って更新する | 2026-12-23 | 計画の依頼 |
| D3 | コマンドラインの解析を Qt の `QCommandLineParser` に移さず、この計画は librcsc の `ParamMap` で受ける方針 (S1) で進める。移行は `docs/todo.md` にも記録しない。ユーザが、`Options` が model にあって Qt から独立しているために `QCommandLineParser` を使えないことを挙げ、設計を工夫して使うほうがよいかを尋ねた。Claude が、移る場合の 2 つの案 (model を QtCore に依存させる、解析を `src/qt` に移して `Options` は値を持つだけにする) と、利点 (繰り返しなどが Qt の標準の動きになる、rcssmonitor と書き方がそろう) と費用 (群に分けたヘルプを自前で書く、105 個のオプションと `parseCmdLine()` を呼ぶテストの書き直し、`isAsked()` の事前の走査は残る) を示し、#131 のためだけには移らないことを勧めた | 2026-12-23 | 計画の確認 |

### 3.2 設計上の判断 (Claude)

計画の確定のときに、ユーザが確かめる。

| # | 判断 | 理由 |
|---|---|---|
| S1 | `--export-range` を、`ExportOptions::ranges` (`std::vector< std::string >`) へのポインタで群 `Export Options` に登録する。局所変数 `export_range` と、値を集める 2 つ目の `CmdLineParser` を消す | LIB-02 の型は、値を与えた順に後ろに足す。解析と集め方が同じ処理になり、§2.1 のずれもなくなる (frame-export の S13 が求めた「解析と集め方の解釈がずれない」が、作りで保たれる) |
| S2 | `parseCmdLine()` の初めの `M_export_options = ExportOptions();` は、登録の前に置いたまま残す | LIB-02 の型は、登録の前に入っていた値を消さない (LIB-02 の D9)。`parseCmdLine()` を何度も呼んだとき (テスト) に、前の範囲が残らないようにする。既存のテスト `export_batch` が確かめている (§2.4) |
| S3 | `ExportBatch::isAsked()` は、今の形 (`CmdLineParser` で引数を分けて、名前だけを見る) を残す。`QApplication` の前に引数を見る理由 (§2.2) を、`isAsked()` の文書のコメントに書く。<br>出力のオプションを `ParamMap` で解析して判定する案 (登録を `Options` と分け合う) は採らない | `isAsked()` は、`QApplication` を作る前に、Qt のオプションを含む `argv` を見る必要があり、`parseCmdLine()` で代えられない (§2.2)。`ParamMap` で解析しても `CmdLineParser` は要り、`OPTION_NAMES` の代わりに登録を分け合う仕組みが要るが、判定は変わらない。`CmdLineParser` は引数を分けるだけで、値を集める 2 つ目の解析ではない。`QCommandLineParser` を使う rcssmonitor (develop `0431964`) も、`QApplication` の前に argv を調べる `exportAsked()` (`src/main.cpp`) を持つ |
| S4 | 求める librcsc を、LIB-02 の後 (2026-12-23、PR https://github.com/helios-base/librcsc/pull/144 以降の `develop`) にする。`configure` と CMake では確かめず、`docs/build.md` と `RELEASE_NOTES.md` に書く。前の librcsc でビルドしたときのコンパイラの誤りを、Phase 1 で確かめて書く | librcsc に版のマクロがない (§2.3)。版を確かめる仕組みは `docs/todo.md` の既存の項目 (formation-editor-undo の S18) にあり、前に librcsc の版を上げたとき (2026-11-25、2026-11-28) も文書に書いた。README はすでに最新の librcsc (`develop`) を求めている |
| S5 | `MainData::openRCG()` の `gzread_file()` の try/catch を消し、`main_data.cpp` と `test/test_rcg_loading.cpp` のコメントを、例外を投げない今の librcsc に合わせて直す | S4 で LIB-02 の後の librcsc を求めるため、前の librcsc の不具合への備えは要らなくなる。残すとコメントが誤りになる。ディレクトリを読めないことは、テスト `rcg_loading` が確かめ続ける |
| S6 | 計画 Issue を、追従 Issue https://github.com/helios-base/soccerwindow2/issues/131 のサブ Issue にする。https://github.com/helios-base/soccerwindow2/issues/131 は、この計画の取り込みの後、ユーザの確認を受けて閉じる。Phase は 1 つなので、サブ Issue は作らず、計画 Issue が Phase 1 の Issue を兼ねる | https://github.com/helios-base/soccerwindow2/issues/131 から、この計画までをたどれる (SW2-04 の S20 と同じ)。CLAUDE.md の「Phase が 1 つの計画」 |
| S7 | ソースとテストのコメントで frame-export の計画の S13 を指す所 (`options.cpp`、`options.h`、`export_batch.h`・`.cpp`、`test/test_export_batch.cpp`) は、この計画書を指すように直す。frame-export の計画書は変えない | コメントが今の作りを説明するようにする。古い計画書は、その時点の記録として残す |

## 4. 設計

### 4.1 Phase 1: `--export-range` を `ParamMap` で受ける

#### 4.1.1 設計

- `src/model/options.cpp` (S1、S2、S7):
  - `--export-range` を `&M_export_options.ranges` で登録し、局所変数 `export_range` を消す。ヘルプの文は変えない。
  - 解析の後の、2 つ目の `CmdLineParser` で値を集めるブロックを消す。`given` を作るループは残す。
  - コメントを、`ParamMap` が与えた順に値を足すことと、`M_export_options` を作り直す理由 (S2) に直す。
- `src/model/options.h`: `ExportOptions` の文書のコメントの S13 の参照を直す (S7)。
- `src/qt/export_batch.h`・`.cpp`: `isAsked()` は変えない。文書のコメントに、`QApplication` の前に、Qt のオプションを含む引数を自分で見る理由 (§2.2) を書く (S3、S7)。
- `src/model/main_data.cpp`: `openRCG()` の try/catch を消し、コメントを直す (S5)。`<exception>` の読み込み (57 行。この try/catch のためのもの) も消す。
- テスト:
  - `test/test_export_batch.cpp`: `options()` に、`--export-range` という文字列がほかのオプションの値になっているときに、範囲として集めないこと (§2.1 の例。`--export-images d --export-image-prefix --export-range --export-join` で、範囲がなく、名前の頭が `--export-range`、`--export-join` が真) を足す。前の作りでは失敗し、S1 の後に通る。コメントの参照を直す (S7)。
  - `test/test_rcg_loading.cpp`: コメントを直す (S5)。
- 文書:
  - `docs/build.md`: 要件の表の librcsc を、2026-12-23 (PR https://github.com/helios-base/librcsc/pull/144 ) 以降にする (S4)。
  - `RELEASE_NOTES.md`: `--export-range` を librcsc の `ParamMap` で受けるようにしたこと (使い方は変わらない)、LIB-02 の後の librcsc が要ること、前の librcsc でのビルドの誤り (S4)。
  - `docs/todo.md`: `--export-range` の 2 つ目の `CmdLineParser` と `ExportBatch::isAsked()` の項目にチェックを入れ、対応した節を書き足す。librcsc の版を `configure` と CMake で調べる項目に、この計画で要る版を書き足す (S4)。
- コミットの前に、手元で次を確かめる。
  - librcsc の `develop` (`3ff0661`) を `git archive` で scratchpad に取り出し、一時の prefix にインストールして、soccerwindow2 を CMake (Qt5・Qt6) と Autotools でビルドする。警告が 0 件で、`ctest` と `make check` が通る。
  - 変更の前と後のビルドで、`soccerwindow2 --help` の出力が同じこと (一時の `HOME` と offscreen で動かす)。
  - LIB-02 の前の librcsc (`7d3f873`) のヘッダで `options.cpp` をコンパイルし、失敗することと、その誤りの文 (`RELEASE_NOTES.md` に書く) を確かめる (S4)。

#### 4.1.2 実装 (2026-12-23)

4.1.1 のとおりにした。計画から決めたことも書く。

- `src/model/options.cpp` (S1、S2、S7): `--export-range` を `&M_export_options.ranges` で登録し、局所変数 `export_range` と、解析の後に 2 つ目の `CmdLineParser` で値を集めるブロックを消した。`M_export_options = ExportOptions();` は登録の前に残し、その理由 (S2) をコメントに書いた。消したブロックでしか使っていなかった `<list>` の読み込みも消した。ヘルプの文は変えていない。
- `src/model/options.h`: `ExportOptions` の文書のコメントに、`ParamMap` が値を足すことと、この計画書の S1 を書いた (S7)。
- `src/qt/export_batch.h`・`.cpp` (S3、S7): `isAsked()` のコードは変えていない。文書のコメントに、引数の名前だけを見て解析しないこと、`parseCmdLine()` は `QApplication` の後 (Qt のオプションが取り除かれた後) と、窓を出す起動では保存した設定を読んだ後に呼ぶため、代えられないことを書いた。
- `src/model/main_data.cpp` (S5): `openRCG()` の try/catch と `<exception>` の読み込みを消した。コメントに、LIB-02 の後の `gzread_file()` が、通常のファイルでないパスと読む所の誤りで、例外を出さずに false を返すことを書いた。
- テスト:
  - `test/test_export_batch.cpp`: `options()` に、`--export-images dir --export-image-prefix --export-range --export-join` で、範囲がなく、名前の頭が `--export-range`、`--export-join` が真になることを足した。ファイルの冒頭と、繰り返しの確かめのコメントに、この計画書の S1 を書いた (S7)。
  - `test/test_rcg_loading.cpp`: ディレクトリの確かめのコメントを、LIB-02 の後の `gzread_file()` の動きに直した (S5)。確かめる内容は変えていない。
- 文書:
  - `docs/build.md`: 要件の表の librcsc を「2026-12-23 (PR #144) or later」にした (S4)。
  - `RELEASE_NOTES.md`: 「`--export-range` is read by the option parser of librcsc (2026-12-23)」の項目を、CI の ccache の項目の後に足した。librcsc の版、前の librcsc でのビルドの誤り、`--export-range` が別のオプションの値のときの違いを書いた (S4)。
  - `docs/todo.md`: `--export-range` の 2 つ目の `CmdLineParser` と `ExportBatch::isAsked()` の項目にチェックを入れ、対応した節を書き足した。librcsc の版を `configure` と CMake で調べる項目に、この計画で要る版を書き足した (S4)。
- コミットの前に確かめたこと (`.tmp/sw2-05/prepare.sh`、`.tmp/sw2-05/check.sh`、`.tmp/sw2-05/check-new-test-before.sh`。GCC 13.3、Qt 5.15.13・6.4.2。ビルドは scratchpad の作業ツリーの写しで行った):
  - librcsc の `develop` (`3ff0661`) を一時の prefix にインストールした。soccerwindow2 は、それを `librcscConfig.cmake` で見つけ、実行のときもそれを読んだ (`LD_LIBRARY_PATH` を外して `ldd` で確かめた)。
  - CMake: Qt6 と Qt5 で警告 0 件。`ctest` は 29 個のうち 28 個が通り、rcssserver を要る `monitor_client_live` はスキップした。
  - Autotools (Qt6): コンパイラの警告 0 件 (`./bootstrap` の automake の警告 `'%'-style pattern rules` は、`docs/todo.md` にある前からのもの)。`make check` は 4 個すべて通った。
  - `soccerwindow2 --help` (Qt6。一時の `HOME` と offscreen) の出力は、変更の前 (`cee3551`) と後で同じだった (260 行、終了コード 1)。
  - 足したテストは、変更の前の作りでは失敗した (`s.ranges.isEmpty()` が偽。前の作りは `--export-join` を範囲として集める)。変更の後は通る。
  - テスト `rcg_loading` のディレクトリの確かめは、ext4 の上 (scratchpad のソースの写しの `test/data`) でも、try/catch なしで通った。
  - LIB-02 の前の librcsc (`7d3f873`) のヘッダでは、変更の後の `options.cpp` は `--export-range` の登録 (642 行) で `no match for call to '(rcsc::ParamMap::Registrar) (..., std::vector<std::__cxx11::basic_string<char> >*, ...)'` の誤りになった。変更の前の `options.cpp` は、同じヘッダでコンパイルできた。

### 4.2 librcsc との関係

- この計画は、librcsc の LIB-02 の追従 Issue https://github.com/helios-base/soccerwindow2/issues/131 の作業である。librcsc に新しい Issue は要らない。
- この計画の後の soccerwindow2 は、LIB-02 の前の librcsc ではビルドできない (S4)。CI は librcsc の `develop` (LIB-02 の後) をビルドして使うため、変えない。
- このリポジトリに依存するリポジトリはないため、ほかの追従 Issue は要らない。

## 5. Phase

| # | 作業 | 完了条件 |
|---|---|---|
| 1 | `--export-range` を `ParamMap` で受け、2 つ目の `CmdLineParser` をなくす (§4.1) | `Options::parseCmdLine()` に、値を集める 2 つ目の `CmdLineParser` がない。`ExportBatch::isAsked()` を見直した結果 (S3) が、コメントと計画書にある。`MainData::openRCG()` の try/catch がない (S5)。`--help` の出力が変わらない。CMake (Qt5・Qt6) と Autotools で警告が 0 件で、`ctest` (足したテストを含む)、`make check`、CI が通る。`docs/todo.md` の 2 つの項目にチェックが入る |

## 6. テスト

- 既存のテスト: `ctest` (CMake の Qt5 と Qt6)、`make check`、`make distcheck`、CMake の `distcheck`。CI は今の構成 (Ubuntu 24.04・26.04、Qt5・Qt6、CMake・Autotools の 8 つの job) のまま。librcsc は `develop` (LIB-02 の後) をビルドして使う。
- 足すテスト: `export_batch` の `options()` に、`--export-range` がほかのオプションの値のときの場合 (§4.1.1)。`--export-range` の繰り返し、`--name=value` の形、`-` で始まる値、前のコマンドラインの値が残らないことは、既存のテスト (§2.4) が確かめる。
- 手元の確かめ (`.tmp/` のスクリプト。ビルドは scratchpad で行う): LIB-02 の後の librcsc でのビルドとテスト、`--help` の出力の比べ、LIB-02 の前の librcsc のヘッダでのコンパイル (§4.1.1)。
- soccerwindow2 を動かすテストは、`HOME` を一時ディレクトリにして、`QT_QPA_PLATFORM=offscreen` で動かす (既存のテストと同じ)。

## 7. 変更するファイル (見込み)

- ソース: `src/model/options.cpp`、`src/model/options.h`、`src/model/main_data.cpp`、`src/qt/export_batch.h`、`src/qt/export_batch.cpp`
- テスト: `test/test_export_batch.cpp`、`test/test_rcg_loading.cpp`
- 文書: `docs/build.md`、`RELEASE_NOTES.md`、`docs/todo.md`

## 8. 対象外

- `configure` と CMake で librcsc の版を確かめること (S4)。`docs/todo.md` の既存の項目 (formation-editor-undo の S18) に、この計画で要る版を書き足す。

## 9. 記録

### 2026-12-23: 計画を作成した

- 依頼: Issue https://github.com/helios-base/soccerwindow2/issues/131 に対応する (D1)。ユーザが `docs/todo.md` に「書き方」の節を足し、todo.md は CLAUDE.md の規則とこの節に従って更新することになった (D2)。
- https://github.com/helios-base/soccerwindow2/issues/131 の前提 (LIB-02 の `develop` への取り込み) が満たされ、blocked by の https://github.com/helios-base/librcsc/issues/142 が閉じていることを確かめた (§2.3)。
- `Options::parseCmdLine()` と `ExportBatch::isAsked()` の作り (§2.1、§2.2)、librcsc の `ParamMap` と `CmdLineParser` の LIB-02 の後の動き (§2.3)、既存のテスト (§2.4) を調べた。`isAsked()` は `parseCmdLine()` で代えられないため、今の形を残す案にした (S3)。LIB-02 の後の librcsc を求めるため、`MainData::openRCG()` の try/catch を整理する案にした (S5)。
- `docs/todo.md` を、「書き方」に合わせて書き直した (§2.5)。
  - 「書き方」の節の、行の途中で折り返されていた 3 か所 (句点や「す。」が次の行に分かれていた) をつないだ。
  - 項目をチェックボックスのリストにし、項目の後に日付を付けて書き足した文を、字下げしたリストにした。
  - 複数の作業を書いた項目を分けた。フォーメーションエディタのマニュアルで見つけた点は、小見出しの下の項目にした。
  - 古くなった 7 つの項目 (一部を含む) を消した。理由は §2.5 の表に書いた。
  - この計画で対応する 2 つの項目 (`--export-range` の 2 つ目の `CmdLineParser`、`ExportBatch::isAsked()`) に、その旨を書き足した。
- 計画の確認で、ユーザが `QCommandLineParser` を使う設計にすべきかを尋ねた。model のライブラリが librcsc だけに依存していること (`src/model/CMakeLists.txt`)、オプションが 10 の群の 105 個 (うちスイッチが 62 個) であること、rcssmonitor も `QApplication` の前に argv を調べることを確かめて、移る場合の案と利点と費用を示した。この計画では移らず、todo.md にも記録しないことになった (D3)。計画書の方針 (S1〜S7、§2.5 の todo.md の書き直し) は、案のとおりになった。

この後: ブランチ `feature/export-range-param-map` の作成の後に、計画書と `docs/todo.md` をコミットする。計画の確定時に、計画 ID を振り、計画 Issue (https://github.com/helios-base/soccerwindow2/issues/131 のサブ Issue。S6) の案を示す。Phase 1 は、ユーザの確認を受けてから始める。

### 2026-12-23: 計画を確定した

- 計画 ID を SW2-05 にした (このリポジトリの計画 Issue は SW2-01〜SW2-04 だった)。
- ユーザが GitHub で `feature/export-range-param-map` を `develop` の `e562fa5` から作った。
- 計画 Issue https://github.com/helios-base/soccerwindow2/issues/132 (ラベル `plan`) を、追従 Issue https://github.com/helios-base/soccerwindow2/issues/131 のサブ Issue として作った (S6)。Phase は 1 つなので、サブ Issue は作らず、計画 Issue が Phase 1 の Issue を兼ねる。Project に加えて、Status を Todo にした。冒頭の表と「Phase と Issue」の表に書いた。

この後: ユーザの指示を受けてから、Phase 1 を始める。

### 2026-12-23: Phase 1 を実装した

- `--export-range` を `ParamMap` で受け、値を集める 2 つ目の `CmdLineParser` を消した (S1、S2)。`ExportBatch::isAsked()` は見直した結果、今の形を残し、理由をコメントに書いた (S3)。`MainData::openRCG()` の try/catch を消した (S5)。`--export-range` が別のオプションの値のときのテストを足した。文書と `docs/todo.md` を直した (4.1.2)。
- 確かめたこと: LIB-02 の後の librcsc で、CMake (Qt5・Qt6) と Autotools のコンパイラの警告が 0 件。`ctest` 29 個 (`monitor_client_live` はスキップ) と `make check` 4 個が通った。`--help` の出力は変わらなかった。足したテストは変更の前に失敗し、後に通った。LIB-02 の前の librcsc のヘッダでは、`options.cpp` のコンパイルが失敗した (4.1.2)。

この後: ユーザの確認を受けてコミットし、プッシュする。このブランチの push では CI が動かないため、`workflow_dispatch` で CI を動かして確かめる。Phase 1 の完了の確認を受けた後、PR のタイトルと説明の案を示す。
