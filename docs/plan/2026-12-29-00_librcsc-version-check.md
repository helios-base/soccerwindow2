# 実行時に読み込んだ librcsc の版の確かめ 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-12-29 |
| 最終更新日 | 2026-12-29 |
| 対象 | `develop` (`2b7332a`)。librcsc は `develop` の `a29e97a` (LIB-05 の取り込み、版は 20261229.01) |
| ブランチ | `feature/librcsc-version-check`。`develop` の `2b7332a` から、ユーザが GitHub で作った |
| 計画 ID | SW2-07 |
| 計画 Issue | https://github.com/helios-base/soccerwindow2/issues/145 (https://github.com/helios-base/soccerwindow2/issues/144 のサブ Issue。S10) |
| 関連 | librcsc の LIB-05 が soccerwindow2 に作った追従 Issue https://github.com/helios-base/soccerwindow2/issues/144 (https://github.com/helios-base/librcsc/issues/167 に blocked by)。librcsc の計画書 https://github.com/helios-base/librcsc/blob/develop/docs/plan/2026-12-28-00_maintenance.md (§4.5、D12、S15、S16。計画 Issue https://github.com/helios-base/librcsc/issues/162 、PR https://github.com/helios-base/librcsc/pull/168 )。`docs/plan/2026-12-25-00_heatmap.md` (S18) |

## Phase と Issue

| Phase | 内容 | 実装の記録 | Issue |
|---|---|---|---|
| 1 | 読み込んだ librcsc の版を起動のときに確かめ、違えば警告する。`--version` に librcsc の版を出す (§4.1。D1〜D3、S1〜S9) | — | https://github.com/helios-base/soccerwindow2/issues/145 |

## 1. 目的と方針

- Issue https://github.com/helios-base/soccerwindow2/issues/144 に対応する。librcsc の LIB-05 で足された `rcsc::check_library_version()` を起動のときに呼び、実行時に読み込んだ librcsc の版が、ビルドに使ったヘッダの版と違うことに気づけるようにする。
- 版が違っても止めずに、警告して続ける (D1)。警告は標準エラー出力に出し、窓を出す起動ではダイアログでも知らせる (D2)。
- `--version` に、読み込んだ librcsc の版を出す (D3)。
- 要求する librcsc の版を、この関数を足した 20261229.01 に上げる (S1)。

## 2. 現状 (`2b7332a`、2026-12-29 に調べた)

### 2.1 librcsc の `rcsc::check_library_version()`

- LIB-05 の Phase 5 で、`rcsc/version.h` (`rcsc/version.h.in` から作られる) にインライン関数 `rcsc::check_library_version()` が足された。`std::strcmp( version(), RCSC_VERSION_STRING ) == 0` を返す。インライン関数なので、`RCSC_VERSION_STRING` は呼ぶプログラムをコンパイルしたときのヘッダの版になり、`rcsc::version()` は実行時に読み込んだ librcsc の版を返す。`rcsc::version()` はどの版の librcsc にもあるため、この関数がない古い librcsc も検出できる。
- 20261229.01 (librcsc の `develop` の `a29e97a`、PR https://github.com/helios-base/librcsc/pull/168 、2026-12-29) から使える。`#if` では `RCSC_VERSION_NUMBER < 2026122901`、CMake では `find_package(librcsc 20261229.01 ...)` で確かめる。
- librcsc の文書 (`docs/build.md` の「Checking the version」) は、`main()` の初めで呼び、false なら止める例を示している。関数は版が等しいことを確かめ、新しい版も受け入れない。SOVERSION を変えずに ABI が版の間で変わりうるため (LIB-05 の D12)。版の下限は、ビルドのときに確かめる。
- https://github.com/helios-base/soccerwindow2/issues/144 の blocked by の https://github.com/helios-base/librcsc/issues/167 は閉じている (2026-12-29 に確かめた)。

### 2.2 soccerwindow2 の librcsc の版の確かめ

- `CMakeLists.txt` の 36 行の `LIBRCSC_REQUIRED_VERSION` (20261226.01) で、`find_package(librcsc ...)` (`librcscConfig.cmake`) と `find_package(Librcsc ...)` (`cmake/FindLibrcsc.cmake`) に版の下限を渡す。
- `configure.ac` の 120〜132 行で、`#if RCSC_VERSION_NUMBER < 2026122601` をコンパイルして確かめる。
- `docs/build.md` は、要件の表 (26 行)、CMake の出力の例 (184〜196 行)、`configure` の出力の例 (437 行) に 20261226.01 を書いている。`CMakeLists.txt` と `configure.ac` のコメントは、3 か所を一緒に直すことを求めている (heatmap の S18)。
- CI は、librcsc の `develop` を毎回の最新のコミットでビルドして使う (`.github/workflows/build.yml`)。今は 20261229.01 になる。

### 2.3 `main()` と `--version`

- `main()` (`src/qt/main.cpp`) は、見出し (Copyright の枠) を標準出力に出した後、`ExportBatch::isAsked()` でコマンドラインからの出力かを見て、`QApplication` を作る。
  - コマンドラインからの出力: プラットフォームを offscreen にし、窓を作らずに出力して終わる。
  - 窓を出す起動: `MainWindow` を作り (保存した設定を読む)、`Options::parseCmdLine()` を呼ぶ。`--help` と `--version` では false が返り、`main()` は 1 を返して終わる。その後、`win.show()`、`win.init()`、`app.exec()` と進む。
- `--version` は、`Options::parseCmdLine()` (`src/model/options.cpp` の 785〜790 行) で `soccerwindow2 Version <VERSION>` を標準出力に出す。librcsc の版は出さない。
- `main.cpp` は、CMake の GUI のライブラリ `soccerwindow2_gui` に入らない (`src/qt/CMakeLists.txt`)。テストから `main.cpp` の関数は呼べない。

### 2.4 読み込まれる librcsc

- CMake と Autotools のビルドは、librcsc の場所を実行ファイルに記録する (RUNPATH)。ただし `LD_LIBRARY_PATH` は RUNPATH より先に探されるため、`LD_LIBRARY_PATH` に別の librcsc があると、そちらを読み込む。librcsc の SOVERSION は 20 のままで、動的リンカは版の違いを区別しない。
- 手元のビルド (`build/`、CMake、Ubuntu 24.04 の GCC 13.3) の実行ファイルは、`BIND_NOW` (`FLAGS_1` に `NOW PIE`) を持つ。読み込みのときにすべてのシンボルを解決するため、読み込んだ librcsc に要るシンボルがなければ、動的リンカが `main()` の前に止める。`rcsc::check_library_version()` が意味を持つのは、シンボルはそろっているが版が違う場合 (クラスの大きさが変わった場合など) である。
- 静的な初期化 (名前空間の変数のコンストラクタ) は `main()` の前に動くため、そこでの誤動作は確かめられない。

### 2.5 テストの仕組み

- `test/smoke_help.sh` (`--help`) と `test/smoke_export.sh` (コマンドラインからの出力) は、CMake の `ctest` と Autotools の `make check` (`Makefile.am` の `TESTS`) の両方で動く。どちらも、`HOME` などを一時ディレクトリにして動かす。
- Qt Test のテストは CMake だけで、`soccerwindow2_gui` にリンクする。`test/modal_closer.h` の `ModalCloser` は、テストの中で出たモーダルなダイアログを閉じ、メッセージボックスの文を記録する。
- Autotools のビルドは libtool を使わず (`configure.ac` は `AC_PROG_RANLIB` だけ)、共有ライブラリを作る仕組みを持たない。

### 2.6 `docs/todo.md` の項目の見直し

- この計画で対応する既存の項目はない。
- チェックを入れた次の 4 つの項目は、対応した計画の計画 Issue がすべて閉じているため、この計画の最初のコミットで消す (todo.md の「書き方」)。

| 項目 | 対応した計画 | 計画 Issue |
|---|---|---|
| librcsc の版や関数を `configure` と CMake で調べること (formation-editor-undo の S18) | `docs/plan/2026-12-25-00_heatmap.md` の Phase 2 | https://github.com/helios-base/soccerwindow2/issues/135 (閉じている) |
| `src/qt/obsolete/` を消すか、残すか (cxx20-migration の S6) | `docs/plan/2026-12-25-00_heatmap.md` の Phase 1 | https://github.com/helios-base/soccerwindow2/issues/135 (閉じている) |
| デバッグメッセージの窓が、オフラインクライアントのコマンドを決める前にログを消すこと | `docs/plan/2026-12-25-00_heatmap.md` の §4.8 | https://github.com/helios-base/soccerwindow2/issues/135 (閉じている) |
| デバッグログの円と長方形が、180 度回る表示でずれること | `docs/plan/2026-12-25-00_heatmap.md` の §4.8 | https://github.com/helios-base/soccerwindow2/issues/135 (閉じている) |

## 3. 決定事項

### 3.1 メンテナの決定

| # | 決定 | 決めた日 | いつ決めたか |
|---|---|---|---|
| D1 | `rcsc::check_library_version()` が false を返しても止めず、警告して続ける。誤動作するかもしれないことは利用者に任せる。librcsc の文書の例 (止める) とは違う | 2026-12-29 | 計画の作成時 |
| D2 | 警告は標準エラー出力に出し、窓を出す起動では、ダイアログでも知らせる。コマンドラインからの出力では、ダイアログは出さない | 2026-12-29 | 計画の作成時 |
| D3 | `--version` の出力に、読み込んだ librcsc の版 (`rcsc::version()`) を足す。起動のたびに出す見出しには足さない | 2026-12-29 | 計画の作成時 |

### 3.2 設計上の判断 (Claude)

計画の確定のときに、ユーザが確かめる。

| # | 判断 | 理由 |
|---|---|---|
| S1 | 要求する librcsc の版を 20261229.01 に上げる。`CMakeLists.txt` の `LIBRCSC_REQUIRED_VERSION`、`configure.ac` の `#if` と文、`docs/build.md` の 3 か所 (§2.2) を一緒に直す | `rcsc::check_library_version()` はこの版から使える。古い librcsc では、関数がないというコンパイラの誤りになり、理由がわからない (heatmap の S18 と同じ考え) |
| S2 | 版の確かめは、`main()` の見出しを出した直後、`QApplication` を作る前に行う。違えば、警告を標準エラー出力に出して続ける | `--help`、`--version`、コマンドラインからの出力を含むすべての起動で、`main()` のできるだけ早くに出せる。`rcsc::check_library_version()` と警告の文は Qt の窓を要らない |
| S3 | ダイアログは、窓を出す起動で、`win.show()` と `win.init()` の後に、`QTimer::singleShot( 0, ... )` で、主窓を親にした警告のメッセージボックス (`QMessageBox::warning()`) として出す。`--help`、`--version` とコマンドラインからの出力では出さない | D1 で続けるため、主窓の上に出すのが自然である。`--help` と `--version` は窓を出さずに終わる。端末から `--help` を見るだけでダイアログが出るのを避ける |
| S4 | 警告の文を作る関数と、ダイアログを出す関数を、新しいクラスの静的関数にする (ファイルは `src/qt/` に置く。名前は §3.3)。版の比べは `rcsc::check_library_version()` をそのまま呼ぶ | `main.cpp` の関数はテストから呼べない (§2.3)。`soccerwindow2_gui` に入れれば、Qt Test で文とダイアログを確かめられる。ヘッダの大域関数より、クラスの静的関数を使う |
| S5 | 警告の文は英語で、読み込んだ版、ビルドに使った版、正しく動かないかもしれないこと、対処 (`LD_LIBRARY_PATH` からほかの librcsc のディレクトリを外す、または読み込んだ librcsc で soccerwindow2 をビルドし直す) を書く。標準エラー出力では、頭に `soccerwindow2: warning: ` を付ける | ほかの誤りの文 (`soccerwindow2: <誤り>`) と同じ形にする。原因は多くの場合 `LD_LIBRARY_PATH` である (§2.4) |
| S6 | `--version` は、`soccerwindow2 Version <VERSION>` の次の行に `librcsc Version <rcsc::version()>` を出す。ビルドに使った版と違うときは、その行の後に ` (soccerwindow2 is built with librcsc <RCSC_VERSION_STRING>)` を付ける | 不具合の報告に `--version` の出力だけが貼られても、版の違いがわかる |
| S7 | 実行時の版の違いは、`rcsc::version()` だけを定義した小さい共有ライブラリを `LD_PRELOAD` で読ませて作り、`ctest` で確かめる (smoke test。§4.1.1) | 動的リンカは、`LD_PRELOAD` のライブラリの定義を librcsc より先に使う。別の版の librcsc を CI で作らずに、版の違う状態を作れる |
| S8 | S7 の smoke test のスクリプトは、偽のライブラリを引数で受け、受けないときは `LD_PRELOAD` の確かめを飛ばして `--version` の出力だけを確かめる。偽のライブラリは CMake でだけ作り、Autotools の `make check` では `--version` の出力だけを確かめる。Linux 以外では `LD_PRELOAD` の確かめを飛ばす | Autotools のビルドは共有ライブラリを作る仕組みを持たない (§2.5)。`LD_PRELOAD` は Linux の動的リンカの仕組みである。CI はすべて Ubuntu |
| S9 | 別の版の本物の librcsc での確かめは、コミットの前に手元で行う。前の版 (20261227.01、librcsc の `55d8094`) を scratchpad に入れ、`LD_LIBRARY_PATH` で読ませる。動的リンカがシンボルの不足で止めるときは、その結果を記録し、`a29e97a` の `VERSION.txt` の版だけを変えたもので確かめる | https://github.com/helios-base/soccerwindow2/issues/144 の作業の 3 つ目。`BIND_NOW` のため、シンボルが足りなければ `main()` の前に止まる (§2.4) |
| S10 | 計画 Issue を、追従 Issue https://github.com/helios-base/soccerwindow2/issues/144 のサブ Issue にする。https://github.com/helios-base/soccerwindow2/issues/144 は、この計画の取り込みの後、ユーザの確認を受けて閉じる。Phase は 1 つなので、サブ Issue は作らず、計画 Issue が Phase 1 の Issue を兼ねる | https://github.com/helios-base/soccerwindow2/issues/144 から、この計画までをたどれる (SW2-05 の S6 と同じ)。CLAUDE.md の「Phase が 1 つの計画」 |

### 3.3 Phase の初めに決めること

- S4 のクラスとファイルの名前。案: `LibrcscVersionCheck` (`src/qt/librcsc_version_check.h`・`.cpp`)、`LibrcscVersionWarning` (`src/qt/librcsc_version_warning.h`・`.cpp`)。静的関数は `create_warning( loaded_version, built_version )` と `show_warning( parent, warning )` とする。

## 4. 設計

### 4.1 Phase 1: 読み込んだ librcsc の版を確かめる

#### 4.1.1 設計

- 要求する librcsc の版 (S1): `CMakeLists.txt` の `LIBRCSC_REQUIRED_VERSION` を `20261229.01` に、`configure.ac` の `#if` を `RCSC_VERSION_NUMBER < 2026122901` に、その前後の文とコメントを 20261229.01 と `rcsc::check_library_version()` に直す。
- 新しいクラス (S4。名前は §3.3。`Q_OBJECT` は要らない):
  - `create_warning( loaded_version, built_version )`: S5 の警告の文 (`QString`) を返す。
  - `show_warning( parent, warning )`: `QMessageBox::warning()` で、題を「librcsc Version」として文を出す。
  - `src/qt/CMakeLists.txt` の `soccerwindow2_gui` と、`src/qt/Makefile.am` の `soccerwindow2_SOURCES` に足す。
- `src/qt/main.cpp` (S2、S3):
  - 見出しの直後に `rcsc::check_library_version()` を呼ぶ。false なら、`create_warning( rcsc::version(), RCSC_VERSION_STRING )` の文を、頭に `soccerwindow2: warning: ` を付けて標準エラー出力に出し、文を覚えて続ける。
  - 窓を出す起動では、`win.init()` の後、覚えた文があれば、`QTimer::singleShot( 0, &win, ... )` で `show_warning( &win, ... )` を呼ぶ。
- `src/model/options.cpp` (S6): `--version` で、`librcsc Version <rcsc::version()>` の行を足し、`rcsc::check_library_version()` が false なら、ビルドに使った版を後ろに付ける。
- テスト:
  - Qt Test (`test/test_<名前>.cpp`。名前は §3.3 のファイルに合わせる): `create_warning()` の文に、2 つの版と `LD_LIBRARY_PATH` が入ること。`show_warning()` が、親の上に警告のメッセージボックスを出し、その文が `create_warning()` の文であること (`ModalCloser` で閉じて記録する)。テストのプログラムでは、`rcsc::check_library_version()` が真であること (同じ librcsc でビルドして動かすため)。
  - 偽のライブラリ `test/fake_librcsc_version.cpp` (S7): `rcsc/version.h` を読み、`rcsc::version()` だけを、ありえない版 (`19700101.01`) を返すように定義する。CMake で `MODULE` のライブラリとして作る。
  - smoke test `test/smoke_librcsc_version.sh` (S7、S8)。`HOME` などを一時ディレクトリにして動かす (既存の smoke test と同じ)。
    - 偽のライブラリなし: `--version` の標準出力に `librcsc Version YYYYMMDD.NN` の行があり、標準エラー出力に警告がない。
    - 偽のライブラリを `LD_PRELOAD` で読ませて: `--version` の標準エラー出力に、`19700101.01` を含む警告がある。標準出力に `librcsc Version 19700101.01 (soccerwindow2 is built with librcsc ...)` がある。終了の状態は、偽のライブラリなしと同じ (1)。
    - 偽のライブラリを `LD_PRELOAD` で読ませて: コマンドラインからの出力 (`test/data/head_v5.rcg` の画像) が、警告を出したうえで終了の状態 0 で画像を書く (D1、続けること)。
    - CMake では偽のライブラリのパスを渡し (`test/CMakeLists.txt`)、Autotools では `Makefile.am` の `TESTS` に足して、偽のライブラリなしで動かす (S8)。
- 文書:
  - `docs/build.md`: 20261229.01 への版の変更 (S1)。RPATH の節に、`LD_LIBRARY_PATH` が RUNPATH より先に探されることと、読み込んだ librcsc の版が違えば soccerwindow2 が起動のときに警告すること (D1、D2) を書く。
  - `RELEASE_NOTES.md`: 版の違いの警告、`--version` の librcsc の版、librcsc 20261229.01 以降が要ること (日付を付ける)。
  - `docs/todo.md`: §2.6 の 4 つの項目を消す (計画の作成のコミット)。§8 の項目を足す。
- コミットの前に、手元で次を確かめる。
  - librcsc の `develop` (`a29e97a`) を `git archive` で scratchpad に取り出し、一時の prefix にインストールして、soccerwindow2 を CMake (Qt5・Qt6) と Autotools でビルドする。警告が 0 件で、`ctest` と `make check` が通る。
  - 足した smoke test が、変更の前の soccerwindow2 では失敗する (警告と `librcsc Version` の行がない)。
  - 本物の別の版の librcsc で、警告が出て続けること (S9)。窓を出す起動のダイアログを、offscreen で画像にして確かめる。

## 5. Phase

| # | 作業 | 完了条件 |
|---|---|---|
| 1 | 読み込んだ librcsc の版を起動のときに確かめ、違えば警告して続ける。`--version` に librcsc の版を出す。要求する librcsc の版を 20261229.01 に上げる (§4.1) | 版が違うとき、標準エラー出力に警告が出て、窓を出す起動ではダイアログも出て、soccerwindow2 が続けて動く。`--version` に librcsc の版が出る。CMake と `configure` が 20261229.01 より古い librcsc で止まる。CMake (Qt5・Qt6) と Autotools で警告が 0 件で、`ctest` (足したテストを含む)、`make check`、CI が通る |

## 6. テスト

- 既存のテスト: `ctest` (CMake の Qt5 と Qt6)、`make check`、`make distcheck`、CMake の `distcheck`。CI は今の構成 (Ubuntu 24.04・26.04、Qt5・Qt6、CMake・Autotools の 8 つの job) のまま。librcsc は `develop` (20261229.01) をビルドして使う。
- 足すテスト: Qt Test (警告の文とダイアログ)、smoke test `soccerwindow2_librcsc_version` (`--version` の出力、`LD_PRELOAD` での警告と続行)。§4.1.1 を参照。
- 手元の確かめ (`.tmp/` のスクリプト。ビルドは scratchpad で行う): ビルドとテスト、変更の前の soccerwindow2 での smoke test の失敗、本物の別の版の librcsc での警告、ダイアログの画像 (§4.1.1)。
- soccerwindow2 を動かすテストは、`HOME` を一時ディレクトリにして、`QT_QPA_PLATFORM=offscreen` で動かす (既存のテストと同じ)。

## 7. 変更するファイル (見込み)

- ビルド: `CMakeLists.txt`、`configure.ac`、`src/qt/CMakeLists.txt`、`src/qt/Makefile.am`、`Makefile.am`、`test/CMakeLists.txt`
- ソース: `src/qt/main.cpp`、`src/model/options.cpp`、新しいクラスのファイル (§3.3)
- テスト: Qt Test のファイル (§3.3)、`test/fake_librcsc_version.cpp`、`test/smoke_librcsc_version.sh`
- 文書: `docs/build.md`、`RELEASE_NOTES.md`、`docs/todo.md`

## 8. 対象外

- 警告に、読み込んだ librcsc のファイルの場所を出すこと。`dladdr()` で `rcsc::version()` を含むファイルの名前がわかるが、OS ごとの違いと `configure` の確かめが要るため、この計画では扱わない。`docs/todo.md` に記録する。

## 9. 記録

### 2026-12-29: 計画を作成した

- 依頼: Issue https://github.com/helios-base/soccerwindow2/issues/144 に対応する。blocked by の https://github.com/helios-base/librcsc/issues/167 が閉じていることを確かめた (§2.1)。
- librcsc の `rcsc::check_library_version()` と文書 (§2.1)、soccerwindow2 の版の確かめ (§2.2)、`main()` と `--version` (§2.3)、読み込まれる librcsc と `BIND_NOW` (§2.4)、テストの仕組み (§2.5) を調べた。
- 版が違うときの動き、ダイアログ、`--version` を、ユーザに尋ねて決めた (D1〜D3)。
- `docs/todo.md` を見直した。この計画で対応する項目はない。チェックを入れた 4 つの項目を、対応した計画の計画 Issue が閉じているため消す (§2.6)。§8 の項目を足す。
- 計画の確認で、ユーザが、計画書の方針 (S1〜S10) と `docs/todo.md` の見直し (§2.6、§8) を案のとおりにした。§3.3 のクラスの名前は、Phase 1 の初めに決める。

この後: ブランチ `feature/librcsc-version-check` の作成の後に、計画書と `docs/todo.md` をコミットする。計画の確定時に、計画 ID を振り、計画 Issue (https://github.com/helios-base/soccerwindow2/issues/144 のサブ Issue。S10) の案を示す。Phase 1 は、ユーザの確認を受けてから始める。

### 2026-12-29: 計画を確定した

- 計画 ID を SW2-07 にした (このリポジトリの計画 Issue は SW2-01〜SW2-06 だった)。
- ユーザが GitHub で `feature/librcsc-version-check` を `develop` の `2b7332a` から作った。
- 計画 Issue https://github.com/helios-base/soccerwindow2/issues/145 (ラベル `plan`) を、追従 Issue https://github.com/helios-base/soccerwindow2/issues/144 のサブ Issue として作った (S10)。Phase は 1 つなので、サブ Issue は作らず、計画 Issue が Phase 1 の Issue を兼ねる。冒頭の表と「Phase と Issue」の表に書いた。

この後: Phase 1 を、ユーザの確認を受けてから始める。初めに §3.3 のクラスの名前を決める。
