# フォーメーションの版の履歴とメモ 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-11-30 |
| 最終更新日 | 2026-11-30 |
| 対象 | `develop` (`eca502b`)。librcsc は `develop` の `8684789` 以降 (この計画では librcsc を変えない) |
| ブランチ | `feature/formation-history`。`develop` の `eca502b` から、ユーザが GitHub で作った |
| 計画 ID | SW2-03 |
| 計画 Issue | https://github.com/helios-base/soccerwindow2/issues/114 |
| 関連 | `docs/plan/2026-11-28-01_formation-editor-undo.md` (Undo の写しと比べ方を使う。その §8 の「履歴の一覧の表示」「履歴をファイルに残すこと」は Undo の手の履歴のことで、この計画では扱わない)。`docs/formation-editor.md`、`docs/formation-editor.en.md` |

## Phase と Issue

| Phase | 内容 | 実装の記録 | Issue |
|---|---|---|---|
| 1 | 内容の正規形、変更の要約、版の置き場 (§4.1。D1、D2、S1〜S6、S13、S21) | 4.1.2 (2026-11-30) | https://github.com/helios-base/soccerwindow2/issues/115 |
| 2 | 保存のときの版の記録、メモのダイアログ、保存のときのまとめ、外部の版、自動のバックアップの廃止 (§4.2。D3〜D6、D8〜D10、S7〜S12、S20、S22、S23、S25〜S27) | — | https://github.com/helios-base/soccerwindow2/issues/116 |
| 3 | 履歴の一覧: 変更ごとの一覧、詳細、メモの修正、追記、まとめ直し、削除、書き出し (§4.3。D7、D9、S14、S17、S18、S28、S29) | — | https://github.com/helios-base/soccerwindow2/issues/117 |
| 4 | 見比べ、版に戻す、既存のバックアップの取り込み (§4.4。D7、S15、S16、S19) | — | https://github.com/helios-base/soccerwindow2/issues/118 |
| 5 | 操作マニュアル (日本語と英語、スクリーンショット) (§4.5。S24) | — | https://github.com/helios-base/soccerwindow2/issues/119 |

## 1. 目的と方針

- FormationEditor で編集したフォーメーション (`.conf`) は、チームのソースコードと同じリポジトリに置かれることがほとんどである。そのため、フォーメーションだけを別のブランチで管理できず、試しの修正のたびにコミットしてプッシュするのも現実的でない。結果として、修正の意図や効果を紐付けて残す手段がなく、過去の修正をたどるのも難しい。
- Git とは独立した、フォーメーションのファイルごとの版の履歴を、soccerwindow2 に入れる (D1)。
  - 修正へのメモ: 保存のたびに意図を書く (D4、D5)。試合で試した後に、効果などを日時つきで追記する。メモは後から直せる。
  - 版の履歴の管理と一覧: 保存のたびに版を自動で記録する (D3)。エディタの中の一覧で、変更の要約、メモ、見比べ、版に戻す、削除、書き出しをする (D7)。
  - 同じ意図の編集の中で繰り返した保存は、版を残したまま、1 つの「変更」にまとめる (D8〜D10)。一覧は変更ごとに出し、後からまとめ直せる。
- 履歴は、`.conf` の隣の隠しディレクトリ `.formation-history/` に置く (D1)。ある程度まとまったところで履歴ごと Git に入れられるよう、Git で扱いやすい形にする。版ごとにファイルを分け、索引のファイルは置かず、テキストで書き、複数人で重ならない ID を使う (S1〜S4)。
- 今の自動のバックアップ (`<file>_<日時>`) は、履歴で置き換える (D6)。今までのバックアップは、履歴に取り込める (D7)。
- librcsc もフォーメーションのファイルの形式も変えない。メモはファイルに埋め込まない (2.2)。

## 2. 現状 (`develop` の `eca502b`)

### 2.1 保存と自動のバックアップ

- `FormationEditData::saveConfAs()` (`src/model/formation_edit_data.cpp`) は、次の順に動く。
  1. 自動のバックアップがオンなら、上書きする前のファイルを `<file>_<読み込んだ version>` に写す (その名前のファイルがなければ)。
  2. `version` に、今の時刻 (`YYYYmmdd-HHMMSS`、地方時) を書く。
  3. `std::ofstream` で上書きする (一時ファイルと名前の変更は使わない)。
  4. 自動のバックアップがオンなら、書いたファイルを `<file>_<保存の時刻>` に写す。
  5. 保存した内容の写し (`M_saved_state`) を更新する。
- 自動のバックアップ (`Options::M_fedit_auto_backup`) について:
  - 常にオンで、UI もコマンドラインの引数もない (`docs/todo.md` に記録済み)。
  - 写しは `.conf` と同じディレクトリに溜まり、消されない。実際には、保存 1 回で 1 つ増える。
  - 同じ秒に 2 回保存すると、写しに失敗する。
  - Save As で新しいファイルに保存すると、「Failed to backup」を出す。
- 窓の `saveConf()` は、モデルの保存が失敗すると、黙って `saveConfAs()` (Save As のダイアログ) に進む。
- `saveChanges()` は、"Data is changed. Save?" で Yes を選ぶと `saveConf()` を呼ぶ。これを使うのは、閉じる、終わる、開く、New、Clear All の前の確認である。
- Save (Ctrl+S) は、内容が変わっていなくても保存する。そのたびに `version` が変わる。

### 2.2 ファイルの形式と librcsc

- librcsc の `Formation::print()` が書くのは JSON だけである (`version`、`method`、`role`、`data`)。座標は小数 2 桁で書き、文字列はエスケープしない。
- JSON のパーサ (Boost の property_tree) は、知らないキーを無視する (rc2022 以降のどの版でも)。そのため、メモをファイルの中に足しても、エージェントは読める。ただし、次の理由で、ファイルには埋め込まない。
  - librcsc で読んで保存するたびに捨てられる (`Formation` に置き場がない)。
  - エージェントが起動のたびに読むファイルに、履歴が溜まる。
- `FormationParser::parse()` が受け取るのは、ファイルのパスだけである (ストリームから読む関数は protected)。履歴の版は `.conf` のファイルとして置くので、そのまま読める。

### 2.3 背景のフォーメーション

- `FormationEditData::openBackgroundConf( path )` が、別の `.conf` を背景として読み、`FormationEditorPainter` が描く (View > Background Data)。版の `.conf` のパスを渡せば、見比べに使える。
- 読むのに失敗すると、今の背景を捨てる (パースの結果をそのまま代入するため)。背景を消す関数はない。
- New、Open、Clear All では `FormationEditData` を作り直すので、背景も消える。

### 2.4 Undo の写しと比べ方

- `FormationEditState` (`src/model/formation_edit_history.h`) は、学習データ、ロールの名前・種類・対、フィールドの 1 組、番号を持つ。メソッドの名前と `version` は持たない。
- `hasSameContents()` は、データとロールを、ファイルの精度 (`FormationData::round_xy()`) で比べる (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S22)。データの `index_` は比べない。
- 次の 3 つは、版に戻す 1 手に使える。
  - `FormationEditData::makeState()` (private)
  - `FormationEditData::restoreState()` (private)
  - 記録の `RecordScope` (`formation_edit_data.cpp` の中だけのクラス)
- `FormationEditHistory` は、手の一覧を外に見せない。

### 2.5 窓、設定、テスト

- `FormationEditorWindow` は `QMainWindow` (`Qt::Dialog`) である。
  - 中央に、入力のパネルとデータの一覧を横に並べる。メニューは File、Edit、View。
  - ドックは、プロジェクトのどこにも使っていない。UI の文言は英語だけである。
- 設定は、`QSettings( ~/.soccerwindow2 )` のグループ `FormationEditor` に置く。
- model のライブラリは Qt を使わない。JSON のライブラリも使っていない (`QJsonDocument` は QtCore にある)。
- テスト:
  - `formation_edit_history` (モデル) と `formation_editor_window` (窓) は、ソースの中の `test/data/formation_undo.conf` を開く。
  - 窓のテストの `ModalCloser` は、知らないダイアログを拒む。
  - `capture_formation_editor` が、マニュアルのスクリーンショットを撮る。
  - Autotools では Qt のテストをビルドせず、配布物に入れるだけである。
- HELIOS-Base の CMake は、`formations-dt` などのディレクトリを、まるごとビルドのディレクトリに写す (`file(COPY formations-dt ...)`)。

## 3. 決定事項

### 3.1 ユーザの決定

| # | 内容 | 決めた日 |
|---|---|---|
| D1 | Git とは独立した仕組みとして、soccerwindow2 に入れる。履歴は `.conf` の隣の隠しディレクトリに置く。履歴は、ある程度まとまったところで Git に入れることもある。ユーザのデータの場所 (`~/.local/share`) に置く案と比べて選んだ | 2026-11-30 (計画の作成の前) |
| D2 | 履歴の置き場を、ほかの場所にも指定できるようにすることは、後で対応する (`docs/todo.md`)。置き場を引数で受け取る作りにしておく。作業の見積もり (コード 150〜250 行、全体の 1〜2 割) を示した後に選んだ | 2026-11-30 (計画の作成の前) |
| D3 | 版は、保存のたびに自動で記録する (内容が変わったとき)。外から変わった内容 (Git の操作、手での編集) も「外部」の版として記録し、失わない (Claude の案のとおり)。記録する時機の細部は S7、S8 | 2026-11-30 (計画の作成の前) |
| D4 | 保存のたびに、メモを求めるダイアログを出す。メモは後から直せる | 2026-11-30 (計画の作成の前) |
| D5 | メモが空でも保存できる。ダイアログの Cancel で、保存そのものをやめる (Claude の案のとおり) | 2026-11-30 (計画の作成の前) |
| D6 | 今の自動のバックアップ (`<file>_<日時>`) は、履歴で置き換える (Claude の案のとおり) | 2026-11-30 (計画の作成の前) |
| D7 | 一覧から使える機能は次のすべて: 一覧の表示、メモの修正、日時つきの追記、変更の要約、背景での見比べ、版に戻す (Undo できる 1 手)、既存のバックアップの取り込み、版の削除と書き出し | 2026-11-30 (計画の作成の前) |
| D8 | 同じ意図の編集の中で繰り返した保存は、保存ごとの版を残したまま、1 つの「変更」にまとめる。メモは変更ごとに 1 つとして見せ、一覧は変更ごとに 1 行にし、開くと途中の保存が見える。前の版を上書きして 1 つの版にする案 (途中の状態が残らない) と比べて選んだ (Claude の案のとおり)。表し方は S25、S26 | 2026-11-30 (計画書を確かめたとき) |
| D9 | まとめるかどうかは、保存のときのメモのダイアログで選べ、後から一覧でもまとめ直せる (まとめる、解く) (Claude の案のとおり)。細部は S27、S29 | 2026-11-30 (計画書を確かめたとき) |
| D10 | 保存のときの既定は、同じ窓で、開き直さずに続けて保存したときはまとめる。それ以外は新しい変更にする。後からまとめ直せるようにする (D9) | 2026-11-30 (計画書を確かめたとき) |

### 3.2 設計上の判断 (Claude)

計画の確定のときに、ユーザが確かめる。

| # | 内容 | 理由 |
|---|---|---|
| S1 | 置き場は `<.conf のディレクトリ>/.formation-history/<.conf のファイル名>/` (例: `formations-dt/.formation-history/normal-formation.conf/`)。1 つの版は、2 つのファイルの組にする: 保存したファイルをバイトのまま写した `<ID>.conf` と、メタデータの `<ID>.json`。全体の索引のファイルは置かず、一覧はディレクトリを走査して作る。置き場の根は引数で受け取る (D2) | 履歴を Git に入れたとき (D1)、版ごとのファイルなら、複数人の履歴を合わせても衝突しない。索引のファイルは必ず衝突する。`.conf` のままなら、Git での差分も読め、背景と書き出しにそのまま使える (2.2、2.3) |
| S2 | 版の ID は、UTC の秒までの時刻と、8 桁の乱数の 16 進にする (`20261130T033456Z-3f9a2c7e`)。画面には地方時で出す。内容のハッシュは ID にしない | 名前の順が時刻の順になる。複数人の履歴を合わせても重ならない。`:` を含まない。同じ内容を 2 回記録することがある (A→B→A、版に戻してから保存) ので、内容から ID を作らない |
| S3 | メタデータ (`format: 1`) の項目は、`id`、`kind` (`save`、`external`、`imported`)、`created` (UTC、ミリ秒まで)、`author`、`file` (ファイル名だけ)、`conf_version` (ファイルの `version`)、`method`、`contents_hash`、`parent`、`memo`、`memo_updated`、`summary` (S13 の変更の要約の写しと、比べた版)、`continues` (S25)。`restored_from` (S15)、`origin` (S10)、`source` (S19) は、必要なときだけ書く。<br>浮動小数点数は書かない。キーは決まった順 (`QJsonObject` の順) に書く。新しい `format` の知らないキーは、書き直すときに残す | 絶対パスを書かないので、リポジトリの置き場が変わっても、人に見せても困らない。Qt5 と Qt6 で同じバイトになる。`conf_version` で、コミットした `.conf` の `version` と版を照らし合わせられる |
| S4 | 後からの追記 (ノート) は、1 つずつ別のファイル `<版の ID>.note-<ノートの ID>.json` にする。項目は `id`、`revision`、`author`、`created`、`updated`、`text`。保存のときのメモ (意図) は、版のメタデータに持つ。メモもノートも後から直せ、ノートは消せる | 複数人が同じ版に追記しても、Git で衝突しない。衝突するのは、同じメモを同時に直したときだけになる |
| S5 | 内容が同じかどうかは、内容の正規形のテキストの SHA-256 で決める (`c1:<16 進>`)。<br>正規形のテキスト: メソッドの名前、ロール、データ。`version` と `index_` は含めない。座標はファイルの精度 (0.01) で書き、`-0.00` は `0.00` にする。<br>正規形は model (Qt を使わない) で作り、ハッシュは Qt (`QCryptographicHash`) で取る。読めないファイルのハッシュは、バイトの SHA-256 (`raw:<16 進>`) にする | 保存のたびに `version` が変わるので、バイトでは比べられない。基準を `hasSameContents()` (2.4) と同じにし、それにメソッドを加える。一覧を作るときと開くときに、版の `.conf` を読み直さずに比べられる (読むたびに DT の学習が走る) |
| S6 | 書き込みには `QSaveFile` を使い、`.conf` を先に、`.json` を後に書く (`.json` が版の完成の印になる)。消すときは逆の順にする。<br>次のものは、一覧の下に「読めないファイル」として数を出し、ほかの版は使えるようにする: 読めない JSON、ID とファイル名の食い違い、片方だけのファイル、版のないノート。知らないファイルは無視する | 途中で落ちても、半端な版が一覧に出ない。Git のマージの誤りなどで一部が壊れても、残りを使える |
| S7 | 開いたときは、その `.conf` の履歴のディレクトリがあるかで分ける。<br>(1) ディレクトリがあり、開いた内容と同じハッシュの版がある: その版 (同じものが複数あれば最も新しい版) を「基の版」にする。<br>(2) ディレクトリがあり、同じハッシュの版がない: 開いた内容を `external` の版として記録し (親は最も新しい版)、基の版にする。記録したことはステータスバーで知らせる。<br>(3) ディレクトリがない: 何も書かない (最初の保存でディレクトリを作る。S8) | 見るだけでは、チームのリポジトリにディレクトリを作らない。テストとスクリーンショットの撮るプログラムは、ソースの中の `.conf` を開く。外からの変更は、最初の保存のときに記録するので失わない (D3)。Git で古い版に戻した (checkout) ときは、記録済みの版が基の版になり、版は増えない |
| S8 | 保存のとき、版の親は「上書きされるディスクの上の内容」とする。<br>(1) ファイルがない (新規、Save As で新しいファイル): 親はない。<br>(2) ディスクの内容が、基の版か記録済みの版と同じ: その版を親にする。<br>(3) ディスクの内容が知らないもの (外から変わった。履歴がまだないファイルの最初の保存も含む): 書く前に、ディスクの内容を `external` の版として記録し (親は基の版か最も新しい版)、それを親にする。<br>新しい内容が親と同じなら、版を作らない (S9) | ディスクの上で 1 本の流れになり、変更の要約が「その保存でファイルの何が変わったか」を表す。外からの変更を上書きしても失わない (D3) |
| S9 | 内容の変わらない保存 (`version` だけが変わる保存) では、メモのダイアログを出さず、版も作らない。ファイルは今までどおり書く。変更がないので版を作らなかったことを、ステータスバーで知らせる | 癖で Save を押すたびにダイアログが出るのを防ぐ。開いたときはハッシュで比べるので、`version` が違っても基の版が見つかる |
| S10 | Save As で別のファイルに保存すると、新しいファイルの履歴は、新しいディレクトリで始まる。<br>最初の版には `origin` を書く (元のファイルへの、新しい履歴のディレクトリからの相対パスと、元の基の版の ID)。元の履歴は写さない。<br>変更の要約は、元のファイルを開いたとき (か保存したとき) の内容と比べる | 写すと同じ版が 2 か所にでき、別々に変わって紛らわしい。たどれれば足りる |
| S11 | 保存の流れは窓に置く。`FormationEditorWindow::saveConfTo()` (新規) を作り、`saveConf()` と `saveConfAs()` から呼ぶ。<br>(1) 記録の計画 (S8) と変更の要約を作る。<br>(2) 記録するなら、メモのダイアログを出す。Cancel なら保存をやめて false を返す。<br>(3) 外部の版を記録する。失敗したら、記録しないまま保存するかを尋ねる。<br>(4) モデルで保存する。<br>(5) 書いたファイルを読み戻し、そのバイトで版を記録する。<br>(6) 基の版と一覧を更新する。<br>版の記録に失敗しても、保存は成功とし、警告を出す | 窓は開くたびに `FormationEditData` を作り直すので、履歴の状態 (基の版) は窓が持つ。保存した内容を失わないことを優先する。`saveChanges()` からも同じ流れになり、メモの Cancel で、閉じる・終わる・開くもやめる (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S16 と同じ考え) |
| S12 | メモのダイアログ (`FormationMemoDialog`、新規) に置くもの: ファイル名、外から変わったときの注意の行、変更の要約 (読むだけ)、前の変更の続きとしてまとめるかのチェックと、まとめるときの変更のそれまでのメモ (読むだけ) (S27)、メモの入力欄 (複数行)、Save と Cancel のボタン。部品に `objectName` を付ける。文言は英語にする | UI は英語だけである (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S20)。テストで部品を取れるようにする |
| S13 | 変更の要約は、model の純粋な関数で作る。<br>データ: ボールの位置 (ファイルの精度) で、前後のデータを対応づける。数えるもの: 追加、削除、選手の位置の変更、並べ替え (最長増加部分列で、動かした最小の数を求める)、ボールだけの移動 (選手が同じで、ボールの位置だけが違う、追加と削除の組)。<br>ロール: 番号ごとに、名前、種類、左右、対の変化を出す。メソッドの変化も出す。<br>要約は短い英語のテキストにし (例: `Data 32 -> 34: +3, -1, 5 changed, 2 moved. Roles: #7 name OffensiveHalf -> SideHalf`)、版のメタデータに写しを持つ | 窓なしでテストできる。一覧を作るときに、版の `.conf` を読まずに出せる。librcsc は、既存のデータから 0.5 m 未満のボールの位置を拒むので、ボールの位置で対応づけられる |
| S14 | 履歴の一覧は、エディタの窓の右に置く `QDockWidget` (切り離せる) にし、最初は隠す。View > Revision History で切り替え、表示の状態を `~/.soccerwindow2` に保存する。<br>一覧は、変更 (S25) ごとの行を新しい順に並べ、開くと変更の中の版の行が見える木の形にする (S28)。版の行の列: 時刻 (地方時)、種類、Version (`conf_version`)、書き手、変更の要約、メモの 1 行目。基の版と、それを含む変更の行は太字にする。<br>一覧の下に、詳細 (ID、親、`origin` など、変更の要約の全体、メモの編集と保存、ノートの一覧と追加・編集・削除) と、操作のボタン (Compare、Restore、Export...、Delete、Merge with Previous、Split Here、Import Backups...、Refresh) を置く | エディタはすでに `QMainWindow` なので、ドックをそのまま置ける。隠しておけば、今の窓の大きさと配置が変わらない (一覧の列の幅のテストとスクリーンショットがそのまま使える) |
| S15 | 版に戻す (Restore) は、`FormationEditData::restoreContents()` (新規) で、記録する 1 手 "Restore Revision" にする (`RecordScope` と `restoreState()` を使う)。<br>フィールドのボールは今の位置のままにし、番号は選んでいない状態にする。メソッドが違う版には戻さない。今と同じ内容なら、手を積まない。<br>ファイルは保存するまで変えない。戻した後の保存では、版に `restored_from` を書く | Undo で取り消せる (D7)。ファイルは、Save で保存したときに版になる |
| S16 | 見比べ (Compare) では、版の `.conf` を背景のフォーメーションとして読み、Background Data の表示をオンにする。もう一度押すと、背景を消す (`clearBackgroundConf()`、新規)。<br>`openBackgroundConf()` は、読むのに失敗したら、今の背景を残すように直す | 既存の背景の表示 (2.3) で、今の配置と重ねて見比べられる |
| S17 | 削除では、確かめてから、その版のファイル (`.json`、ノート、`.conf`) だけを消す。変更の行で消すと、その変更のすべての版を消す (確かめるときに版の数を出す)。<br>子の版の `parent` は書き換えない (詳細では、親を「消した版」と出す)。基の版を消したら、基の版をなしにする | ほかの版のファイルを書き換えると、Git での差分と衝突が増える |
| S18 | 書き出し (Export...) では、版の `.conf` を、バイトのまま選んだ場所に写す | 記録したとおりのファイルが得られる |
| S19 | 既存のバックアップの取り込み (Import Backups...):<br>`.conf` と同じディレクトリにある `<ファイル名>_YYYYmmdd-HHMMSS` を、日時の順に読み、`imported` の版にする。`created` はその日時、`source` は写しのファイル名、親は時刻の順で前の版にする。<br>読めないファイルは、知らせて飛ばす。すでに取り込んだもの (`source` が同じ) と、時刻の順で前の版と同じ内容のものも飛ばす。元のファイルは消さない。<br>取り込める写しがあれば、一覧にそのことを出す (開くときには尋ねない) | 今までのバックアップを、日時とともに履歴に残せる (D7)。何度取り込んでも増えない |
| S20 | 自動のバックアップ (`Options::M_fedit_auto_backup` と、`saveConfAs()` の中の写し) は、保存のときの記録を入れる Phase 2 で消す | 履歴もバックアップもない Phase を作らない |
| S21 | クラスの置き場所:<br>内容の正規形と変更の要約: model の `src/model/formation_contents.{h,cpp}` (新規。Qt を使わない)。<br>版の置き場 (`FormationRevisionStore`) と、基の版と記録の計画 (`FormationRevisionTracker`): `src/qt/` の、QtCore だけを使うクラス (QObject にしない)。<br>ダイアログ (`FormationMemoDialog`) と一覧 (`FormationRevisionView`): `src/qt/` | model は Qt を使わない (2.5)。JSON、ハッシュ、原子的な書き込みは QtCore にある。`src/qt/` には、QtCore だけでテストしているクラス (`export_range` など) がすでにある |
| S22 | テストでダイアログに答える仕組み (`ModalCloser`) を、`test/modal_closer.h` (新規) に移す。`objectName` ごとに、答え方 (メモのダイアログ、ファイルのダイアログ) を決められるようにする。保存するテストは、`QTemporaryDir` に写した `.conf` で行う | 窓のテストが増えるため。ソースの中に履歴を作らない |
| S23 | 書き手 (`author`) は OS のログイン名 (`USER` か `USERNAME`) にし、なければ `unknown` にする。名前を設定する UI は後で入れる (`docs/todo.md`) | 複数人の履歴を合わせたときに、誰の版かが分かる。git の設定を読むために外のプログラムを呼ばない |
| S24 | マニュアルの例とスクリーンショットは、撮るプログラム (`test/capture_formation_editor.cpp`) で作る。`.conf` を一時ディレクトリに写し、版の置き場の API で例の版を足してから、ドックとメモのダイアログを撮る | `docs/plan/2026-11-28-01_formation-editor-undo.md` の D8 と同じく、UI が変わっても撮り直せる。ソースの中に履歴を作らない |
| S25 | 変更 (D8) は、版のメタデータの `continues` (真偽値。真なら「親の版と同じ変更に属する」) で表す。変更は、`continues` が真の版を親へたどってつないだものとし、`continues` が偽の版か、親が見つからない版 (親を消した、`origin` だけの版など) から始まる。同じ親から続く版が 2 つあるとき (版に戻してから続けたときなど) は、どちらも同じ変更に属し、時刻の順に並べる。変更の ID は持たず、まとめ方は一覧を作るときに計算する (純粋な関数) | まとめる・解くを、版のメタデータ 1 つの書き換えで行える (S29)。変更の ID を全部の版に書く形では、まとめ直すたびに多くのファイルが変わる。親が消えても、まとめ方が壊れない |
| S26 | メモは版ごとに持つ (S3 のまま)。変更のメモは、その変更の版のメモ (空でないもの) を時刻の順につないだものとして見せる。メモの修正は版ごとに行う | まとめても解いても、メモが失われず、元に戻せる。変更ごとに別のメモを持つ形では、まとめるときにメモをつなぎ、解くときに分けられない |
| S27 | 保存のときのまとめ (D9、D10): メモのダイアログに、前の変更の続きとしてまとめるかのチェックを置く。親 (S8) がないときは使えない。<br>既定は、親が、同じ窓での直前の保存で記録した版のとき (開き直し、外部の版の記録、版に戻すこと (S15)、Save As をはさんでいないとき) にまとめ、それ以外は新しい変更にする。<br>まとめるときは、変更のそれまでのメモを読むだけの欄に出し、入力欄はこの保存のメモにする。変更の要約は、この保存の分と、変更の全体 (変更の始まりの親から) の分を出す。まとめた版には `continues` を真にして記録する | 試行錯誤の保存で、毎回意図を書き直さずに済み、途中の状態は版として残る。外から変わった内容や、版に戻した後の保存は、別の意図であることが多い |
| S28 | 一覧の変更の行には、時刻 (最初と最後の保存)、保存の数、書き手、メモの 1 行目を出す。変更の全体の要約 (変更の始まりの親から最後の版まで) は、変更の行を選んだときに、2 つの版の `.conf` を読んで作る (メタデータに写しを持たない)。変更の行での Compare、Restore、Export... は、その変更の最後の版に対して行う | まとめ直すと変わるので、写しを持つと、ほかの版のファイルを書き換えることになる (S17 と同じ考え)。読むのは選んだときだけにする (S5) |
| S29 | 後からのまとめ直し (D9): 変更の行の Merge with Previous は、その変更の最初の版の `continues` を真にし、親の版の変更につなぐ (親がないときは使えない)。版の行の Split Here は、その版の `continues` を偽にし、その版から新しい変更にする (変更の最初の版では使えない)。どちらも、書き換えるのはその版のメタデータだけで、確かめずに行い、逆の操作で戻せる | 1 つのファイルの書き換えなので、Git の差分も小さい。戻せるので確かめは要らない |

### 3.3 Phase の初めに決めること

- Phase 3: 一覧の列の並びと、詳細の配置の細部 (実際の画面で確かめて決める)。変更 (D8) を表す英語の語 (例: "Change")。
- Phase 5: マニュアルの例に使うフォーメーションと版 (`docs/plan/2026-11-28-01_formation-editor-undo.md` の D9 と同じく、HELIOS-Base の `normal-formation.conf` を使うか)。

## 4. 設計

- soccerwindow2 に依存するリポジトリはなく、librcsc も変えないので、追従 Issue は作らない。
- 各 Phase の実装の記録 (`#### 4.N.2 実装 (YYYY-MM-DD)`) は、その Phase の実装と同じコミットで足す。

### 4.1 Phase 1: 内容の正規形、変更の要約、版の置き場

#### 4.1.1 設計

- `src/model/formation_contents.{h,cpp}` (新規):
  - `FormationContents`: メソッドの名前と `FormationEditState` (学習データとロール) を持つ。
  - `formation_contents_text( contents )`: 正規形のテキストを作る (S5)。
  - `read_formation_contents( path )`: `.conf` を `FormationParser::parse()` で読む。読めなければ空を返す。
  - `diff_formation_contents( before (なしでもよい)、after )` と `formation_diff_text()`: 変更の要約を作る (S13)。
  - 座標の比べ方は、`formation_edit_history.cpp` の `same_position()` と同じにする (共通の場所に移す)。
- `FormationEditData` に `contents()` (今の内容) と `savedContents()` (開いたとき、保存したときの内容) を足す。
- `src/qt/formation_revision_store.{h,cpp}` (新規。S1〜S6):
  - `FormationRevisionStore( 根 )` と `defaultRoot( .conf のパス )`
  - `list( 読めないファイル )`、`find()`、`confPath( id )`
  - `add()`、`updateMemo()`、`addNote()`、`updateNote()`、`removeNote()`、`remove()`、`exportConf()`
  - `makeId( 時刻、乱数 )` (純粋な関数) と `contentsHash()`
- ビルド: `src/model/CMakeLists.txt`、`src/model/Makefile.am`、`src/qt/CMakeLists.txt`、`src/qt/Makefile.am`、`test/CMakeLists.txt`、ルートの `Makefile.am` の `EXTRA_DIST`。
- 画面は変わらない。`RELEASE_NOTES.md` には、Phase 2 でまとめて書く。

#### 4.1.2 実装 (2026-11-30)

4.1.1 のとおり実装した。計画から決めたことも書く。

- 座標の比べ方: `formation_edit_history.cpp` の無名の名前空間にあった `same_position()` と `same_data()` を、`same_formation_position()` と `same_formation_data()` として `formation_edit_history.h` に出した (中身は変えていない)。
- `src/model/formation_contents.{h,cpp}` (新規):
  - `FormationContents` は、メソッドの名前 (`method_`) と `FormationEditState` (`state_`。フィールドの 1 組と番号は使わない) を持つ。`hasSameContents()` は、メソッドと `FormationEditState::hasSameContents()` を比べる。
  - 正規形のテキスト (S5): 1 行目が `formation-contents 1`、続いて `method`、11 行の `role 番号 "名前" 種類 左右 対`、`data-size 数`、データごとに `data ボールの x y 選手 1 の x y …` を書く。座標は、`rint( 値 / PRECISION )` の整数から小数 2 桁で書く。この整数は `FormationData::round_xy()` で丸めた値と 1 対 1 に対応し、符号つきのゼロを持たないので、`-0.00` は出ない。名前の `"`、`\`、制御文字はエスケープする。
  - `read_formation_contents()` は、`FormationParser::parse()` と `toData()` で読み、読めなければ空を返す (例外も捕まえる)。
  - 変更の要約 (S13): データの対応づけは、ボールの位置を正規形と同じ整数の組にして行う。並べ替えの数は、対応したデータの前の番号を後の順に並べた列の、最長増加部分列 (狭義) の長さを引いて求める。ボールだけの移動は、対応しなかった前のデータと後のデータのうち、選手がすべて同じものの組を前から順に取る。テキストは、メソッド、データ (数が変わらなければ `Data 5: …`)、ロールの順に `. ` でつなぐ。変化がなければ `No changes`、前がなければ `First revision: N data` にする。
- `FormationEditData` に `contents()` (形がなければ空) と `savedContents()` (開いていないか、新規で保存していなければ空) を足した。メソッドの名前は、エディタで変わらないので、今の形のものを使う。
- `src/qt/formation_revision_store.{h,cpp}` (新規。S1〜S6):
  - `FormationRevision` (メタデータ。S3 の項目と、知らないキーの `unknown`)、`FormationRevisionNote` (ノート。S4)、`FormationRevisionProblem` (使えないファイルの名前と理由。S6)。
  - `FormationRevisionStore` は根のディレクトリを受け取る (D2)。関数は 4.1.1 のとおり。`historyDirName()`、`exists()`、`metaPath()`、`notePath()`、`isValidId()`、`newId()`、`rawHash()` も足した。版を足すまでディレクトリを作らない (一覧、`find()`、`notes()` は作らない)。
  - ID は `yyyyMMddTHHmmssZ-` と 8 桁の小文字の 16 進。`add()` と `addNote()` は、ID が空なら時刻と乱数 (`QRandomGenerator`) で作り、使われていれば 5 回まで作り直す。ID が与えられていれば、形を確かめ、使われていれば誤りにする。
  - JSON は `QJsonDocument::toJson( Indented )` で書く (キーは名前の順)。時刻は UTC でミリ秒までの ISO 8601。省ける項目 (`memo_updated`、`restored_from`、`origin`、`source`、ノートの `updated`) は、空なら書かない。
  - 計画から決めたこと: 書き直すときは、知らないキーに加えて、この版より新しい `format` も残す (新しいプログラムが書いたメタデータを、古い `format` にしない。S3)。
  - `list()` は、ファイル名の形で版、`.conf`、ノートを分け、S6 の使えないファイル (読めない JSON、`id` がファイル名と違う、片方だけのファイル、版のないノート) を理由とともに返す。並びは記録の時刻、同じ時刻なら ID の順。`find()` は、使えない版には空を返す。
  - `remove()` は、メタデータ、ノート、`.conf` の順に消す。`exportConf()` は `QSaveFile` で書く (あるファイルは置き換える)。
  - `continues` の書き換え (S29) は Phase 3 で足す。
- テストのビルド: `test/CMakeLists.txt` に 2 つのテストを足した。ルートの `Makefile.am` の `EXTRA_DIST` にテストのソースを足した。`docs/build.md` のテストの一覧に、2 つのテストを書いた。
- テスト:
  - `formation_contents` (新規、11 の試験): 読み込み (読めないファイルは空)、`version` と `index` の違いを無視する正規形とその形、符号つきのゼロ、正規形と `hasSameContents()` の一致 (精度より小さい違い、次の値に丸まる違い、グリッドへの吸着の下の桁、ボール、順、ロールの名前・種類・左右・対、メソッド)、変更の要約 (同じ内容、最初の版、追加、削除、選手の変更、並べ替え (1 つと逆順)、ボールだけの移動、ボールと選手の移動、すべての組み合わせ、ロール、対の入れ替え、メソッド、テキスト)、`FormationEditData` の `contents()` と `savedContents()`。
  - `formation_revision_store` (新規、13 の試験): ID の形と、同じ秒の 1000 個の ID が重ならないこと、`defaultRoot()`、ハッシュ、足して一覧に出る (すべての項目、順、省ける項目は書かない、足すまでディレクトリを作らない)、JSON のバイト列 (版とノート、日本語のメモ)、メモの修正で知らないキーと新しい `format` が残る、ノートの追加・修正・削除 (別のファイル)、削除はその版のファイルだけを消し、子の `parent` を書き換えない、使えないファイル (5 種類) と知らないファイルの無視、明示した ID の重なり、2 つの置き場のファイルを合わせた一覧、書き出し (バイトのまま)、一時ファイルが残らない。
- 確かめたこと (2026-11-30):
  - CMake の Qt 6.4.2 と Qt 5.15.13 のビルド (scratchpad に一から作った。librcsc は `~/.local` の `8684789` 以降) で、警告なしにビルドでき、`ctest` のテスト 24 個 (新しい 2 つを含む。`monitor_client_live` は飛ばす) がすべて通った。JSON のバイト列の試験が Qt5 と Qt6 の両方で通り、同じバイト列になることを確かめた。
  - 一時ディレクトリを ext4 に置いても (`TMPDIR`。CI と同じ。手元の `/tmp` は tmpfs)、新しい 2 つのテストが通った。
  - 実装の要点を外すとテストが失敗することを確かめた: 座標を丸めた値の `%.2f` で書く (`textWithoutSignOfZero`)、ボールだけの移動の組を取らない (`diffData`)、新しい `format` を残さない (`memoKeepsUnknownKeys`)。
  - Autotools (Qt 6) で、作業ツリーの写しを `./bootstrap`、`./configure` からビルドでき (コンパイルの警告なし)、`make check` の 4 つと `make distcheck` が通った。配布物に、新しいソース 4 つとテスト 2 つが入る。

### 4.2 Phase 2: 保存のときの版の記録とメモ

#### 4.2.1 設計

- `src/qt/formation_revision_tracker.{h,cpp}` (新規) が受け持つもの:
  - 基の版
  - 開いたときの判定 (S7)
  - 保存の計画 (`planSave()`。S8〜S10)。まとめられるかと、まとめるかの既定 (S27)
  - 記録 (`recordExternal()`、`recordSave()`)
- `src/qt/formation_memo_dialog.{h,cpp}` (新規。S12、S27)。
- `FormationEditorWindow`:
  - `saveConfTo()` を足す (S11)。
  - 開いたとき、New、Clear All で、基の版を更新する。
  - ステータスバーの文言を足す。
- 自動のバックアップを消す (S20):
  - `FormationEditData::saveConfAs()` から写しを消し、`M_saved_datetime` をやめる。
  - `Options` から `M_fedit_auto_backup` を消す。
  - テストの `setFeditAutoBackup( false )` を消す。
- `test/modal_closer.h` (S22)。
- 文書:
  - `RELEASE_NOTES.md` に書くこと: 版の記録、メモのダイアログ、バックアップの廃止、`.formation-history/` を Git に入れるか `.gitignore` に足すか、HELIOS-Base の CMake の写しに含まれること。
  - マニュアルの自動のバックアップの記述を、最小限直す (詳しくは Phase 5)。
  - `docs/todo.md` の自動のバックアップの項目に、この計画を書き添える。

### 4.3 Phase 3: 履歴の一覧

#### 4.3.1 設計

- `src/qt/formation_revision_view.{h,cpp}` (新規。S14) に置くもの:
  - 変更ごとの一覧 (木の形。S28) と詳細
  - 変更の全体の要約 (選んだときに作る。S28)
  - Merge with Previous と Split Here (S29)
  - メモの編集と保存
  - ノートの追加・編集・削除
  - Delete (S17)、Export... (S18)、Refresh
  - 読めないファイルの数
- 版の置き場: 変更へのまとめ方を計算する純粋な関数 (S25) と、`continues` の書き換え (S29)。
- `FormationEditorWindow`:
  - ドックと View の項目を足し、表示の状態を保存する。
  - 保存、開く、New、Clear All の後に、一覧を更新する。
- テストのための `objectName`。
- `RELEASE_NOTES.md`。

### 4.4 Phase 4: 見比べ、版に戻す、既存のバックアップの取り込み

#### 4.4.1 設計

- `FormationEditData`: `restoreContents()` を足す (S15)。`clearBackgroundConf()` を足し、`openBackgroundConf()` を直す (S16)。
- 一覧:
  - Compare (S16)
  - Restore (S15)。フィールドのドラッグ中と、一覧の値の編集中は使えない (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S11)。
  - Import Backups... (S19)
- 窓: 見比べの状態を、開く、New、Clear All で戻す。
- `FormationRevisionTracker::importBackups()` と、写しを探す純粋な関数。
- `RELEASE_NOTES.md`。

### 4.5 Phase 5: 操作マニュアル

#### 4.5.1 設計

- `docs/formation-editor.md` と `docs/formation-editor.en.md`:
  - 「版の履歴とメモ」の章を足す。書くこと: 置き場、保存とメモ、一覧、追記、見比べ、版に戻す、削除と書き出し、取り込み、Git に入れるとき (`.gitignore` の例、ビルドのときの写し)、困ったとき。
  - 「ファイル」の章の、自動のバックアップの記述を直す。
  - 目次とキーの一覧を直す。
- スクリーンショット (S24): `docs/images/formation-editor-history.png` と `docs/images/formation-editor-memo.png`。
- `README.md` (必要なら)、ルートの `Makefile.am` の `EXTRA_DIST`、`RELEASE_NOTES.md`。

## 5. Phase

どの Phase も、CMake (Qt5 と Qt6) と Autotools でビルドでき、CI が通る。

| # | 作業 | 完了条件 |
|---|---|---|
| 1 | 内容の正規形、変更の要約、版の置き場 | `formation_contents` と `formation_revision_store` のテストが、CMake の Qt5 と Qt6 で通る。Autotools でもビルドできる。画面は変わらない |
| 2 | 保存のときの版の記録、メモのダイアログ、保存のときのまとめ、外部の版、Save As の `origin`、自動のバックアップの廃止 | 記録のテストが通る。ユーザが、編集、保存 (続けた保存のまとめを含む)、外での変更をして、`.formation-history/` の版とメモのファイルを確かめる |
| 3 | 履歴の一覧のドック (変更ごとの一覧、まとめ直し) | 一覧のテストが通る。ユーザが画面で、変更ごとの一覧、詳細、メモの修正、追記、まとめ直し、削除、書き出しを確かめる |
| 4 | 見比べ、版に戻す、既存のバックアップの取り込み | テストが通る。ユーザが、実際のフォーメーションと手元の `<file>_<日時>` の写しで確かめる |
| 5 | マニュアル (日本語と英語、スクリーンショット) | 書いた操作と画面の文言が、実際のアプリと一致する。ユーザが読んで確かめる |

## 6. テスト

- 新しいテストは `soccerwindow2_add_qt_test( NAME )` で足す。手元では `./cmake-helper.sh test qt6` か、ビルドのディレクトリで `ctest -R formation --output-on-failure` で動かせる。
- HOME と XDG_CONFIG_HOME は、一時ディレクトリにする (`set_test_environment()`)。
- 保存するテストは、`QTemporaryDir` に写した `.conf` で行い、ソースの中に `.formation-history/` を作らない (S22)。

| テスト | Phase | 内容 |
|---|---|---|
| `formation_contents` (新規) | 1 | 正規形のテキストは `version` と `index_` を含まない。`-0.00` は `0.00` になる。テキストが同じになるのは、`hasSameContents()` が真でメソッドも同じときだけ (グリッドへの吸着の下の桁の違いを含む)。`.conf` の読み込み (読めないファイルは空)。<br>変更の要約: 同じ内容は空、データの追加・削除・選手の変更、並べ替え、ボールだけの移動、ロールの名前・種類・左右・対 (対の入れ替えを含む)、メソッド、最初の版、テキストの形 |
| `formation_revision_store` (新規) | 1 | ID の形と、多数の ID が重ならないこと。`defaultRoot`。足して一覧に出る (時刻の順)。JSON のバイトが決まっている (日本語のメモを含む)。メモの修正で知らないキーが残る。ノートの追加・修正・削除 (別のファイル)。削除はその版のファイルだけを消す。読めないファイル (壊れた JSON、片方だけのファイル、版のないノート) は数えられ、ほかの版は一覧に出る。明示した ID の重なりは拒む。別々に作った 2 つの置き場のファイルを合わせると、両方の版が一覧に出る。書き出しはバイトのまま写す。一時ファイルが残らない。`continues` の読み書き |
| `formation_revision_store` に足す | 3 | 変更へのまとめ方 (S25): `continues` のつながり、親を消した版から始まる、同じ親から続く 2 つの版、`origin` だけの版。Merge with Previous と Split Here (S29) は、その版のメタデータだけを書き換え、逆の操作で元に戻る |
| `formation_revision_tracker` (新規) | 2、4 | 履歴のないファイルを開いても何も書かない。履歴のあるファイルを開くと、同じ内容の版が基の版になる (古い版でも)。知らない内容なら `external` を記録する。保存の計画: ファイルがない、基の版と同じ、`version` だけが変わる (記録しない)、外から変わった (`external` の後に保存。親は `external`)、読めないファイル (`raw:` のハッシュ)、Save As の `origin`、記録の後の基の版。まとめの既定 (S27): 同じ窓での続けた保存はまとめる、開き直し・外部の版・版に戻すこと・Save As の後はまとめない、親がないときは使えない。<br>Phase 4: 取り込み (日時の順、重なりと再取り込みを飛ばす、読めないファイルを知らせる、親と `source`、元のファイルを変えない) |
| `formation_revision_window` (新規) | 2、3、4 | Phase 2: Save でメモのダイアログが出て、メモが版に残る。続けて保存すると、まとめるのチェックが入り、それまでのメモが出て、版が `continues` で記録される。チェックを外すと新しい変更になる。版のバイトがファイルと同じ。メモの Cancel では、ファイルが変わらず、変更ありのまま。閉じるときの Yes とメモの OK で閉じ、Cancel では閉じない。変更のない保存ではダイアログが出ない。外から変えたときに注意の行が出る。履歴のディレクトリに書けないときも保存は成功し、警告が出る。Save As。`<file>_<日時>` を作らない。<br>Phase 3: ドックは最初は隠れていて、View で切り替わる。変更の行の数と順、開くと版の行、基の版。変更の行を選ぶと、変更の全体の要約とつないだメモが出る。Merge with Previous と Split Here で行が変わり、逆の操作で戻る。変更の行の Delete で、その変更の版がすべて消える。選ぶと詳細が出る。メモの保存、ノートの追加。Delete で No なら残り、Yes なら消える。保存の後に一覧が更新される。<br>Phase 4: Compare で背景が付き、もう一度で消える。Restore でデータが変わり、Undo で戻る |
| `formation_edit_history` (既存) | 4 | 版に戻すのは 1 手 "Restore Revision" で、Undo で前と同じ状態に戻る。メソッドの違い、対の誤りでは何も変えない。同じ内容では手を積まない。`clearBackgroundConf()`。背景の読み込みに失敗しても、前の背景が残る |

手で確かめること:
- HELIOS-Base の実際のフォーメーションで、編集、保存、メモ、追記、見比べ、版に戻す、削除、書き出しを、Qt5 と Qt6 で行う。
- Git で `.conf` を古い版に戻してから開いたときと、外で書き換えてから保存したときの動き。
- 手元の `<file>_<日時>` の写しの取り込み。

## 7. 変更するファイル (見込み)

| ファイル | 内容 |
|---|---|
| `src/model/formation_contents.{h,cpp}` (新規) | 内容の正規形、`.conf` の読み込み、変更の要約 |
| `src/model/formation_edit_data.{h,cpp}` | `contents()`、`savedContents()`、`restoreContents()`、`clearBackgroundConf()`、背景の読み込みの修正、自動のバックアップの削除 |
| `src/model/formation_edit_history.{h,cpp}` | `same_position()` を共通の場所へ |
| `src/model/options.{h,cpp}` | `M_fedit_auto_backup` の削除 |
| `src/qt/formation_revision_store.{h,cpp}` (新規) | 版の置き場 |
| `src/qt/formation_revision_tracker.{h,cpp}` (新規) | 基の版、記録の計画、取り込み |
| `src/qt/formation_memo_dialog.{h,cpp}` (新規) | メモのダイアログ |
| `src/qt/formation_revision_view.{h,cpp}` (新規) | 履歴の一覧 |
| `src/qt/formation_editor_window.{h,cpp}` | 保存の流れ、ドック、View の項目、見比べ、版に戻す |
| `src/model/CMakeLists.txt`、`src/model/Makefile.am`、`src/qt/CMakeLists.txt`、`src/qt/Makefile.am`、`Makefile.am` | ビルドと配布物 |
| `test/CMakeLists.txt`、`test/modal_closer.h` (新規)、`test/test_formation_contents.cpp`、`test/test_formation_revision_store.cpp`、`test/test_formation_revision_tracker.cpp`、`test/test_formation_revision_window.cpp` (新規)、`test/test_formation_edit_history.cpp`、`test/test_formation_editor_window.cpp` | §6 |
| `test/capture_formation_editor.cpp` | 履歴のドックとメモのダイアログのスクリーンショット (Phase 5) |
| `docs/formation-editor.md`、`docs/formation-editor.en.md`、`docs/images/`、`README.md`、`docs/build.md`、`RELEASE_NOTES.md`、`docs/todo.md` | 文書 |

## 8. 対象外

次は扱わない。`docs/todo.md` に記録した。

- 履歴の置き場を、ほかの場所 (ユーザのデータの場所など) にも指定できるようにすること (D2)。
- `.conf` の名前の変更や移動 (`git mv`) の後に、履歴を付け替えること。
- ほかの人の履歴を取り込んだとき (`git pull`) などに、一覧を自動で更新すること (`QFileSystemWatcher`)。今回は Refresh で読み直す。
- 版どうしの詳しい差分の表示と、変わったデータのフィールドでの強調。
- `origin` をたどって、別のファイルの履歴に移ること。
- 版を消した後に、子の版の親を付け替えること。古い版の自動の整理 (保持の上限)。
- 書き手の名前を設定する UI (S23)。
- `.conf` の書き込みを原子的にすること (今は `std::ofstream` で上書きする)。
- メモのダイアログを出さない設定。
- メモのダイアログに、Undo の操作の名前を並べること (`FormationEditHistory` は手の一覧を見せない)。
- 版の検索と絞り込み。
- 学習データ (`.dat`) の履歴。
- 履歴をコマンドラインから扱う道具。
- 学習データの 1 組ごとのメモ。
- 試合の結果 (ゲームログ、得点など) を、構造のある形で版に紐付けること (今回はメモとノートの文で書く)。
- 複数の `.conf` をまとめた 1 つの変更 (1 つのメモで、複数のファイルの版を作ること)。

## 9. リスク

- HELIOS-Base の CMake は `formations-dt` などをまるごと写すので、`.formation-history/` もビルドのディレクトリに写る。動作には影響しないが、大きくなりうる。マニュアルと RELEASE_NOTES に、除く方法 (`.gitignore`、CMake の `PATTERN ... EXCLUDE`) を書く。
- `<file>_<日時>` のバックアップを作らなくなる (D6)。RELEASE_NOTES とマニュアルに書き、取り込み (S19) を案内する。
- 閉じるときに、"Save?" の後にメモのダイアログが出る。メモのダイアログの Cancel で、終わる操作もやめる (S11)。
- 複数の人の時計がずれていると、時刻の順が実際の順と違って見える。変更の要約は、時刻の順ではなく親との比較で作る (S8、S13)。
- 同じ版のメモを複数人が同時に直すと、Git で衝突する (S4)。マニュアルに書く。
- 詳細の表示、見比べ、版に戻す、取り込みでは、版の `.conf` を読むたびに DT の学習が走る。一覧を作るときは読まない (S5、S13)。
- テストがソースの中の `.conf` を開くので、開くだけで履歴を作ると、ソースの中に `.formation-history/` ができる。S7 と S22 で防ぐ。

## 10. 記録

### 2026-11-30: 計画の作成

- 次を調べ、設計を立てた (§2、§4)。
  - FormationEditor の保存、自動のバックアップ、背景のフォーメーション、Undo の写し、窓の構成、設定、テスト
  - librcsc のフォーメーションのファイルの形式 (知らないキーを無視すること、コメントを受け付けないこと、パスだけを受け取ること)
- 計画の作成の前に、ユーザが D1〜D7 を選んだ。
- 計画書を確かめたときに、ユーザが、同じ意図の編集の中で繰り返した保存を 1 つにまとめられるかを尋ねた。版を残してまとめる案と、前の版を上書きする案を示し、ユーザが D8〜D10 を選んだ。表し方を S25〜S29 にし、S3、S12、S14、S17、§4.2、§4.3、§5、§6 に反映した。
- 対象外にしたもの (§8) を `docs/todo.md` に記録した。
- この後: ユーザが計画書を確かめる。確かめられたら、計画 ID を振り、計画 Issue と Phase のサブ Issue の案を示す。

### 2026-11-30: 計画の確定と Issue

- ユーザが GitHub で、`develop` の `eca502b` から `feature/formation-history` を作った。
- ユーザが計画書を確かめた。計画 ID を SW2-03 にした。
- 計画 Issue https://github.com/helios-base/soccerwindow2/issues/114 (ラベル `plan`) と、Phase 1〜5 のサブ Issue https://github.com/helios-base/soccerwindow2/issues/115 〜 https://github.com/helios-base/soccerwindow2/issues/119 を、日本語で作った。
- 6 つとも常設の Project (helios-base の 9) に追加し、Status を Todo にした。冒頭の表と「Phase と Issue」の表に URL を書いた。
- ほかのリポジトリの作業はないので、追従 Issue と blocked by はない。
- この後: ユーザの確認を受けて Phase 1 を始める。

### 2026-11-30: Phase 1 の実装

- ユーザの確認を受けて Phase 1 を始めた (Phase 1 には §3.3 で決めることはない)。
- 4.1.2 のとおり実装した。計画から決めたこと: 座標の比べ方の関数の名前 (`same_formation_position()`、`same_formation_data()`)、正規形のテキストの形と座標の書き方、書き直すときに新しい `format` を残すこと、`docs/build.md` のテストの一覧に書くこと。
- 確かめたこと: CMake の Qt6 と Qt5 で `ctest` の 24 個が通った (`formation_contents` は 11 の試験、`formation_revision_store` は 13 の試験)。一時ディレクトリが ext4 でも通る。実装の要点を外すとテストが失敗する。Autotools の `make check` と `make distcheck` が通った (4.1.2)。
- この後: ユーザが変更を確かめる (§5 の完了条件。画面は変わらない)。コミットしてプッシュし、CI を見る。
