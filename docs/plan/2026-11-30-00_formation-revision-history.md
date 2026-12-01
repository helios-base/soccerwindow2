# フォーメーションの版の履歴とメモ 計画

| 項目 | 内容 |
|---|---|
| 作成日 | 2026-11-30 |
| 最終更新日 | 2026-12-01 |
| 対象 | `develop` (`eca502b`)。librcsc は `develop` の `8684789` 以降 (この計画では librcsc を変えない) |
| ブランチ | `feature/formation-history`。`develop` の `eca502b` から、ユーザが GitHub で作った |
| 計画 ID | SW2-03 |
| 計画 Issue | https://github.com/helios-base/soccerwindow2/issues/114 |
| 関連 | `docs/plan/2026-11-28-01_formation-editor-undo.md` (Undo の写しと比べ方を使う。その §8 の「履歴の一覧の表示」「履歴をファイルに残すこと」は Undo の手の履歴のことで、この計画では扱わない)。`docs/formation-editor.md`、`docs/formation-editor.en.md` |

## Phase と Issue

| Phase | 内容 | 実装の記録 | Issue |
|---|---|---|---|
| 1 | 内容の正規形、変更の要約、版の置き場 (§4.1。D1、D2、S1〜S6、S13、S21) | 4.1.2 (2026-11-30) | https://github.com/helios-base/soccerwindow2/issues/115 |
| 2 | 保存のときの版の記録、メモのダイアログ、保存のときのまとめ、外部の版、自動のバックアップの廃止 (§4.2。D3〜D6、D8〜D10、S7〜S12、S20、S22、S23、S25〜S27、D11〜D13) | 4.2.2 (2026-11-30) | https://github.com/helios-base/soccerwindow2/issues/116 |
| 3 | 履歴の一覧: 変更ごとの一覧、詳細、メモの修正、追記、まとめ直し、削除、書き出し (§4.3。D7、D9、D14〜D16、S14、S17、S18、S28〜S34) | 4.3.2 (2026-12-01) | https://github.com/helios-base/soccerwindow2/issues/117 |
| 4 | 見比べ、版に戻す、既存のバックアップの取り込み (§4.4。D7、D17〜D21、S15、S16、S19、S35〜S37) | 4.4.2 (2026-12-01) | https://github.com/helios-base/soccerwindow2/issues/118 |
| 5 | 操作マニュアル (日本語と英語、スクリーンショット) (§4.5。D22、D23、S24、S38) | 4.5.2 (2026-12-01) | https://github.com/helios-base/soccerwindow2/issues/119 |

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
| D11 | 版の情報 (`<ID>.json`) とノートの各項目の意味を、コードのコメントに書き、版の履歴のファイルの読み方をマニュアルに書く。マニュアルの節は Phase 2 で書き、ノートのファイルと、取り込みと版に戻すことの項目 (`imported`、`source`、`restored_from`) は、その機能を入れる Phase 3、4 で書き足す (マニュアルを実装に合わせるため。Claude の案) | 2026-12-01 (Phase 2 の確認のとき) |
| D12 | 版の情報とノートの JSON のキー `format` を `schema_version` にする。`format` だけでは、フォーメーションのファイルの形式や `.conf` の `version` と取り違えやすいため。`metadata_format` と比べ、`schema_version` を選んだ | 2026-12-01 (Phase 2 の確認のとき) |
| D13 | 版の情報とノートの JSON で、日時を記録する項目の名前に `_at` を付ける: `created` を `created_at`、`memo_updated` を `memo_updated_at`、ノートの `updated` を `updated_at`。日時の項目に `_at` を付ける書き方 (Ruby on Rails の項目、GitHub の REST API など) に合わせ、名前で日時と分かるようにする。構造体のメンバも合わせる。`conf_version` は、フォーメーションのファイルの `version` を写したものなので変えない | 2026-12-01 (Phase 2 の確認のとき) |
| D14 | 変更 (D8) を表す画面の英語の語は "Change" にする。Phase 2 のメモのダイアログの文言 ("Continue the change of the previous revision" など) と揃う。"Change Set"、"Edit Session" と比べて選んだ (Claude の案のとおり) | 2026-12-01 (Phase 3 の初め) |
| D15 | 履歴のドックは窓の右に置き、上に一覧、中に操作のボタン、下に詳細 (メモの編集とノート) を縦に並べる (S14 のとおり)。詳細をタブにする案、窓の下に横に並べる案と比べて選んだ (Claude の案のとおり) | 2026-12-01 (Phase 3 の初め) |
| D16 | 一覧の列は Time、Memo、Summary の 3 つにする。書き手、種類、Version は詳細に出す。S14 の 6 列の並びの案、メモを先にした 6 列の案と比べて選んだ (S14 の列を変えた) | 2026-12-01 (Phase 3 の初め) |
| D17 | 版の親を手で付け替える操作は入れない。消した版の内容を開くと外部の版として記録され、その親は残っている最も新しい版になり (S7)、Merge with Previous で前の変更にまとめられるため。§8 の「版を消した後に、子の版の親を付け替えること」は、後でも対応しない | 2026-12-01 (Phase 3 の確認のとき) |
| D18 | 背景のフォーメーションが何か (Compare で出した版か、File > Open background formation で開いたファイルか) を、エディタの窓のステータスバーの右端、タイトルバー、履歴の一覧に出す。ステータスバーとタイトルは "Background: revision 2026-11-28 10:45" か "Background: other.conf"、一覧は、見比べている版の行とその変更の行に、背景の三角形分割と同じ色の印を付ける。ステータスバーと一覧に出す案 (Claude の案) に、ユーザがタイトルバーを足した。ドックの中だけに出す案、フィールドの上に描く案と比べて選んだ | 2026-12-01 (Phase 4 の一覧と窓の確認のとき) |
| D19 | 背景のフォーメーションを消すメニュー項目 File > Close background formation を足す。Compare で出した版も、ファイルから開いた背景も消せる (Claude の案のとおり) | 2026-12-01 (Phase 4 の一覧と窓の確認のとき) |
| D20 | フィールドには、編集中のフォーメーション、背景のフォーメーション、比べる版の 3 層を描く。File > Open background formation と `--fedit-back` で開く背景は、同じプレイモードの攻守の組を確かめるために開くことが多いので、Compare で置き換えずに出し続ける。Compare は、背景とは別の層に版を出す (S16 を変えた)。D18 の表示も、背景と比べる版を分けて出す。手間を見積もり (300〜400 行)、別の計画にせず Phase 4 で対応することにした | 2026-12-01 (Phase 4 の一覧と窓の確認のとき) |
| D21 | 比べる版の選手は、色のほかに形でも背景の選手と区別できるよう、塗らずにオレンジの太い縁だけの丸で描く (背景の選手は塗った丸のまま)。重なっても下の背景の選手が見える。四角、ひし形、× 印の案と比べて選んだ (Claude の案のとおり) | 2026-12-01 (Phase 4 の 3 層の表示の確認のとき) |
| D22 | マニュアルの「版の履歴とメモ」の例には、今までの章と同じ HELIOS-Base の `normal-formation.conf` を使う (`docs/plan/2026-11-28-01_formation-editor-undo.md` の D9 と同じ)。3 層の画面だけ、背景に `setplay-opp-formation.conf` を開く。HELIOS-Base の `normal-formation.conf`、`offense-formation.conf`、`defense-formation.conf` は中身が同じで、背景にしても層が重なるため。例の履歴は、撮るプログラムが作る (S24)。`setplay-our-formation.conf` と `setplay-opp-formation.conf` の攻守の組を例にする案、背景を開かない案と比べて選んだ (Claude の案のとおり) | 2026-12-01 (Phase 5 の初め) |
| D23 | マニュアルの画像は、履歴のドック (`formation-editor-history.png`)、メモのダイアログ (`formation-editor-memo.png`)、3 層のフィールド (`formation-editor-compare.png`) の 3 つにする。取り込める写しの行は画像にしない | 2026-12-01 (Phase 5 の初め) |

### 3.2 設計上の判断 (Claude)

計画の確定のときに、ユーザが確かめる。

| # | 内容 | 理由 |
|---|---|---|
| S1 | 置き場は `<.conf のディレクトリ>/.formation-history/<.conf のファイル名>/` (例: `formations-dt/.formation-history/normal-formation.conf/`)。1 つの版は、2 つのファイルの組にする: 保存したファイルをバイトのまま写した `<ID>.conf` と、メタデータの `<ID>.json`。全体の索引のファイルは置かず、一覧はディレクトリを走査して作る。置き場の根は引数で受け取る (D2) | 履歴を Git に入れたとき (D1)、版ごとのファイルなら、複数人の履歴を合わせても衝突しない。索引のファイルは必ず衝突する。`.conf` のままなら、Git での差分も読め、背景と書き出しにそのまま使える (2.2、2.3) |
| S2 | 版の ID は、UTC の秒までの時刻と、8 桁の乱数の 16 進にする (`20261130T033456Z-3f9a2c7e`)。画面には地方時で出す。内容のハッシュは ID にしない | 名前の順が時刻の順になる。複数人の履歴を合わせても重ならない。`:` を含まない。同じ内容を 2 回記録することがある (A→B→A、版に戻してから保存) ので、内容から ID を作らない |
| S3 | メタデータ (`format: 1`) の項目は、`id`、`kind` (`save`、`external`、`imported`)、`created` (UTC、ミリ秒まで)、`author`、`file` (ファイル名だけ)、`conf_version` (ファイルの `version`)、`method`、`contents_hash`、`parent`、`memo`、`memo_updated`、`summary` (S13 の変更の要約の写しと、比べた版)、`continues` (S25)。`restored_from` (S15)、`origin` (S10)、`source` (S19) は、必要なときだけ書く。<br>浮動小数点数は書かない。キーは決まった順 (`QJsonObject` の順) に書く。新しい `format` の知らないキーは、書き直すときに残す。<br>2026-12-01 (Phase 2 の確認): キー `format` を `schema_version` にした (D12)。この JSON ファイル自体の書き方の版で、書き方を変えたときに番号を上げる。ノートも同じ。<br>2026-12-01 (Phase 2 の確認): 日時の項目に `_at` を付けた: `created` を `created_at`、`memo_updated` を `memo_updated_at` (D13) | 絶対パスを書かないので、リポジトリの置き場が変わっても、人に見せても困らない。Qt5 と Qt6 で同じバイトになる。`conf_version` で、コミットした `.conf` の `version` と版を照らし合わせられる |
| S4 | 後からの追記 (ノート) は、1 つずつ別のファイル `<版の ID>.note-<ノートの ID>.json` にする。項目は `id`、`revision`、`author`、`created`、`updated`、`text` (2026-12-01 に、日時の項目を `created_at`、`updated_at` にした。D13)。保存のときのメモ (意図) は、版のメタデータに持つ。メモもノートも後から直せ、ノートは消せる | 複数人が同じ版に追記しても、Git で衝突しない。衝突するのは、同じメモを同時に直したときだけになる |
| S5 | 内容が同じかどうかは、内容の正規形のテキストの SHA-256 で決める (`c1:<16 進>`)。<br>正規形のテキスト: メソッドの名前、ロール、データ。`version` と `index_` は含めない。座標はファイルの精度 (0.01) で書き、`-0.00` は `0.00` にする。<br>正規形は model (Qt を使わない) で作り、ハッシュは Qt (`QCryptographicHash`) で取る。読めないファイルのハッシュは、バイトの SHA-256 (`raw:<16 進>`) にする | 保存のたびに `version` が変わるので、バイトでは比べられない。基準を `hasSameContents()` (2.4) と同じにし、それにメソッドを加える。一覧を作るときと開くときに、版の `.conf` を読み直さずに比べられる (読むたびに DT の学習が走る) |
| S6 | 書き込みには `QSaveFile` を使い、`.conf` を先に、`.json` を後に書く (`.json` が版の完成の印になる)。消すときは逆の順にする。<br>次のものは、一覧の下に「読めないファイル」として数を出し、ほかの版は使えるようにする: 読めない JSON、ID とファイル名の食い違い、片方だけのファイル、版のないノート。知らないファイルは無視する。<br>2026-11-30 (Phase 2): 一覧は記録の時刻の順に並べ、同じ時刻の版は、親をたどった数 (祖先の数) の少ない順、次に ID の順に並べる (親が子より先に来る) | 途中で落ちても、半端な版が一覧に出ない。Git のマージの誤りなどで一部が壊れても、残りを使える。外部の版とその後の保存の版は、同じミリ秒に記録されることがあり、ID (乱数) の順では子が先に来ることがある |
| S7 | 開いたときは、その `.conf` の履歴のディレクトリがあるかで分ける。<br>(1) ディレクトリがあり、開いた内容と同じハッシュの版がある: その版 (同じものが複数あれば最も新しい版) を「基の版」にする。<br>(2) ディレクトリがあり、同じハッシュの版がない: 開いた内容を `external` の版として記録し (親は最も新しい版)、基の版にする。記録したことはステータスバーで知らせる。<br>(3) ディレクトリがない: 何も書かない (最初の保存でディレクトリを作る。S8) | 見るだけでは、チームのリポジトリにディレクトリを作らない。テストとスクリーンショットの撮るプログラムは、ソースの中の `.conf` を開く。外からの変更は、最初の保存のときに記録するので失わない (D3)。Git で古い版に戻した (checkout) ときは、記録済みの版が基の版になり、版は増えない |
| S8 | 保存のとき、版の親は「上書きされるディスクの上の内容」とする。<br>(1) ファイルがない (新規、Save As で新しいファイル): 親はない。<br>(2) ディスクの内容が、基の版か記録済みの版と同じ: その版を親にする。<br>(3) ディスクの内容が知らないもの (外から変わった。履歴がまだないファイルの最初の保存も含む): 書く前に、ディスクの内容を `external` の版として記録し (親は基の版か最も新しい版)、それを親にする。<br>新しい内容が親と同じなら、版を作らない (S9) | ディスクの上で 1 本の流れになり、変更の要約が「その保存でファイルの何が変わったか」を表す。外からの変更を上書きしても失わない (D3) |
| S9 | 内容の変わらない保存 (`version` だけが変わる保存) では、メモのダイアログを出さず、版も作らない。ファイルは今までどおり書く。変更がないので版を作らなかったことを、ステータスバーで知らせる | 癖で Save を押すたびにダイアログが出るのを防ぐ。開いたときはハッシュで比べるので、`version` が違っても基の版が見つかる |
| S10 | Save As で別のファイルに保存すると、新しいファイルの履歴は、新しいディレクトリで始まる。<br>最初の版には `origin` を書く (元のファイルへの、新しい履歴のディレクトリからの相対パスと、元の基の版の ID)。元の履歴は写さない。<br>変更の要約は、元のファイルを開いたとき (か保存したとき) の内容と比べる | 写すと同じ版が 2 か所にでき、別々に変わって紛らわしい。たどれれば足りる |
| S11 | 保存の流れは窓に置く。`FormationEditorWindow::saveConfTo()` (新規) を作り、`saveConf()` と `saveConfAs()` から呼ぶ。<br>(1) 記録の計画 (S8) と変更の要約を作る。<br>(2) 記録するなら、メモのダイアログを出す。Cancel なら保存をやめて false を返す。<br>(3) 外部の版を記録する。失敗したら、記録しないまま保存するかを尋ねる。<br>(4) モデルで保存する。<br>(5) 書いたファイルを読み戻し、そのバイトで版を記録する。<br>(6) 基の版と一覧を更新する。<br>版の記録に失敗しても、保存は成功とし、警告を出す | 窓は開くたびに `FormationEditData` を作り直すので、履歴の状態 (基の版) は窓が持つ。保存した内容を失わないことを優先する。`saveChanges()` からも同じ流れになり、メモの Cancel で、閉じる・終わる・開くもやめる (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S16 と同じ考え) |
| S12 | メモのダイアログ (`FormationMemoDialog`、新規) に置くもの: ファイル名、外から変わったときの注意の行、変更の要約 (読むだけ)、前の変更の続きとしてまとめるかのチェックと、まとめるときの変更のそれまでのメモ (読むだけ) (S27)、メモの入力欄 (複数行)、Save と Cancel のボタン。部品に `objectName` を付ける。文言は英語にする | UI は英語だけである (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S20)。テストで部品を取れるようにする |
| S13 | 変更の要約は、model の純粋な関数で作る。<br>データ: ボールの位置 (ファイルの精度) で、前後のデータを対応づける。数えるもの: 追加、削除、選手の位置の変更、並べ替え (最長増加部分列で、動かした最小の数を求める)、ボールだけの移動 (選手が同じで、ボールの位置だけが違う、追加と削除の組)。<br>ロール: 番号ごとに、名前、種類、左右、対の変化を出す。メソッドの変化も出す。<br>要約は短い英語のテキストにし (例: `Data 32 -> 34: +3, -1, 5 changed, 2 moved. Roles: #7 name OffensiveHalf -> SideHalf`)、版のメタデータに写しを持つ | 窓なしでテストできる。一覧を作るときに、版の `.conf` を読まずに出せる。librcsc は、既存のデータから 0.5 m 未満のボールの位置を拒むので、ボールの位置で対応づけられる |
| S14 | 履歴の一覧は、エディタの窓の右に置く `QDockWidget` (切り離せる) にし、最初は隠す。View > Revision History で切り替え、表示の状態を `~/.soccerwindow2` に保存する。<br>一覧は、変更 (S25) ごとの行を新しい順に並べ、開くと変更の中の版の行が見える木の形にする (S28)。版の行の列: 時刻 (地方時)、種類、Version (`conf_version`)、書き手、変更の要約、メモの 1 行目 (2026-12-01 に、D16 で Time、Memo、Summary の 3 つにした)。基の版と、それを含む変更の行は太字にする。<br>一覧の下に、詳細 (ID、親、`origin` など、変更の要約の全体、メモの編集と保存、ノートの一覧と追加・編集・削除) と、操作のボタン (Compare、Restore、Export...、Delete、Merge with Previous、Split Here、Import Backups...、Refresh) を置く | エディタはすでに `QMainWindow` なので、ドックをそのまま置ける。隠しておけば、今の窓の大きさと配置が変わらない (一覧の列の幅のテストとスクリーンショットがそのまま使える) |
| S15 | 版に戻す (Restore) は、`FormationEditData::restoreContents()` (新規) で、記録する 1 手 "Restore Revision" にする (`RecordScope` と `restoreState()` を使う)。<br>フィールドのボールは今の位置のままにし、番号は選んでいない状態にする。メソッドが違う版には戻さない。今と同じ内容なら、手を積まない。<br>ファイルは保存するまで変えない。戻した後の保存では、版に `restored_from` を書く | Undo で取り消せる (D7)。ファイルは、Save で保存したときに版になる |
| S16 | 見比べ (Compare) では、版の `.conf` を背景のフォーメーションとして読み、Background Data の表示をオンにする (2026-12-01 に D20 で変えた: 背景とは別の層に出し、Background Data は変えない)。もう一度押すと、背景を消す (`clearBackgroundConf()`、新規)。<br>`openBackgroundConf()` は、読むのに失敗したら、今の背景を残すように直す | 既存の背景の表示 (2.3) で、今の配置と重ねて見比べられる |
| S17 | 削除では、確かめてから、その版のファイル (`.json`、ノート、`.conf`) だけを消す。変更の行で消すと、その変更のすべての版を消す (確かめるときに版の数を出す)。<br>子の版の `parent` は書き換えない (詳細では、親を「消した版」と出す)。基の版を消したら、基の版をなしにする | ほかの版のファイルを書き換えると、Git での差分と衝突が増える |
| S18 | 書き出し (Export...) では、版の `.conf` を、バイトのまま選んだ場所に写す | 記録したとおりのファイルが得られる |
| S19 | 既存のバックアップの取り込み (Import Backups...):<br>`.conf` と同じディレクトリにある `<ファイル名>_YYYYmmdd-HHMMSS` を、日時の順に読み、`imported` の版にする。`created_at` はその日時、`source` は写しのファイル名、親は時刻の順で前の版にする。<br>読めないファイルは、知らせて飛ばす。すでに取り込んだもの (`source` が同じ) と、時刻の順で前の版と同じ内容のものも飛ばす。元のファイルは消さない。<br>取り込める写しがあれば、一覧にそのことを出す (開くときには尋ねない) | 今までのバックアップを、日時とともに履歴に残せる (D7)。何度取り込んでも増えない |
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
| S30 | 一覧の行 (D16 の 3 列): 変更の行は、Time に最初と最後の版の時刻 (同じ日なら後ろは時刻だけ)、Memo に変更のメモ (S26) の 1 行目、Summary に版の数 ("3 revisions") を出す。版が 1 つの変更は、開く行を作らず、版の行として出す。版の行は、メモが空で種類が `save` でなければ、Memo に種類を斜体で出す ("(external)")。一覧の時刻は分まで、詳細の時刻は秒まで。メモと要約の全体は、その列のツールチップに出す | 狭いドックで 3 列に収める。変更の全体の要約は 2 つの `.conf` を読んで作るので、一覧には出さず、選んだときに詳細に出す (S28) |
| S31 | ノート: 版の行ではその版のノートを、変更の行では変更のすべての版のノートを、時刻の順に出す。変更の行での Add Note... は、変更の最後の版に足す (S28 の Export と同じ)。Edit... と Remove は、選んだノートの版に対して行い、Remove は確かめてから消す。ノートの入力は複数行の入力のダイアログにする | 試合で試すのは、変更の最後の版の内容であることが多い。ノートの削除は戻せない |
| S32 | Export... の既定のファイル名は、元のファイルと同じディレクトリの `<名前>-<版の ID>.conf` にする | 今までのバックアップの名前 `<ファイル名>_<日時>` は取り込みの対象になる (S19) ので、それと重ならないようにする |
| S33 | 一覧で版を消したら、窓がトラッカーに知らせる (`FormationRevisionTracker::forgetRevisions()`)。基の版を消したら基の版をなしにし、窓の直前の保存の版を消したら、次の保存でまとめる既定を偽にする | S17。次の保存では、ディスクの内容を履歴から探し直し、なければ外部の版として記録する (S8) |
| S34 | ドックの最初の幅は、3 つの列が見える幅 (460 px) にする。表示するかは、設定 `show_revision_history` に保存する (窓が閉じた後に保存するので、`isVisible()` ではなく `isHidden()` で見る)。ドックの位置と大きさは保存しない。メモを編集している間に別の行を選ぶと、保存していない編集は捨てる (確かめない) | 窓の大きさは今も保存していないので、それに合わせる。メモの保存は明示のボタンで行う |
| S35 | 版に戻したとき (S15)、戻した版の ID を、Undo の写し (`FormationEditState::restored_from_`) と `FormationEditData` に持たせる。保存する内容の写しからトラッカーが読み、保存の版の `restored_from` に書き、まとめの既定を偽にする (S27)。保存に成功したら、`FormationEditData` から消す | 版に戻したことを Undo で取り消せば、写しとともに戻した版の ID も消え、Redo で戻る。窓やトラッカーが別に持つと、Undo と食い違う |
| S36 | 一覧の操作のボタンは、上の段に Compare (押したままの形)、Restore、Export... を、下の段に Merge with Previous、Split Here、Delete を置き、Refresh はファイル名の行に置く。Compare、Restore、Export... は、変更の行では変更の最後の版に対して行う (S28)。取り込める写しがあるときだけ、その数と Import Backups... の行を出す。数は `examine_backups()` で写しを読んで数えるので、ファイルが変わったとき、Refresh、取り込みの後にだけ数え直す (保存の後には数えない)。取り込みの後は、ファイルと同じ内容の版を、何も書かずに基の版として探し直す。見比べている版を消したら、背景も消す | 狭いドックに収め、よく使う操作を上に置く。写しは古いもので、保存では増えない。取り込んだ直後に、ファイルの内容の版が太字にならないと分かりにくい |
| S37 | 3 層 (D20): `FormationEditData` に、背景とは別に比べる版のフォーメーションと三角形分割を持たせる (`openComparedConf()`、`clearComparedConf()`。読めなければ今のものを残す)。描く順は、下から背景、比べる版、編集中のフォーメーション。比べる版はオレンジ (線は (255, 140, 0)、選手は薄いオレンジ、対の右の選手は濃いオレンジ、ボールを含む三角形はオリーブ) で描き、頂点の番号は描かない (選手の形は D21 で、塗らない縁だけの丸にした)。背景は View > Background Data で隠せ、比べる版は Compare で消す。Compare は Background Data を変えない。File > Close background formation は背景だけを消す。ステータスバーは背景と比べる版を別のラベルにし、タイトルは `[Background: other.conf, Compared: revision 2026-11-28 10:45]` の形にする。一覧の印は比べる版の色にする | 背景 (青) と編集中 (赤) のどちらとも区別でき、明るい配色と暗い配色のどちらでも同じに見える (フィールドは配色によらない)。比べる版の番号まで描くと、3 層で文字が重なりすぎる |
| S38 | 撮るプログラム (`capture_formation_editor FORMATION_CONF OUTPUT_DIR [BACKGROUND_CONF]`) は、今までの 4 つの画像を撮った後、フォーメーションを一時ディレクトリに写し、版の置き場の API で例の履歴を作ってから、写しを開いて 3 つの画像を撮る。例の履歴は、外部の版、DF のラインを下げる 3 回の保存の変更 (3 回目はメモが空) とそのノート、FW を前に出す保存の 5 つの版で、内容は写しの JSON を直して作る。書き手は `user`、時刻と `version` は決まった値にし、撮るときの時刻帯を UTC にする。メモとノートは英語にする。メモのダイアログは、データを消して 2 回保存し、2 回目 (前の変更の続き) を撮ってから Cancel する | 画像が、撮る人、撮る場所、撮る日によって変わらない。日本語版と英語版のマニュアルは同じ画像を使う。ctest の `formation_editor_capture` は、テストのフォーメーションで同じ手順を通す |

### 3.3 Phase の初めに決めること

- Phase 3: 一覧の列の並びと、詳細の配置の細部 (実際の画面で確かめて決める)。変更 (D8) を表す英語の語 (例: "Change")。2026-12-01 に、語と配置と列を D14〜D16 で決めた。細部は画面で確かめて決める。
- Phase 5: マニュアルの例に使うフォーメーションと版 (`docs/plan/2026-11-28-01_formation-editor-undo.md` の D9 と同じく、HELIOS-Base の `normal-formation.conf` を使うか)。2026-12-01 に、D22 と D23 で決めた。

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
  - 2026-12-01 (Phase 2 の確認): ヘッダのグローバル関数をやめ、構造体のメンバ関数と static 関数にした。static 関数の名前は snake_case にし、単純なアクセサ以外の関数の名前は動詞で始めた (4.1.2)。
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

- 座標の比べ方: `formation_edit_history.cpp` の無名の名前空間にあった `same_position()` と `same_data()` を、`FormationEditState` の static 関数 `is_same_position()` と `is_same_data()` にした (中身は変えていない)。
- `src/model/formation_contents.{h,cpp}` (新規):
  - `FormationContents` は、メソッドの名前 (`method_`) と `FormationEditState` (`state_`。フィールドの 1 組と番号は使わない) を持つ。`hasSameContents()` は、メソッドと `FormationEditState::hasSameContents()` を比べる。
  - 正規形のテキスト (S5。`FormationContents::makeCanonicalText()`): 1 行目が `formation-contents 1`、続いて `method`、11 行の `role 番号 "名前" 種類 左右 対`、`data-size 数`、データごとに `data ボールの x y 選手 1 の x y …` を書く。座標は、`rint( 値 / PRECISION )` の整数から小数 2 桁で書く。この整数は `FormationData::round_xy()` で丸めた値と 1 対 1 に対応し、符号つきのゼロを持たないので、`-0.00` は出ない。名前の `"`、`\`、制御文字はエスケープする。
  - `FormationContents::create_from_file()` (static) は、`FormationParser::parse()` と `toData()` で読み、読めなければ空を返す (例外も捕まえる)。
  - 変更の要約 (S13。`FormationContentsDiff::compare()` (static) と `makeText()`): データの対応づけは、ボールの位置を正規形と同じ整数の組にして行う。並べ替えの数は、対応したデータの前の番号を後の順に並べた列の、最長増加部分列 (狭義) の長さを引いて求める。ボールだけの移動は、対応しなかった前のデータと後のデータのうち、選手がすべて同じものの組を前から順に取る。テキストは、メソッド、データ (数が変わらなければ `Data 5: …`)、ロールの順に `. ` でつなぐ。変化がなければ `No changes`、前がなければ `First revision: N data` にする。
- 名前 (2026-12-01、Phase 2 の確認でユーザの指摘を受けて): Phase 1 では、ヘッダにグローバル関数として置いていたものを、構造体のメンバ関数と static 関数にした。また、static 関数の名前を snake_case にし、単純なアクセサ以外の関数の名前を動詞で始めた (bool を返す関数は `is` で始める)。この節は今の名前で書いた。旧 → 新: `formation_contents_text()` → `FormationContents::makeCanonicalText()`、`read_formation_contents()` → `FormationContents::create_from_file()`、`diff_formation_contents()` → `FormationContentsDiff::compare()`、`formation_diff_text()` → `FormationContentsDiff::makeText()`、`same_formation_position()` → `FormationEditState::is_same_position()`、`same_formation_data()` → `FormationEditState::is_same_data()`、`FormationRevisionStore` の `historyDirName()` → `history_dir_name()`、`defaultRoot()` → `make_default_root()`、`makeId()` → `make_id()`、`newId()` → `make_random_id()`、`isValidId()` → `is_valid_id()`、`contentsHash()` → `make_contents_hash()`、`rawHash()` → `make_raw_hash()`、`FormationRevisionTracker` の `currentAuthor()` → `get_current_author()`、`versionOf()` → `read_version()`、`FormationContentsDiff` の `empty()` → `isEmpty()`、`methodChanged()` → `isMethodChanged()`、`FormationMemoDialog::continuesChange()` → `isContinuingChange()`。
- `FormationEditData` に `contents()` (形がなければ空) と `savedContents()` (開いていないか、新規で保存していなければ空) を足した。メソッドの名前は、エディタで変わらないので、今の形のものを使う。
- `src/qt/formation_revision_store.{h,cpp}` (新規。S1〜S6):
  - `FormationRevision` (メタデータ。S3 の項目と、知らないキーの `unknown_`)、`FormationRevisionNote` (ノート。S4)、`FormationRevisionStore::Problem` (使えないファイルの名前と理由。S6。2026-12-01 に入れ子にした)。
  - `FormationRevisionStore` は根のディレクトリを受け取る (D2)。関数は 4.1.1 のとおり。`history_dir_name()`、`exists()`、`metaPath()`、`notePath()`、`is_valid_id()`、`make_random_id()`、`make_raw_hash()` も足した (static 関数は snake_case)。関数は `make_default_root()`、`make_id()`、`make_contents_hash()` などの名前にした。版を足すまでディレクトリを作らない (一覧、`find()`、`notes()` は作らない)。
  - ID は `yyyyMMddTHHmmssZ-` と 8 桁の小文字の 16 進。`add()` と `addNote()` は、ID が空なら時刻と乱数 (`QRandomGenerator`) で作り、使われていれば 5 回まで作り直す。ID が与えられていれば、形を確かめ、使われていれば誤りにする。
  - JSON は `QJsonDocument::toJson( Indented )` で書く (キーは名前の順)。時刻は UTC でミリ秒までの ISO 8601。省ける項目 (`memo_updated_at`、`restored_from`、`origin`、`source`、ノートの `updated_at`) は、空なら書かない (日時の項目の `_at` は 2026-12-01 に付けた。D13)。
  - 計画から決めたこと: 書き直すときは、知らないキーに加えて、この版より新しい `format` (2026-12-01 に `schema_version` にした。D12) も残す (新しいプログラムが書いたメタデータを、古い `format` にしない。S3)。
  - `list()` は、ファイル名の形で版、`.conf`、ノートを分け、S6 の使えないファイル (読めない JSON、`id` がファイル名と違う、片方だけのファイル、版のないノート) を理由とともに返す。並びは記録の時刻、同じ時刻なら ID の順。`find()` は、使えない版には空を返す。
  - `remove()` は、メタデータ、ノート、`.conf` の順に消す。`exportConf()` は `QSaveFile` で書く (あるファイルは置き換える)。
  - `continues` の書き換え (S29) は Phase 3 で足す。
- テストのビルド: `test/CMakeLists.txt` に 2 つのテストを足した。ルートの `Makefile.am` の `EXTRA_DIST` にテストのソースを足した。`docs/build.md` のテストの一覧に、2 つのテストを書いた。
- テスト:
  - `formation_contents` (新規、11 の試験): 読み込み (読めないファイルは空)、`version` と `index` の違いを無視する正規形とその形、符号つきのゼロ、正規形と `hasSameContents()` の一致 (精度より小さい違い、次の値に丸まる違い、グリッドへの吸着の下の桁、ボール、順、ロールの名前・種類・左右・対、メソッド)、変更の要約 (同じ内容、最初の版、追加、削除、選手の変更、並べ替え (1 つと逆順)、ボールだけの移動、ボールと選手の移動、すべての組み合わせ、ロール、対の入れ替え、メソッド、テキスト)、`FormationEditData` の `contents()` と `savedContents()`。
  - `formation_revision_store` (新規、13 の試験): ID の形と、同じ秒の ID が乱数で変わること (2026-12-01 に直した。下の記録)、`make_default_root()`、ハッシュ、足して一覧に出る (すべての項目、順、省ける項目は書かない、足すまでディレクトリを作らない)、JSON のバイト列 (版とノート、日本語のメモ)、メモの修正で知らないキーと新しい `format` が残る、ノートの追加・修正・削除 (別のファイル)、削除はその版のファイルだけを消し、子の `parent` を書き換えない、使えないファイル (5 種類) と知らないファイルの無視、明示した ID の重なり、2 つの置き場のファイルを合わせた一覧、書き出し (バイトのまま)、一時ファイルが残らない。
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
  - 保存で記録する版の決定 (`decideRevisions()`。S8〜S10)。まとめられるかと、まとめるかの既定 (S27)。名前は、Phase 2 の確認で `planSave()` から変えた (2026-12-01)
  - 記録 (`recordExternal()`、`recordSave()`)。2026-12-01 (Phase 2 の確認): 呼ぶ側が使うのは、保存の前と後の `recordBeforeSave()` と `recordAfterSave()` にした (4.2.2)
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

#### 4.2.2 実装 (2026-11-30)

4.2.1 のとおり実装した。計画から決めたことも書く。

- `src/qt/formation_revision_tracker.{h,cpp}` (新規。QtCore だけ):
  - `FormationRevisionTracker` は、開いたファイルの絶対パス、基の版とそのハッシュ、この窓が直前の保存で記録した版 (S27 の既定に使う) を持つ。
  - `open()` (S7): 履歴のディレクトリがなければ何も書かない。あれば、同じハッシュの最も新しい版を基の版にし、なければ開いた内容を `external` の版として記録する (親は最も新しい版)。結果は `FormationRevisionTracker::OpenResult` (記録したか、基の版、誤り) で返す。
  - `decideRevisions()` (S8〜S10、S27) は、上書きされるファイルと履歴を調べて記録する版を決め、決めたことをトラッカーの中 (private の `PendingSave`) に持ち、何も書かずに、メモのダイアログに出すものだけの `FormationRevisionTracker::SavePreview` を返す。ディスクの内容を、同じファイルなら基の版と、そうでなければ同じハッシュの最も新しい版と照らし合わせる。どちらでもなければ外部の版にする (親は、同じファイルなら基の版、ほかは最も新しい版)。新しい内容がディスクと同じなら記録しない (S9)。
  - 変更 (S25、S27): 親から `continues` をたどって変更の版を集め、メモ (空でないもの) と、変更の始まりの親からの変更の要約を作る。親が外部の版になるときは、その外部の版だけの変更として要約を作る。まとめの既定は、同じファイルで、親がこの窓の直前の保存の版のときだけ真にする。開き直し、外部の版の記録、Save As では偽になる。
  - Save As (S10): 元のファイルへの相対パスと元の基の版を `origin` にする。変更の要約は、元のファイルを開いたとき (か保存したとき) の内容と比べ、`summary` の `against` は空にする (比べた相手はほかの履歴にあるため)。
  - 呼ぶ側は、`decideRevisions()` の後、`SavePreview::needs_recording_` が真ならメモを尋ね、ファイルを書く前に `recordBeforeSave()`、書いた後に `recordAfterSave( メモ、まとめるか )` を、条件を見ずに呼ぶ。`decideRevisions()` を呼ばずに記録の関数を呼ぶと、誤りを返す (2026-12-01、ユーザの指摘を受けて、この形にした。下の「トラッカーの使い方」)。
    - `recordBeforeSave()`: 保存を記録し、ディスクの内容が履歴にないとき、それを外部の版として記録し (private の `recordExternal()`)、保存の版の親にする。それ以外は何もしない。
      - 外部の版を記録できず、"Save anyway?" で保存を続けたときは、保存の版に親がない。このとき、保存の版の要約を最初の版の形 ("First revision: N data") で作り直す。メモのダイアログの要約は、履歴にないディスクの内容と比べたものなので、そのままでは比べた版 (`summary_against`) が空なのに比べた要約が残るため (2026-12-01、コメントを書く中で気づき、ユーザが選んだ)。
    - `recordAfterSave()`: 決めた保存を終える。保存を記録するとき、書いたファイルを読み、メモとともに保存の版として記録して (private の `recordSave()`)、基の版と直前の保存の版にする。記録した版の ID は `baseId()`。失敗したら基の版をなしにする。記録しない保存 (S9) では、基の版をディスクの版にする (private の `setSavedWithoutRevision()`)。
  - 読めないファイル: ディスクの内容がフォーメーションとして読めなければ、バイト列のハッシュ (`raw:`) で外部の版にし、要約は "Could not be read as a formation" にする。保存の版の要約は "The previous contents could not be read: N data" にする。
  - 書き手 (S23) は `get_current_author()` (`USER`、`USERNAME`、`unknown` の順)。`read_version()` は、JSON の `version` を読む (保存の版と外部の版の `conf_version`)。
- `src/qt/formation_memo_dialog.{h,cpp}` (新規。S12、S27): ファイル名、注意の行、この保存の変更の要約、まとめのチェック ("Continue the change of the previous revision")、まとめるときの変更の全体の要約とそれまでのメモ (空行でつなぐ。読むだけ)、メモの入力欄、Save と Cancel を置いた。メモの見出しは、まとめるかどうかで変える。注意の行は、外で変わったときに出し、計画から足して、履歴が始まるときには履歴のディレクトリの場所を出す (どこに記録されるかが分かるように)。
- `FormationEditorWindow`:
  - `saveConfTo()` (S11) は、保存した、取り消した (メモのダイアログの Cancel、外部の版を記録できないときの "Save anyway?" の No)、書けなかった、の 3 つを返す。`saveConf()` は書けなかったときに今までどおり Save As に進み、計画から決めたこととして、書いたメモを Save As のメモのダイアログに入れておく (`saveConfAsWithMemo()`)。
  - 版を記録できなかったとき (書いたファイルを読み戻せないときを含む) は、保存は成功とし、警告 ("Saved the formation, but could not record the revision in the history") を出す。
  - 開いたとき、New、Clear All で、トラッカーを更新する。ステータスバーに、外部の版を記録したこと、記録した版の ID、変更がなく版を作らなかったことを出す。
  - テストのための `objectName`: Save (`formation_editor_save`)、Save As (`formation_editor_save_as`)。
- 自動のバックアップを消した (S20): `saveConfAs()` の写し、`M_saved_datetime`、`Options` の `M_fedit_auto_backup`、テストの `setFeditAutoBackup( false )`。
- 版の置き場: 同じ時刻の版の並びを決めた (S6 に書き足した)。テストで、外部の版と保存の版が同じミリ秒に記録され、子が先に並ぶことがあると分かったため。
- 名前 (2026-12-01、ユーザの指摘): `planSave()` は、名前から働きが分かりにくいので、`decideRevisions()` にした (返す構造体は `FormationSaveDecision`、`savedWithoutRecord()` は `setSavedWithoutRevision()`)。「plan」は、計画と実行を分ける場面 (Terraform の plan と apply など) では使われるが、実行する関数と対にならないこの形では「保存を予定する」とも読める。`inspectSave()` と `prepareSave()` の案と比べて、ユーザが選んだ。
- コーディングスタイル (ユーザの指摘): 構造体のメンバ変数は、snake_case で末尾に `_` をつける。Phase 1 の `FormationRevision`、`FormationRevisionNote`、`FormationRevisionProblem` と、この Phase の `FormationOpenResult`、`FormationSavePlan` (後に `FormationSaveDecision`)、テストの中の構造体のメンバの名前を直した (例: `confVersion` を `conf_version_`)。テストの中のクラス `Editor` の public のメンバは、クラスのメンバと同じく `M_` をつけた。JSON のキーは変えていない。
- テスト:
  - `test/modal_closer.h` (新規。S22): `formation_editor_window` の `ModalCloser` を移し、`objectName` かクラスの名前ごとに答える関数を決められるようにし、メッセージボックスの文を記録するようにした。
  - `formation_revision_store` に 1 つの試験を足した (計 14): 同じ時刻の版の並び。
  - `formation_revision_tracker` (新規、12 の試験): 開くだけでは書かない、最初の保存 (外部の版と保存の版、バイト列、ハッシュ、`<file>_<日時>` を作らない)、変更のない保存、続けた保存のまとめ (既定、それまでのメモ、変更の全体の要約、開き直した後)、古い版に戻したファイルを開く、外で変わったファイルを開く、開いている間に外で変わったファイルの保存、読めないファイル、Save As、新規のフォーメーション、記録できないとき。窓と同じ順で保存する小さな仕組みをテストの中に置いた。
  - 2 つのテストは、`test/data/formation_undo.conf` を一時ディレクトリに写して保存する。distcheck では、展開したソースのファイルが読むだけになり、`QFile::copy()` は権限も写すので、写したファイルに保存できない。中身を読んで新しいファイルに書く形で写す (2026-12-01 に直した)。
  - `formation_revision_tracker` (2026-12-01): トラッカーの中の状態を見るのをやめ、`SavePreview` の項目と、記録された版 (種類、親、方式、`origin`、ハッシュ) で確かめる形にした。`changed_outside_`、記録しなくてよいときに `recordBeforeSave()` と `recordAfterSave()` が何もしないこと、`decideRevisions()` を呼ばずに記録の関数を呼ぶと誤りになること (`recordWithoutDecision`)、外部の版を記録できずに保存を続けたときの要約 (`externalNotRecorded`。計 14 の試験) の確かめを足した。
  - `formation_revision_window` (新規、9 の試験): Save で版が記録される (メモのダイアログの内容を含む)、メモの Cancel、変更のない保存ではダイアログが出ない、続けた保存のまとめとチェックを外したとき、閉じるときの Yes とメモ、閉じるときのメモの Cancel、外で変わったときの注意、履歴に書けないときの "Save anyway?" と警告、Save As (ファイルのダイアログ) とその後の Save。保存するテストは、一時ディレクトリに写した `.conf` を開く。ファイルのダイアログは、今のファイルを選んだ状態で開き、`selectFile()` がディレクトリの読み込みで上書きされることがあるので、ファイル名の入力欄 (`fileNameEdit`) にパスを入れてから受け入れる。
- トラッカーの使い方 (2026-12-01、ユーザの指摘): 保存の使い方が複雑 (呼ぶ側が手順と条件を組み立て、`recordSave()` の引数が 7 つ) との指摘を受け、次のようにした。保存の版のクラスを作る案 (`beginSave()` が 1 回の保存を表すクラスを返す) と比べ、ユーザが選んだ。
  - 1 回目: `SaveDecision` の項目を、呼ぶ側が読むもの、呼ぶ側が書くもの (メモの答え)、トラッカーだけが使うものに分け、公開する記録の関数を、保存の前と後の `recordBeforeSave()` と `recordAfterSave()` だけにした。書いたファイルの読み戻しと方式の名前は、トラッカーが用意する。`recordExternal()`、`recordSave()`、`setSavedWithoutRevision()` は private にした。
  - 2 回目 (ユーザの指摘): 項目が多い `SaveDecision` を、トラッカーが作り、窓が書き足し、トラッカーに返す流れが分かりにくいので、記録に使う状態をトラッカーの中 (private の `PendingSave`。`decideRevisions()` から `recordAfterSave()` まで持つ) に持たせた。窓に返すのは、メモのダイアログに出すものだけの `SavePreview` (記録するか、ファイル名、履歴のディレクトリ、履歴が始まるか、外で変わったか、変更の要約、まとめに関わるもの) で、窓はそれを読むだけ。メモの答えは `recordAfterSave()` の引数で渡す。保存の全体をトラッカーの 1 つの関数にし、窓がメモを尋ねる関数などを渡す案と比べ、ユーザが選んだ。外で変わったかを表す `changed_outside_` は、窓が組み立てていたものを移した。
  - メモのダイアログは、トラッカーに依存させず、今までどおり値を個別に受け取る (ユーザが選んだ)。
  - 窓の `saveConfTo()` は、(1) 決める、(2) メモを尋ねる、(3) 書く前の記録、書く、(4) 書いた後の記録、の順になった。
- 構造体の置き場所 (2026-12-01、ユーザの指摘): 1 つのクラスだけが返したり受け取ったりする構造体は、そのクラスの中に置く (どこで宣言されているかが分かるように)。旧 → 新: `FormationOpenResult` → `FormationRevisionTracker::OpenResult`、`FormationSaveDecision` → `FormationRevisionTracker::SaveDecision`、`FormationRoleChange` → `FormationContentsDiff::RoleChange`、`FormationRevisionProblem` → `FormationRevisionStore::Problem`。`FormationRevision` と `FormationRevisionNote` は、トラッカーや Phase 3 の一覧でも中心に使う型なので、独立した型のままにした (ユーザが選んだ)。
- 保存先の名前 (2026-12-01、ユーザの指摘): `FormationSaveDecision` の `target_` (保存先のファイルの絶対パス) を `save_path_`、`root_` (その履歴のディレクトリ) を `history_dir_` にし、`decideRevisions()` の引数も `save_path` にした。`conf_path_` (Save As ではトラッカーの `confPath()` と違うファイルを指し、取り違えやすい)、`target_conf_path_` (長い) と比べて選んだ。`FormationRevisionStore::root()` は、そのクラスの中では置き場の根と分かるので、そのままにした。
- 日時の項目の名前 (D13、2026-12-01): 版の情報の `created` を `created_at`、`memo_updated` を `memo_updated_at`、ノートの `created` を `created_at`、`updated` を `updated_at` にした。構造体 `FormationRevision` と `FormationRevisionNote` のメンバも、`created_at_`、`memo_updated_at_`、`updated_at_` にした。キーの並びは変わらない。
- キーの名前 (D12、2026-12-01): 版の情報とノートの JSON のキー `format` を `schema_version` にし、定数 `FormationRevisionStore::FORMAT` を `SCHEMA_VERSION`、補助の関数を `insert_schema_version()` と `unknown_keys_and_schema_version()` にした。キーは名前の順に並ぶので、JSON の中の位置が `parent` の後に変わる。JSON のバイト列の試験と、新しい版を残す試験を直した。
- 版の情報の項目 (D11、2026-12-01): `formation_revision_store.cpp` の `REVISION_KEYS` と `NOTE_KEYS` の各項目に、意味と決定事項の番号をコメントで書いた。マニュアルの「ファイル」の章に「版の履歴のファイル」の節を足した (日本語と英語。目次にも載せた): 置き場とファイル名、版の ID、`<ID>.conf`、`<ID>.json` の例と各項目の意味、版のたどり方 (記録した順、前の内容、変更のまとまり、`jq` での一覧)、使われないファイル。ノートのファイルと Phase 4 の項目は、その Phase で書き足す。`RELEASE_NOTES.md` からこの節を案内した。
- 文書: `RELEASE_NOTES.md` (2026-11-30)。マニュアルの「ファイル」の章の自動のバックアップの記述を版の履歴の記述に替え、保存の確認と作業の流れの例を直した (詳しい章は Phase 5)。`docs/todo.md` の自動のバックアップの項目に、この計画を書き添えた。`docs/build.md` のテストの一覧に 2 つのテストを足した。
- 確かめたこと (2026-11-30):
  - CMake の Qt 6.4.2 と Qt 5.15.13 のビルド (scratchpad に一から作った。librcsc は `~/.local`) で、警告なしにビルドでき、`ctest` のテスト 26 個 (`monitor_client_live` は飛ばす) がすべて通った。新しい 3 つのテストを 5 回続けて走らせ、毎回通った。
  - フォントを DejaVu だけにしても、一時ディレクトリを ext4 に置いても、FormationEditor のテスト 7 個が通った。
  - 実装の要点を外すとテストが失敗することを確かめた: 履歴がなくても開いたときに記録する (`openWithoutHistory`、`firstSave`)、変更のない保存も記録する (`saveWithoutChange`、`openOlderRevision`)、まとめを既定にしない (`continueChange`、`saveAs`)、メモの Cancel で保存をやめない (`memoCancelled`、`closeCancelledByMemo`)、保存の前に外部の版を記録しない (窓のテストの 7 つ)、同じ時刻の版の親を先にしない (`sameTimeParentFirst`)。
  - メモのダイアログを offscreen で撮り、履歴が始まるとき、続けた保存をまとめるとき、外で変わったときの表示を確かめた。
  - Autotools (Qt 6) で、作業ツリーの写しからビルドでき (コンパイルの警告なし)、`make check` の 4 つと `make distcheck` が通った。配布物に、新しいソースとテストが入る。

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
- マニュアルの「版の履歴のファイル」に、ノートのファイル (`<版の ID>.note-<ノートの ID>.json`) とその項目を書き足す (D11)。
- `RELEASE_NOTES.md`。

#### 4.3.2 実装 (2026-12-01)

- 版の置き場 (`FormationRevisionStore`):
  - 変更 (S25) を表す `FormationRevisionStore::Change` (始まりの版の番号 `start_` と、変更に属する版の番号 `revisions_`) と、一覧の版から変更を作る static 関数 `make_changes()` を足した。各版から、`continues` が真で親が見つかる間、親へたどり、着いた版を変更の始まりとする。変更は始まりの版の順に並べ、変更の中の版は一覧の順 (時刻の順) にする。同じ親から続く 2 つの版は同じ変更になり、親が見つからない版 (消した版、ほかの履歴の版) からは新しい変更が始まる。計画から決めたこととして、時計のずれで子が親より前に並んでも、変更は親から始まるようにし、壊れたメタデータで親が輪になっても止まるようにした。
  - まとめ直し (S29) のために `updateContinues()` を足した。その版のメタデータだけを書き換え、知らないキーは残す。
  - 版の `.conf` を読む `readContents()` と、変更の全体の要約 (S28) を作る `makeChangeSummary()` を足した。要約は、変更の始まりの版の親から、変更の最後の版までのもの。最後の版が読めなければ "Could not be read as a formation"、始まりの版の親を消していれば "The previous contents could not be read: N data" にする。
  - 要約のテキストを作る関数を、トラッカーの中の関数から `FormationRevisionStore::make_summary_text()` に移し、トラッカーと一覧の両方で使うようにした。
- テスト: `formation_revision_store` に 3 つの試験を足した (計 17)。変更へのまとめ方 (続けた保存、同じ親から続く 2 つの版、親を消した版、親のない版、時計のずれ、親の輪)、まとめ直し (まとめると解くで変わるのはその版のメタデータだけで、逆の操作でファイルが元のバイトに戻る。知らないキーが残る)、変更の全体の要約 (最初の版、ロールの変更、最後の版が読めないとき、始まりの版の親を消したとき)。
- 履歴の一覧 (`src/qt/formation_revision_view.{h,cpp}` の `FormationRevisionView`。S14、D15、D16、S30〜S34):
  - 上から、ファイル名と版と変更の数、一覧 (Time、Memo、Summary)、読めないファイルの数 (S6。ツールチップにファイルと理由)、ボタン (Merge with Previous、Split Here、Export...、Delete、Refresh)、詳細、メモ (Save Memo)、ノート (Add Note...、Edit...、Remove) を並べた。一覧と詳細の間は分割線で大きさを変えられる。
  - 一覧は、変更を新しい順に、変更の中の版も新しい順に並べる。基の版の行と、それを含む変更の行を太字にする。
  - 版の行を選ぶと、詳細に時刻、種類、書き手、Version、方式、ID、親 (消した親は「(removed)」)、`origin`、`restored_from`、`source`、メモを直した時刻、変更の要約を出し、メモを編集できる。変更の行を選ぶと、版の数、時刻、書き手、変更の全体の要約 (S28) と、変更のメモ (読むだけ) を出す。
  - Merge with Previous は、変更の行で、始まりの版の親が一覧にあるときに使える。Split Here は、変更の中の始まりでない版の行で使える (S29)。どちらも、操作の後にできた変更の行を選ぶ。
  - Delete は確かめてから消す。変更の行では変更のすべての版を消し、確かめるときに版の数を出す (S17)。Refresh と、保存、開く、New、Clear All の後に読み直し、選んでいた行と開いていた変更を保つ。
  - 窓の幅が狭いと Summary の列が見えなかったので、計画から決めたこととして、ドックの最初の幅を 460 px にし、一覧の時刻を分までにした (S34、S30)。
- `FormationEditorWindow`: 右にドック (`formation_revision_dock`) を置き、最初は隠した。View > Revision History (ドックの切り替えの動作) で切り替え、表示するかを設定に保存する。保存、開く、New、Clear All の後に一覧を更新する。一覧で版を消したら、トラッカーの `forgetRevisions()` を呼ぶ (S33)。
- テスト:
  - `formation_revision_window` に 8 つの試験を足した (計 17): ドック (最初は隠れている、View の項目、設定に残る)、変更ごとの一覧 (行の数と順、メモと要約、太字、保存の後の更新、読めないファイルの数)、変更と版の詳細とボタンの使える条件、Split Here と Merge with Previous (外部の版とのまとめを含む)、メモの保存 (選んだ行を保つ)、ノートの追加 (変更の最後の版へ)・編集・削除 (No と Yes)、版と変更の削除 (No、親を消した子の詳細、基の版を消した後の保存で外部の版を記録する)、書き出し (変更の最後の版のバイト)。
  - `formation_revision_tracker` に 1 つの試験を足した (計 15): `forgetRevisions()`。
- 文書: マニュアル (日本語と英語) の「版の履歴のファイル」に、ノートのファイル (`<版の ID>.note-<ノートの ID>.json`) の例と項目の表、ノートを並べる `jq` のコマンドを書き足した (D11)。`continues` の説明に、Merge with Previous と Split Here がこの項目だけを書き換えることを足した。「表示」の表に Revision History (表示するかを保存する) を足し、「ファイル」の版の履歴の項に、ドックで行う操作を書いた (操作の詳しい説明は Phase 5 で書く)。`RELEASE_NOTES.md` の版の履歴の項に、履歴のドックを書き足した。

### 4.4 Phase 4: 見比べ、版に戻す、既存のバックアップの取り込み

#### 4.4.1 設計

- `FormationEditData`: `restoreContents()` を足す (S15)。`clearBackgroundConf()` を足し、`openBackgroundConf()` を直す (S16)。
- 一覧:
  - Compare (S16)
  - Restore (S15)。フィールドのドラッグ中と、一覧の値の編集中は使えない (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S11)。
  - Import Backups... (S19)
- 窓: 見比べの状態を、開く、New、Clear All で戻す。
- `FormationRevisionTracker::importBackups()` と、写しを探す純粋な関数。
- マニュアルの「版の履歴のファイル」に、`kind` の `imported` と、`source`、`restored_from` を書き足す (D11)。
- `RELEASE_NOTES.md`。

#### 4.4.2 実装 (2026-12-01)

- `FormationEditData`:
  - `restoreContents( contents, revision_id )` を足した (S15)。版の内容 (学習データとロール) を、1 手 "Restore Revision" として戻す。方式が違う版と、対の番号が正しくない版は戻さずに誤りを返す (手は残らない)。今と同じ内容なら、手を積まない。フィールドのボールは今の位置のままにし、データは選んでいない状態にする。計画から決めたこととして、フィールドの選手は、戻した型でボールの位置に合わせて置き直す。
  - 戻した版の ID を、Undo の写しの `FormationEditState::restored_from_` と、`FormationEditData` の `M_restored_from` に持たせた (S35)。写しを作るときと戻すときに一緒に扱い、`isSameAs()` は比べ、`hasSameContents()` は比べない。`saveConfAs()` は、保存に成功したら消す。
  - `clearBackgroundConf()` を足した (S16)。`openBackgroundConf()` は、新しいフォーメーションに読んでから置き換えるようにし、読めなければ今の背景を残す。
- テスト: `formation_edit_history` に 5 つの試験を足した (計 32)。比べる版の層 (背景と別、読めないファイルで今のものが残る、互いに消えない) の試験を含む。版に戻す 1 手 (内容、ボール、選ばれたデータ、選手、Undo と Redo で戻した版の ID が消えて戻ること、保存で消えること)、同じ内容では手を積まない、戻せない版 (方式と対の番号)、背景 (消す、読めないファイルで今の背景が残る)。
- `FormationRevisionTracker`:
  - 保存する内容の写しから、戻した版の ID (`restored_from_`) を読み、保存の版の `restored_from` に書く (S35)。版に戻した後の保存では、まとめの既定を偽にする (S27)。
  - 既存のバックアップの取り込み (S19) のために、`Backup` (写しのパス、名前、名前の時刻) と `BackupImport` (取り込んだ写し、飛ばした写し、取り込めなかった写しと理由) と、static 関数を足した。
    - `find_backups()`: `.conf` と同じディレクトリの `<ファイル名>_YYYYmmdd-HHMMSS` を探し、名前の時刻 (地方時) を UTC にして、時刻の順に並べる。日時として正しくない名前は除く。
    - `import_backups()`: 時刻の順に、`imported` の版として記録する。`created_at` は名前の時刻、`source` は写しの名前、書き手は取り込んだ人、親は時刻の順で前の版 (今までの版と、この取り込みで足した版のうち、その時刻までの最後の版)、要約は親との比較にする。今までに取り込んだ写し (`source` が同じ) と、前の版と同じ内容の写しは飛ばし、読めない写しは理由とともに返す。写しのファイルと、今までの版のファイルは変えない。
    - `examine_backups()`: 何も書かずに、`import_backups()` が取り込む写しを決める。計画から決めたこととして足した。一覧に取り込める写しの数を出すとき、名前だけで数えると、前の版と同じ内容で飛ばす写しが、取り込んだ後も数えられ続けるため。
- テスト: `formation_revision_tracker` に 4 つの試験を足した (計 19)。版に戻した後の保存 (`restored_from`、まとめの既定、次の保存では書かない)、写しを探す (名前の形、時刻の順、地方時)、取り込み (調べた結果と取り込んだ結果が同じ、飛ばす写し、読めない写し、版の項目、親と要約、写しが残る、2 回目は何も足さない)、今までの履歴への取り込み (写しが履歴の前に入り、今までの版のファイルが変わらない、今までの版の後の同じ内容の写しを飛ばす)。
- `FormationRevisionTracker::findBaseRevision()`: 基の版がないとき、ファイルと同じ内容の最も新しい版を、何も書かずに基の版にする。計画から決めて、取り込みの後に使う (S36)。
- 一覧 (`FormationRevisionView`。S36):
  - Compare (押したままの形)、Restore、Import Backups... を足し、ボタンの並びを直した。Refresh はファイル名の行に移した。
  - Compare と Restore は、選んだ版 (変更の行では最後の版) の ID を、シグナル (`compareRequested()`、`restoreRequested()`) で窓に知らせる。Compare のボタンは、窓が知らせる見比べている版 (`setComparedRevision()`) が、選んだ版のときに押した形になる。
  - 取り込める写しの数を、ファイルが変わったとき、Refresh、取り込みの後に `examine_backups()` で数え、あるときだけ数と Import Backups... を出す。Import Backups... は、数を出して確かめてから取り込み、取り込んだ数、飛ばした数、取り込めなかった写しと理由を出す。取り込んだら `backupsImported()` で窓に知らせる。
- `FormationEditorWindow`:
  - Compare (S16): 版の `.conf` を背景として開き、View > Background Data をオンにする。見比べている版をもう一度押すと、背景を消す。開く、New、Clear All、File > Open background formation で背景が変わったら、見比べている版を忘れる。見比べている版を一覧で消したら、背景を消す。
  - Restore (S15): 一覧の値の編集中とフィールドの操作の途中は、ステータスバーに知らせて行わない (`docs/plan/2026-11-28-01_formation-editor-undo.md` の S11)。版の `.conf` を読み、今と同じ内容なら知らせるだけにし、違えば `restoreContents()` で 1 手として戻す。
  - 取り込みの後に、トラッカーの `findBaseRevision()` で基の版を探し直す。
  - 背景の出どころ (D18、D19): 見比べている版 (`M_compared_revision`) と、メニューから開いた背景のファイル (`M_background_file`) を窓が持ち、`setBackgroundSource()` でまとめて変える。ステータスバーの右端のラベル (ツールチップに版の ID かファイルのパス) とタイトル (`updateWindowTitle()` に、ファイル名と背景をまとめた) に出し、一覧の `setComparedRevision()` で印を付ける。File > Close background formation (`formation_editor_close_background`) で背景を消す。背景がないときは使えない。
  - 一覧 (D18): 見比べている版の行と、その版を含む変更の行の Time の列に、背景の三角形分割の色 (0, 127, 255) の丸の印と、ツールチップを付ける。
- 3 層の表示 (D20、S37):
  - `FormationEditData` に、比べる版の層 (`M_compared_formation`、`M_compared_triangulation`、`openComparedConf()`、`clearComparedConf()`、`comparedFormation()`、`comparedTriangulation()`) を足した。背景と比べる版の読み込みは、`.cpp` の中の関数 `read_formation_layer()` で共有する。
  - `FormationEditorPainter`: 背景を描く 3 つの関数を、層の色の構造体 `FormationEditorPainter::LayerStyle` を受け取る `drawLayerTriangulation()`、`drawLayerContainedTriangle()`、`drawLayerPlayers()` に直し、背景と比べる版を描く。計画から決めたこととして、三角形分割を出さないときの頂点の印を、編集中の赤ではなく層の色で描くように揃えた (今までは、背景の頂点の印も赤で描いていた)。
  - 窓: Compare は比べる版の層に読み、背景には触らない。背景のファイル (`M_background_file`) と比べる版 (`M_compared_revision`) を別に持ち、`updateLayerDisplay()` で、ステータスバーの 2 つのラベル (`formation_editor_background`、`formation_editor_compared`)、タイトル、一覧の印、Close background formation の使えるかを更新する。開く、New、Clear All では両方を忘れる (`forgetLayers()`)。
  - 一覧: 印とツールチップを、比べる版の色 (255, 140, 0) と "Compared on the field (Compare)" にした。
  - 比べる版の選手 (D21): `LayerStyle::draws_hollow_players_` が真の層は、選手を塗らずに、選手の色の縁 (拡大や縮小によらず 2 ピクセル) の丸で描く。縁の色は、選手が (255, 170, 60)、対の右の選手が (255, 110, 0)。
- テスト:
  - `formation_revision_window` に 4 つの試験を足した (計 21)。Compare (比べる版の層に出て背景には出ない、ステータスバーとタイトルと一覧の印、別の版で置き換わる、2 回目で消える、版を消すと消える、開くと忘れる)、ファイルから開いた背景 (3 層、両方を出したタイトル、Close background formation は背景だけを消す、Compare は比べる版だけを消す)、Restore (同じ内容、操作の途中、1 手、Undo と Redo、保存の版の `restored_from` とまとめの既定、詳細)、取り込み (開いたときに数を出す、No、Yes と結果、版の種類と親、基の版が太字になる)。
  - `formation_revision_tracker` の取り込みの試験に、`findBaseRevision()` の確かめを足した。
- 文書: マニュアル (日本語と英語) の「版の履歴のファイル」で、`kind` に `imported` を、項目の表に `restored_from` と `source` を足した (D11)。「表示」に比べる版の描き方を、「ファイル」の表に Close background formation を足し、版の履歴の項に、ドックで行う操作 (見比べ、版に戻す、取り込みを足した) と、背景と比べる版がステータスバーとタイトルに出ることを書いた (操作の詳しい説明は Phase 5 で書く)。`RELEASE_NOTES.md` に、見比べ、版に戻す、取り込み、Close background formation を書いた。

### 4.5 Phase 5: 操作マニュアル

#### 4.5.1 設計

- `docs/formation-editor.md` と `docs/formation-editor.en.md`:
  - 「版の履歴とメモ」の章を足す。書くこと: 置き場、保存とメモ、一覧、追記、見比べ、版に戻す、削除と書き出し、取り込み、Git に入れるとき (`.gitignore` の例、ビルドのときの写し)、困ったとき。
  - 「ファイル」の章の、自動のバックアップの記述を直す。Phase 2 で「ファイル」の章に書いた「版の履歴のファイル」の節 (D11) を、新しい章に移す。
  - 目次とキーの一覧を直す。
- スクリーンショット (S24): `docs/images/formation-editor-history.png` と `docs/images/formation-editor-memo.png`。
- `README.md` (必要なら)、ルートの `Makefile.am` の `EXTRA_DIST`、`RELEASE_NOTES.md`。

#### 4.5.2 実装 (2026-12-01)

- 撮るプログラム (`test/capture_formation_editor.cpp`。S24、S38、D22、D23):
  - 3 つ目の引数で、背景のフォーメーションを受け取るようにした。
  - 今までの 4 つの画像の後に、`capture_revision_history()` で、フォーメーションの写しに例の履歴を作り (`make_example_history()`)、写しと背景を、コマンドラインと同じく `--fedit-conf` と `--fedit-back` で開いて、3 つの画像を撮る。
    - `formation-editor-history.png`: エディタの窓と履歴のドック。3 回の保存の変更を開いて選んだ状態 (変更の全体の要約、変更のメモ、ノート)。
    - `formation-editor-compare.png`: 最初の版を Compare で出し、自陣を 1 段拡大したフィールド (編集中、背景、比べる版の 3 層)。
    - `formation-editor-memo.png`: データを消して 2 回保存したときの、2 回目のメモのダイアログ (前の変更の続き)。撮った後に Cancel する。
  - 例の版の内容は、写しの JSON の選手の x とロールの名前を直して作る (`make_variant()`、`move_players()`、`rename_role()`)。
  - 撮るときの時刻帯を UTC にした (`TZ`)。今までの 4 つの画像は、前と同じバイトになった。
- 3 つの画像を `docs/images/` に置き、ルートの `Makefile.am` の `EXTRA_DIST` に足した (CMake の配布物は `git archive` で作るので、一覧は要らない)。
- マニュアル (`docs/formation-editor.md`、`docs/formation-editor.en.md`):
  - 「ファイル」の後に「版の履歴とメモ」の章を足した。節は、保存とメモ、変更のまとめ、履歴の一覧、一覧での操作、見比べ (3 層)、版に戻す、以前のバックアップの取り込み、Git に入れるとき (`.gitignore` の例、HELIOS-Base の `file(COPY ...)` に `PATTERN .formation-history EXCLUDE` を足す例)、版の履歴のファイル。「版の履歴のファイル」の節は、「ファイル」の章から移した。3 つの画像を、保存とメモ、履歴の一覧、見比べの節に置いた。
  - 「ファイル」の章の版の履歴の項を短くし、新しい章を指すようにした。「表示」の表と比べる版の描き方から、新しい章の節を指した。
  - 目次、作業の流れの例 (ノートの追記、見比べ、版に戻す)、困ったとき (版の履歴のメッセージ 5 つと、よくある疑問 3 つ)、スクリーンショットの撮り直し (背景の引数と、例の履歴を一時ディレクトリに作ること) を直した。
  - 日本語版と英語版で、見出し、節の並び、表の行が揃う。
- `README.md` のフォーメーションエディタの項に版の履歴を書き、`RELEASE_NOTES.md` にマニュアルの章を書いた。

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
| `formation_revision_store` (新規) | 1 | ID の形と、同じ秒の ID が乱数で変わること。`make_default_root()`。足して一覧に出る (時刻の順)。JSON のバイトが決まっている (日本語のメモを含む)。メモの修正で知らないキーが残る。ノートの追加・修正・削除 (別のファイル)。削除はその版のファイルだけを消す。読めないファイル (壊れた JSON、片方だけのファイル、版のないノート) は数えられ、ほかの版は一覧に出る。明示した ID の重なりは拒む。別々に作った 2 つの置き場のファイルを合わせると、両方の版が一覧に出る。書き出しはバイトのまま写す。一時ファイルが残らない。`continues` の読み書き |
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
| `src/model/formation_edit_history.{h,cpp}` | `same_position()` を共通の場所へ (`FormationEditState::is_same_position()`) |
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

### 2026-11-30: Phase 2 の実装

- ユーザが Phase 1 の完了を確かめた。作業の環境が変わった (scratchpad が ext4 になった) ので、Phase 1 の状態でビルドとテストが通ることを確かめてから、ユーザの確認を受けて Phase 2 を始めた (Phase 2 には §3.3 で決めることはない)。
- 4.2.2 のとおり実装した。ユーザの確認の中で、構造体のメンバ変数の名前がコーディングスタイル (snake_case と末尾の `_`) に合っていないとの指摘を受け、Phase 1 の構造体を含めて直した。計画から決めたこと: 書けなかったときの Save As にメモを引き継ぐ、履歴が始まるときにメモのダイアログで場所を出す、Save As の要約の `against` を空にする、読めないファイルの要約の文、同じ時刻の版の並び (S6 に書き足した)、`ModalCloser` を共通のヘッダに移す。
- 確かめたこと: CMake の Qt6 と Qt5 で `ctest` の 26 個が通った (`formation_revision_store` は 14 の試験、`formation_revision_tracker` は 12 の試験、`formation_revision_window` は 9 の試験)。実装の要点を外すとテストが失敗する。Autotools の `make check` と `make distcheck` が通った (4.2.2)。
- この後: ユーザが、編集、保存 (続けた保存のまとめを含む)、外での変更をして、`.formation-history/` の版とメモのファイルを確かめる (§5 の完了条件)。コミットしてプッシュし、CI を見る。

### 2026-12-01: Phase 2 の確認による名前の変更

- ユーザの確認の中で、`FormationRevisionTracker::planSave()` の名前から働きが分かりにくいとの指摘を受けた。`decideRevisions()`、`inspectSave()`、`prepareSave()` の案を示し、ユーザが `decideRevisions()` を選んだ。返す構造体を `FormationSaveDecision`、`savedWithoutRecord()` を `setSavedWithoutRevision()` にし、変数とコメントも合わせて直した (4.2.1、4.2.2)。
- 名前の変更でずれた、引数の続きの行の字下げを直した。
- 作業の環境が変わった。写したファイルが前の環境の最後の状態と同じであることと、ビルドとテストが通ることを確かめた。リポジトリの直下にある `.formation-history/` は、ユーザが画面で試したときのもので、コミットしない。
- ユーザの指摘を受けて、Phase 1 でヘッダに置いたグローバル関数を、構造体のメンバ関数と static 関数にした (4.1.2)。呼ぶ側 (トラッカー、版の置き場、テスト) も直した。`.cpp` の中の無名の名前空間の関数は、ファイルの外から見えないので、そのままにした。
- 続けて、ユーザがコーディングスタイルを示した: static 関数の名前は snake_case にする。単純なアクセサ以外の関数の名前は、なるべく動詞で始める (bool を返す関数は `is` や `check` で始める)。ファイルを読んでインスタンスを作る関数は、そのことが分かる名前にする。名前の案を示し、ユーザが選んだ (`create_from_file()` を `create()`、`load_from_file()` と、`is_same_position()` を `check_same_position()` と比べた)。ほかの関数も、ユーザの選んだ範囲 (bool を返す関数、テキストを作る関数、値を作る static 関数) で直した。旧 → 新: `formation_contents_text()` → `FormationContents::makeCanonicalText()`、`read_formation_contents()` → `FormationContents::create_from_file()`、`diff_formation_contents()` → `FormationContentsDiff::compare()`、`formation_diff_text()` → `FormationContentsDiff::makeText()`、`same_formation_position()` → `FormationEditState::is_same_position()`、`same_formation_data()` → `FormationEditState::is_same_data()`、`FormationRevisionStore` の `historyDirName()` → `history_dir_name()`、`defaultRoot()` → `make_default_root()`、`makeId()` → `make_id()`、`newId()` → `make_random_id()`、`isValidId()` → `is_valid_id()`、`contentsHash()` → `make_contents_hash()`、`rawHash()` → `make_raw_hash()`、`FormationRevisionTracker` の `currentAuthor()` → `get_current_author()`、`versionOf()` → `read_version()`、`FormationContentsDiff` の `empty()` → `isEmpty()`、`methodChanged()` → `isMethodChanged()`、`FormationMemoDialog::continuesChange()` → `isContinuingChange()`。名前が長くなってずれた、引数の続きの行の字下げを直した。
- 確かめる中で、`formation_revision_store` の `ids()` が 1 回失敗した。同じ秒の 1000 個の乱数の ID がすべて違うことを確かめていたが、32 ビットの乱数が偶然重なった (1 回あたり約 1 万分の 1)。実際の使い方では、同じファイルを同じ秒に保存し、乱数まで重なることはまずなく、`add()` は使われている ID を作り直す。テストを、10 個の ID がすべて同じではない (乱数を使っている) ことを確かめる形にした。また、一括の置き換えで、テストのスロットの名前 `defaultRoot()` まで変わっていたので戻した。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個が通った。Autotools でビルドでき、`make check` の 4 つと `make distcheck` が通った。
- ユーザの指摘を受けて、`REVISION_KEYS` と `NOTE_KEYS` の各項目にコメントを書き、マニュアルに「版の履歴のファイル」の節を足した (D11、4.2.2)。書いた `jq` のコマンドが、ユーザが画面で試したときの履歴のファイルで動くこと、目次と文中のリンク (日英とも 30 個) が行き先を持つこと、日本語版と英語版の見出しと表の行が揃うことを確かめた。
- ユーザが、`REVISION_KEYS` の `format` が何を表すのかを尋ねた。この JSON ファイル自体の書き方の版番号であると説明し、名前の案を示した。ユーザが、キーを `schema_version` にすることを選んだ (D12)。コード、テスト、マニュアルの例と表を直し、マニュアルの説明に、何のための番号かと、フォーメーションのファイルの形式や `version` とは別であることを書いた。ユーザが画面で試したときの `.formation-history/` は、古いキーのままなので読めなくなる (コミットしない)。
- ユーザの指示で、日時を記録する項目の名前に `_at` を付けた (D13)。コード、テスト、マニュアルの例と表と本文、構造体のメンバを直した。
- ユーザの指摘を受けて、`FormationSaveDecision` の `target_` を `save_path_`、`root_` を `history_dir_` にした (4.2.2)。
- ユーザの指摘を受けて、1 つのクラスだけが使う構造体を、そのクラスの中に置いた (4.2.2)。旧 → 新: `FormationOpenResult` → `FormationRevisionTracker::OpenResult`、`FormationSaveDecision` → `FormationRevisionTracker::SaveDecision`、`FormationRoleChange` → `FormationContentsDiff::RoleChange`、`FormationRevisionProblem` → `FormationRevisionStore::Problem`。名前の長さが変わってずれた、引数の続きの行の字下げを直した。
- テストのデータを写す形を直した。CMake の distcheck では展開したソースのファイルが読むだけになり、`QFile::copy()` で写したファイルに保存できなかったため (4.2.2)。手元で、テストのデータを読むだけにして再現し、直した後に通ることを確かめた。この場合は、Autotools の distcheck (Qt のテストをビルドしない) では見つからない。
- ユーザの指摘を受けて、トラッカーの保存の使い方を、保存の前と後の 2 つの関数にした (4.2.2)。
- ユーザの指摘を受けて、保存の記録に使う状態をトラッカーの中に持たせ、窓にはメモのダイアログに出すもの (`SavePreview`) だけを返すようにした (4.2.2)。記録するかどうかを表すメンバは、ユーザの指摘で `needs_recording_` と名付けた。トラッカーのテストは、内部の状態ではなく、記録された版で確かめる形にした。
- ユーザの指摘を受けて、`recordBeforeSave()`、`recordAfterSave()`、`recordExternal()`、`recordSave()`、`setSavedWithoutRevision()` の重要な分岐に、何が起きるかをコメントで書いた。`recordBeforeSave()` の何もしない 2 つの条件は、別々の分岐にした。
- コメントを書く中で、外部の版を記録できずに保存を続けたとき、保存の版の要約が記録されていない内容と比べたものになることに気づいた。ユーザが、最初の版の形で作り直すことを選んだ (4.2.2)。直す前の実装ではテストが失敗することを確かめた。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個が通った (`formation_revision_tracker` は 14 の試験)。Autotools でビルドできた。
- この後: ユーザが画面で確かめる (§5 の完了条件)。コミットしてプッシュし、CI を見る。

### 2026-12-01: Phase 3 の実装

- Phase 3 の初めに、Phase 2 の名前の一括の変更で、ノートのファイル名が `<版の ID>.note_-<ノートの ID>.json` に変わっていたことに気づいた (構造体のメンバの名前に `_` を付けるときに、文字列の中の `note-` まで置き換えていた)。S4 とコードのコメントのとおり、`<版の ID>.note-<ノートの ID>.json` に戻した。テストの中の名前も同じように変わっていたため、テストでは見つからなかった。Phase 2 にはノートを足す画面がないので、ユーザが画面で試した履歴にノートのファイルはない。
- Phase 3 の初めに、変更を表す語、ドックの配置、一覧の列の案を示し、ユーザが D14〜D16 を決めた。
- 版の置き場に、変更へのまとめ方、まとめ直し、変更の全体の要約を足した (4.3.2)。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個が通った (`formation_revision_store` は 17 の試験)。
- 履歴のドック (`FormationRevisionView`) を作り、窓につないだ (4.3.2)。画面は、使い捨ての撮るプログラム (リポジトリに入れない) で、HELIOS-Base の `normal-formation.conf` と版の置き場の API で作った例の履歴を開いて撮り、明るい配色と暗い配色で確かめた。最初の画面では、ドックが狭くて Summary の列が見えなかったので、ドックの最初の幅と一覧の時刻の形を直した (S34、S30)。
- Phase 2 の確認の終わりと Phase 3 の段階 1 の記録に「Autotools でビルドできた」と書いたのは、作業ツリーの古い写しのビルドだった (手元の Autotools のビルドは、作業ツリーを写したディレクトリで行っている)。Phase 2 の最後のコミットは、CI の Autotools の 4 つのジョブで通っている。今回は、作業ツリーから写し直して確かめた。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個が通った (`formation_revision_tracker` は 15、`formation_revision_window` は 17 の試験)。作業ツリーから写した Autotools のビルドで、警告なしにビルドでき、`make check` の 4 つが通った。
- ユーザがスクリーンショットを確かめ、履歴のドックのコミットを指示した。メモの編集中に別の行を選んだときの扱い (S34) は、変える指示がなかったので、そのままにした。
- マニュアルとリリースノートを書いた (4.3.2)。書いた `jq` のコマンドが、例と同じ形のファイル (版の情報とノート) で動き、版の情報のパターンにノートのファイルが当てはまらないことを確かめた。
- この後: ユーザが画面で、変更ごとの一覧、詳細、メモの修正、追記、まとめ直し、削除、書き出しを確かめる (§5 の完了条件)。プッシュして CI を見る。

### 2026-12-01: Phase 4 の実装

- Phase 3 の確認で、ユーザが、最新の版を消して開き直すと外部の版になることを確かめ、親を付け替える操作は要らないと判断した (D17)。`docs/todo.md` の該当の項目に書き添えた。
- Phase 4 を、モデル、トラッカー、一覧と窓、文書の順に進める。
- モデルに、版に戻す 1 手、背景を消すこと、背景の読み込みの修正を足した (4.4.2)。版に戻した版の ID は、Undo の写しに持たせることにした (S35)。
- 確かめたこと: CMake の Qt6 で警告なしにビルドでき、`formation_edit_history` の 31 の試験が通った。
- トラッカーに、保存の版の `restored_from` と、既存のバックアップの取り込みを足した (4.4.2)。取り込む写しを何も書かずに決める `examine_backups()` を、計画から決めて足した。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個が通った (`formation_edit_history` は 31、`formation_revision_tracker` は 19 の試験)。
- 一覧に Compare、Restore、Import Backups... を足し、窓につないだ (4.4.2)。窓のテストを書く中で、取り込んだ直後には、ファイルと同じ内容の版が基の版 (太字) にならないことに気づき、何も書かずに基の版を探し直す `findBaseRevision()` を足した (S36)。画面は、使い捨ての撮るプログラムで、取り込める写しの行と、Compare を押した状態を撮って確かめた。
- ユーザが画面を確かめ、背景のフォーメーションが何かを表示したいとの指摘を受けた (メニューから開いた背景と区別も付かない)。表示する場所の案と、背景を消すメニュー項目の案を示し、ユーザが D18 と D19 を決めた。タイトルが長すぎないかを尋ねられ、80 文字ほどで、切れても後ろの背景の部分であることを伝えた。
- 背景の出どころを、ステータスバー、タイトル、一覧の印に出し、File > Close background formation を足した (4.4.2)。画面を撮り直し、印とステータスバーの表示、タイトル (`Formation Editor - normal-formation.conf - [Background: revision 2026-11-28 10:45]`) を確かめた。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個が通った (`formation_revision_tracker` は 19、`formation_revision_window` は 21 の試験)。
- ユーザから、メニューやコマンドラインで開く背景は攻守の組を確かめるために開くことが多いので、常に出したいとの指摘を受けた。編集中、背景、比べる版の 3 層で描く手間を見積もって示し、ユーザが Phase 4 で対応すること (D20) と、それまでの段階を先にコミットすることを決めた。
- 3 層の表示を作った (4.4.2、S37)。画面は、使い捨ての撮るプログラムで撮って確かめた。HELIOS-Base の `normal-formation.conf`、`offense-formation.conf`、`defense-formation.conf` は中身が同じで層が重なるため、形の違う 3 つのフォーメーションで撮り、3 層の線と選手が見分けられることを確かめた。
- ユーザから、背景の選手と比べる版の選手を、色以外でも区別したいとの指摘を受けた。形の案を示し、ユーザが縁だけの丸を選んだ (D21)。画面を撮り直し、拡大した画像で、塗った丸と縁だけの丸が重なっても見分けられることを確かめた。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個が通った (`formation_edit_history` は 32、`formation_revision_tracker` は 19、`formation_revision_window` は 21 の試験)。
- マニュアルとリリースノートを書いた (4.4.2)。日本語版と英語版で、表の行の数が揃うことを確かめた。
- この後: ユーザが、実際のフォーメーションと手元の `<file>_<日時>` の写しで確かめる (§5 の完了条件)。プッシュして CI を見る。

### 2026-12-01: Phase 5 の実装

- Phase 5 の初めに、例のフォーメーションと画像の案を示し、ユーザが D22 と D23 を決めた。
- 撮るプログラムで、例の履歴を作って 3 つの画像を撮るようにした (4.5.2、S38)。
- 確かめたこと: CMake の Qt6 と Qt5 で警告なしにビルドでき、`ctest` の 26 個 (テストのフォーメーションで撮る `formation_editor_capture` を含む) が通った。HELIOS-Base の `normal-formation.conf` と `setplay-opp-formation.conf` で撮り、今までの 4 つの画像が前と同じバイトであること、3 つの新しい画像の中身を確かめた。
- マニュアルに「版の履歴とメモ」の章を書いた (4.5.2)。書く中で、Delete の後に外部の版を記録する時機と、取り込みの後に基の版になる条件を、実装に合わせて正確に書き直した。日本語版と英語版で、見出しの並び (37 個) と表の行 (151 行) が揃い、文中のリンク (それぞれ 48 個) がすべて行き先を持ち、画像 (それぞれ 7 個) があることを確かめた。
- ユーザの指摘を受けて、Revision History の表示の状態を保存することの書き方 (「表示するかは保存する」など、言葉が足りず意味が通らなかった) を、日本語版と英語版の 3 か所ずつで直した。
- この後: ユーザがマニュアルを読んで確かめる (§5 の完了条件)。プッシュして CI を見る。
