# ヒートマップ

この文書では、分析の結果などの格子状の値を、soccerwindow2 のフィールドにヒートマップとして重ねて表示する方法と、そのファイルの形式を説明する。

- [概要](#概要)
- [使い方](#使い方)
  - [窓で開く](#窓で開く)
  - [コマンドラインで開く](#コマンドラインで開く)
- [描き方](#描き方)
- [ファイルの形式](#ファイルの形式)
  - [行の書き方](#行の書き方)
  - [ヒートマップの項目](#ヒートマップの項目)
  - [値の書き方](#値の書き方)
- [Python での書き方](#python-での書き方)
  - [標準ライブラリだけで書く](#標準ライブラリだけで書く)
  - [NumPy で位置の分布を数える](#numpy-で位置の分布を数える)
- [C++ での書き方](#c-での書き方)
- [うまく表示されないとき](#うまく表示されないとき)

## 概要

- ヒートマップは、フィールドを同じ大きさのセルに区切り、セルごとに 1 つの値を持たせたもの。
- 外部のツール (Python のスクリプトなど) が書いたファイルを soccerwindow2 で開くと、ゲームログの再生に重ねて表示される。
- 1 つのファイルに、名前の違うヒートマップをいくつでも書ける。画面に出るのは、名前で選んだ 1 枚だけである。
- 試合の全体で 1 枚のヒートマップ (位置の分布など) と、サイクルごとに変わるヒートマップ (評価値など) の、どちらも書ける。

## 使い方

### 窓で開く

File メニューの「Open Heatmap...」でファイルを選ぶ。
ファイルの中で最初に書かれた名前のヒートマップが表示される。
前に開いたファイルと同じ名前のヒートマップがあれば、その名前のものが表示される。

別のファイルを開くと置き換わる。ゲームログを開き直しても、ヒートマップは残る。
表示の切り替えや、名前、配色、不透明度を選ぶ操作は、まだない。
表示を消すには soccerwindow2 を起動し直し、別の名前のものを見るには `--heatmap` で指定する。

### コマンドラインで開く

| オプション | 内容 |
|---|---|
| `--heatmap-file FILE` | ヒートマップのファイル |
| `--heatmap NAME` | 表示するヒートマップの名前。省くと、ファイルの中で最初のもの |

```
soccerwindow2 --heatmap-file heatmaps.txt --heatmap position game.rcg.gz
```

画像と動画の出力 ([export.md](export.md)) と一緒に使うと、出力にもヒートマップが描かれる。

```
soccerwindow2 --export-images images --heatmap-file heatmaps.txt --heatmap position game.rcg.gz
```

出力のときは、ファイルを読めない場合や、`--heatmap` の名前がファイルにない場合に、理由を表示して終了コード 1 で終わる。

## 描き方

- 芝の上、フィールドの線の下に、半透明で描く。線、選手、ボールは隠れない。
- 色は、最小値が黒、最大値が薄い黄色で、大きい値ほど明るい。
- 色の範囲は、同じ名前のすべてのヒートマップの最小値から最大値までである。そのため、同じ色は、どのフレームでも同じ値を表す。
- 値のないセルと、色の範囲の最小値のセルは、描かない (芝が見える)。
- 色の範囲の下から 25 % までの値は、小さいほど透明にし、芝になじませる。確率の分布のような、値の小さい所が広いデータで、縁が暗い色の塊にならないようにするためである。
- すべての値が同じときは、最大値の色で描く。すべて 0 なら描かない。
- 表示中のフレームの時刻のヒートマップがあればそれを、なければ試合の全体のヒートマップを描く。どちらもなければ何も描かない。
- View の「Reverse Side」で左右を反転すると、ヒートマップも反転する。

## ファイルの形式

テキストファイルで、1 行に 1 枚のヒートマップを書く。gzip で圧縮したファイル (`.gz`) も、そのまま読める。

```
# 試合の全体: 4 列 2 行、1 セル 10 m x 10 m
* 0 h whole 4 2 -40 -20 10 10 0 6 v 0 1 2 nan 3 4 5 6
# サイクル 100: 2 列 1 行、1 セル 5 m x 5 m
100 0 h evaluation 2 1 10 10 5 5 -1 1 v -1 1
```

### 行の書き方

```
<時刻> <レベル> h <ヒートマップ>
```

| 項目 | 内容 |
|---|---|
| 時刻 | `1234,0` (サイクルと、止まっている間の時刻)。止まっている間でなければ、`1234` とも書ける。`*` は試合の全体 |
| レベル | 整数。表示には使わないので、`0` でよい (エージェントのデバッグログと同じ形にするための項目) |

- `#` で始まる行、空の行、3 つ目の項目が `h` でない行は、読み飛ばす。エージェントのデバッグログ (`.log`) も、そのまま開ける。
- 同じ時刻に同じ名前のヒートマップが 2 つ以上あれば、最後のものを使う。
- 正しくない行は、行の番号と理由を標準エラー出力に表示して飛ばす (表示は 10 件まで)。1 枚も読めなければ、開くのに失敗する。

### ヒートマップの項目

次の項目を、この順に空白で区切って並べる。

```
<name> <cols> <rows> <left> <top> <cell_width> <cell_height> <min> <max> <encoding> <data>
```

| 項目 | 内容 |
|---|---|
| `name` | 名前。64 バイトまで。空白、制御文字、`"`、`'`、`(`、`)` は使えない |
| `cols`、`rows` | 列と行の数。セルは合わせて 1,000,000 個まで |
| `left`、`top` | 最初のセルの外側の角の座標 (m)。セルの中心ではない |
| `cell_width`、`cell_height` | 1 セルの大きさ (m) |
| `min`、`max` | 値の最小値と最大値。値のあるセルがなければ、どちらも `nan` |
| `encoding`、`data` | 値の書き方と値 ([次の節](#値の書き方)) |

- 座標はゲームログと同じで、フィールドの中心が (0, 0)、x は右向き、y は下向きが正である。左チームは右へ攻める。
- 値は、`left`・`top` の角のセルから、右へ 1 行ずつ、下の行へ順に並べる。
- 格子は、フィールドの全体でも、一部だけでもよい。同じ名前でも、時刻ごとに位置と大きさを変えられる。

`#index` で終わる名前は、セルの番号を書くためのもので、今は読み飛ばす。

### 値の書き方

| `encoding` | `data` |
|---|---|
| `v` | 数値を空白で区切って並べる。値なしは `nan` |
| `z8` | 1 セルを 1 バイトの符号にし、zlib で圧縮して base64 にする |
| `z16` | 1 セルを 2 バイト (リトルエンディアン) の符号にし、zlib で圧縮して base64 にする |
| `z32` | 1 セルを単精度の浮動小数点数 (リトルエンディアン) にし、zlib で圧縮して base64 にする。値なしは NaN |
| `b8`、`b16`、`b32` | `z8`、`z16`、`z32` と同じものを、圧縮せずに base64 にする |

- 符号は、`min` を 0、`max` を 254 (`z16` では 65534) とし、その間を等分した番号である。値なしは 255 (`z16` では 65535) とする。
- 色を塗るだけなら `z8` で足りる (誤差は `max - min` の 0.2 % 以下)。
- 数枚だけなら `v` が書きやすい。毎サイクル書くなら `z8` にするとファイルが小さく、開くのも速い。

## Python での書き方

### 標準ライブラリだけで書く

```python
import base64
import zlib


def heatmap_line(time, name, rows, left, top, cell_width, cell_height):
    """rows: the values of each row from the top (None: no value)."""
    cells = [v for row in rows for v in row]
    values = [v for v in cells if v is not None]
    low, high = (min(values), max(values)) if values else ('nan', 'nan')
    step = (high - low) / 254 if values and low < high else 1
    codes = bytes(255 if v is None else round((v - low) / step) for v in cells)
    data = base64.b64encode(zlib.compress(codes)).decode('ascii')
    return (f'{time} 0 h {name} {len(rows[0])} {len(rows)} {left} {top}'
            f' {cell_width} {cell_height} {low} {high} z8 {data}')


with open('heatmaps.txt', 'w') as file:
    # 試合の全体で 1 枚
    print(heatmap_line('*', 'whole', [[0, 1, 2, None], [3, 4, 5, 6]], -40, -20, 10, 10), file=file)
    # サイクルごとに 1 枚
    for cycle in range(1, 101):
        print(heatmap_line(cycle, 'moving', [[1, 2, 3]], cycle / 2 - 50, 0, 5, 5), file=file)
```

### NumPy で位置の分布を数える

`x` と `y` は、数えたい位置 (ボールの位置や、インターセプトの起きた位置など) の座標の並びである。上の `heatmap_line()` を使う。

```python
import numpy as np

# フィールドの全体と 2 m ほど外側まで、1 m のセル
left, right, top, bottom = -55, 55, -36, 36
counts, _, _ = np.histogram2d(y, x, bins=[bottom - top, right - left],
                              range=[[top, bottom], [left, right]])
with open('heatmaps.txt', 'w') as file:
    print(heatmap_line('*', 'position', counts.tolist(), left, top, 1, 1), file=file)
```

`np.histogram2d()` の 1 つ目の引数が行の向きになるので、`y`、`x` の順に渡す。

## C++ での書き方

librcsc (20261226.01 以降) の `rcsc::Heatmap` (`<rcsc/common/heatmap.h>`) で書く。

```cpp
#include <rcsc/common/heatmap.h>

rcsc::Heatmap heatmap( "evaluation",
                       rcsc::Rect2D( rcsc::Vector2D( -55.0, -36.0 ), rcsc::Size2D( 110.0, 72.0 ) ),
                       1.0, 1.0 );
for ( int row = 0; row < heatmap.rows(); ++row )
{
    for ( int col = 0; col < heatmap.cols(); ++col )
    {
        heatmap.setValue( col, row, evaluate( heatmap.cellCenter( col, row ) ) );
    }
}
fout << "1234,0 0 h " << heatmap.encode() << '\n';
```

`encode()` は、値を小数 3 桁に丸め、`z8`、`z16`、`z32` のうち、それを表せる最も小さいものを選ぶ。
色を塗るだけなら `encode( rcsc::Heatmap::Precision::bits8() )` で小さくできる。

## うまく表示されないとき

- 「there is no line of a heatmap」と表示される: 行が `<時刻> <レベル> h` で始まっているかを確かめる。レベルを省くことはできない。
- 「the data are not base64, or do not match the number of the cells」と表示される: 値の数が `cols` × `rows` と同じかを確かめる。
- ファイルは開けたのに、何も出ない:
  - 表示中のフレームの時刻のヒートマップがあるかを確かめる。試合が止まっている間のフレームの時刻は、`3000,5` のように、カンマの後が 0 でない。
  - `--heatmap` の名前を確かめる。
- ほとんどのセルが見えない、または暗い: 一部のセルだけがとても大きいと、色の範囲がそれに引かれ、ほかのセルが最小値に近い、透明で暗い色になる。対数にする、上限で切るなど、書く側で値を変える。
