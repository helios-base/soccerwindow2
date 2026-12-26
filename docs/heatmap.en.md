# Heatmaps

[日本語](heatmap.md) | English

This document describes how to draw values on a grid, such as the result of an analysis, as a heatmap on the field of soccerwindow2,
and the format of its files.

- [Overview](#overview)
- [Usage](#usage)
  - [Opening a File in the Window](#opening-a-file-in-the-window)
  - [Changing the View](#changing-the-view)
  - [Reading the Values of the Cells](#reading-the-values-of-the-cells)
  - [Opening a File from the Command Line](#opening-a-file-from-the-command-line)
- [How It Is Drawn](#how-it-is-drawn)
- [The Format of the File](#the-format-of-the-file)
  - [The Lines](#the-lines)
  - [The Items of a Heatmap](#the-items-of-a-heatmap)
  - [The Values](#the-values)
  - [The Numbers of the Cells](#the-numbers-of-the-cells)
- [Writing a File in Python](#writing-a-file-in-python)
  - [Only with the Standard Library](#only-with-the-standard-library)
  - [Counting Positions with NumPy](#counting-positions-with-numpy)
- [Writing a File in C++](#writing-a-file-in-c)
- [Troubleshooting](#troubleshooting)

## Overview

- A heatmap divides the field into cells of the same size, and has one value for each cell.
- A file written by an external tool, such as a Python script, is opened by soccerwindow2 and drawn on the field while the game log is replayed.
- A file can have any number of heatmaps with different names. Only the one chosen by its name is drawn.
- A heatmap is either of the whole game (e.g. the distribution of positions) or of a cycle (e.g. evaluation values that change every cycle).

## Usage

### Opening a File in the Window

Choose a file by "Open Heatmap..." of the File menu.
The heatmap whose name is written first in the file is drawn.
If the file has a heatmap of the same name as that of the file opened before, that one is drawn.

Another file replaces the heatmaps. They are kept when another game log is opened.

### Changing the View

"Heatmap..." of the View menu opens the window of the heatmaps. The game log can be replayed while it is open. A change is seen on the field at once.

| Item | Description | Default |
|---|---|---|
| Show the heatmap | Shows or hides the heatmap. It is turned on when a file is opened | On |
| The list of the names | Chooses the heatmap to draw by its name | |
| Keep the last one in the frames without a heatmap | In a frame without a heatmap, the last one before it is drawn. Its time is shown in the legend | Off |
| Colors | The colors (the table below) | Inferno |
| Opacity | The opacity | 80 % |
| Fade the low values | The part of the range of the colors, from its minimum, in which a lower value is more transparent. 0 %: not faded | 25 % |
| Smooth the colors between the cells | The colors change smoothly between the neighboring cells | Off |
| Range of the colors | The values of the first and the last colors: of all the frames, of the frame shown, or fixed. "Now" takes the range used now as the fixed one | All the frames |
| Legend | Draws the name and the range of the colors at the bottom right | On |
| Border of the grid | Draws the border (a white dashed line) of a grid that covers only a part of the field | On |
| Numbers in the cells, Values in the cells | Writes the numbers and the values in the cells ([the next section](#reading-the-values-of-the-cells)) | Off |
| Decimal places | The number of the decimal places of the values in the cells and in the status bar | 3 |

| Colors | Good for |
|---|---|
| Inferno | How large the values are. From black through purple and red to light yellow: a larger value is lighter |
| Thermo | Small differences of the values. Blue, green, yellow and red in this order. The green is hard to tell from the ground |
| Red | How large the values are. From light yellow to dark red: a larger value is darker |
| Blue and red | Positive and negative values. Blue is negative, white is 0, and red is positive. The range of the colors is widened to have 0 at its center. "Fade the low values" is not used |

The settings are saved in `~/.soccerwindow2` when the window is closed. They are used the next time soccerwindow2 is started, and in the exported images and videos.
The file opened, the name chosen, and whether the heatmap is shown are not saved.

### Reading the Values of the Cells

- The status bar shows the value of the cell at the mouse (e.g. `evaluation: 0.345  (32.10, -4.50)`). It is `-` for a cell without a value.
- "Values in the cells" and "Numbers in the cells" write the value (`0.345`), the number (`12`), or both (`12:0.345`) in each cell.
  They are written only when the field is zoomed in enough for the texts of all the cells to fit. Zoom in on the field if no text is written.
- The number is that written in the file ([the numbers of the cells](#the-numbers-of-the-cells)).
  Without it, the cells are counted row by row, to the right, from 0 at the top left cell.

### Opening a File from the Command Line

| Option | Description |
|---|---|
| `--heatmap-file FILE` | The file of the heatmaps |
| `--heatmap NAME` | The name of the heatmap to draw. Without it: the first one in the file |
| `--heatmap-colors NAME` | The colors: `inferno`, `thermo`, `red` or `blue-red`. Without it: the setting saved |
| `--heatmap-opacity RATE` | The opacity, from 0.0 to 1.0. Without it: the setting saved |

```
soccerwindow2 --heatmap-file heatmaps.txt --heatmap position game.rcg.gz
```

With the export of images and videos ([export.md](export.md)), the heatmap is drawn in them too.

```
soccerwindow2 --export-images images --heatmap-file heatmaps.txt --heatmap position game.rcg.gz
```

- The colors and the opacity given on the command line are used only in that run. The settings saved are not changed.
- The export draws the heatmap with the settings saved by the window (the legend, the range of the colors, the texts in the cells, ...).
- The export tells the reason and quits with the exit code 1 if the file cannot be read, or if it does not have the name given by `--heatmap`.

## How It Is Drawn

With the default [settings](#changing-the-view), a heatmap is drawn as follows.

- It is drawn half-transparently on the ground and under the lines of the field. The lines, the players and the ball are not hidden.
- The minimum is black and the maximum is light yellow: a larger value is lighter.
- The range of the colors is from the minimum to the maximum of all the heatmaps of the same name. A color means the same value in any frame.
- The cells without a value, and those of the minimum of the range or less, are not drawn (the ground is seen). "Blue and red" draws the minimum too.
- In the lowest 25 % of the range, a lower value is more transparent and is blended with the ground.
  This is for the data with a large area of low values, such as a distribution of probabilities, not to look like a blob with a dark edge.
- If all the values are the same, they are drawn in the color of the maximum. They are not drawn if all of them are 0.
- The heatmap of the time of the frame is drawn, or that of the whole game if there is none. Nothing is drawn without both of them.
- The colors in the legend are those seen on the ground, after they are blended with it.
- "Reverse Side" of the View menu reverses the heatmap too.

## The Format of the File

It is a text file that has a heatmap in each line. A file compressed by gzip (`.gz`) can be read as it is.

```
# the whole game: 4 columns and 2 rows, cells of 10 m x 10 m
* 0 h whole 4 2 -40 -20 10 10 0 6 v 0 1 2 nan 3 4 5 6
# the cycle 100: 2 columns and 1 row, cells of 5 m x 5 m
100 0 h evaluation 2 1 10 10 5 5 -1 1 v -1 1
```

### The Lines

```
<time> <level> h <heatmap>
```

| Item | Description |
|---|---|
| time | `1234,0` (the cycle, and the time while the game is stopped). `1234` is the same as `1234,0`. `*` is the whole game |
| level | An integer. It is not used for the view: write `0` (it is there to have the same form as the debug logs of the agents) |

- The lines that start with `#`, the empty lines, and those whose third item is not `h` are skipped. A debug log of an agent (`.log`) can be opened as it is.
- If there are two or more heatmaps of the same name and the same time, the last one is used.
- A wrong line is skipped, and its number and the reason are printed on the standard error (up to 10 lines). It is an error if no heatmap can be read.

### The Items of a Heatmap

These items are written in this order, with spaces between them.

```
<name> <cols> <rows> <left> <top> <cell_width> <cell_height> <min> <max> <encoding> <data>
```

| Item | Description |
|---|---|
| `name` | The name, up to 64 bytes. Spaces, control characters, `"`, `'`, `(` and `)` cannot be used |
| `cols`, `rows` | The numbers of the columns and the rows. Up to 1,000,000 cells in all |
| `left`, `top` | The outer corner of the first cell (m), not its center |
| `cell_width`, `cell_height` | The size of a cell (m) |
| `min`, `max` | The minimum and the maximum of the values. Both are `nan` if no cell has a value |
| `encoding`, `data` | How the values are written, and the values ([the next section](#the-values)) |

- The coordinates are those of the game log: the center of the field is (0, 0), x is positive to the right, and y is positive downward. The left team attacks to the right.
- The values are in the order of the rows from that of the corner `left`, `top` downward, and from left to right in each row.
- A grid can cover the whole field or only a part of it. The heatmaps of the same name can have different positions and sizes at different times.

### The Values

| `encoding` | `data` |
|---|---|
| `v` | Numbers with spaces between them. `nan` for no value |
| `z8` | A code of 1 byte for each cell, compressed by zlib and encoded in base64 |
| `z16` | A code of 2 bytes (little endian) for each cell, compressed by zlib and encoded in base64 |
| `z32` | A single-precision floating-point number (little endian) for each cell, compressed by zlib and encoded in base64. NaN for no value |
| `b8`, `b16`, `b32` | The same as `z8`, `z16` and `z32`, encoded in base64 without the compression |

- The codes divide the range equally: 0 is `min`, and 254 (65534 for `z16`) is `max`. 255 (65535 for `z16`) is no value.
- `z8` is enough for the colors (the errors are 0.2 % of `max - min` or less).
- `v` is easy to write for a few heatmaps. For those of every cycle, `z8` makes a smaller file that is opened faster.

### The Numbers of the Cells

The cells can have numbers, such as those of the candidates in the agent.
They are shown with the values in [the status bar and the cells](#reading-the-values-of-the-cells).

```
100 0 h evaluation 2 1 10 10 5 5 -1 1 v -1 1
100 0 h evaluation#index 2 1 10 10 5 5 12 40 v 12 40
```

- After the line of the values, write a line of the same time and the same grid, whose name has `#index` at its end. It has the numbers, which are integers, instead of the values. A cell without a number is `nan`.
- The numbers written before the values are not used. If the values of the same time are written again, write the numbers again too.
- A name to which `#index` is added has up to 58 bytes.
- Use `v`, `z16` or `z32` if the range of the numbers is larger than 254. With `z8`, some of the numbers may be changed.

## Writing a File in Python

### Only with the Standard Library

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
    # one for the whole game
    print(heatmap_line('*', 'whole', [[0, 1, 2, None], [3, 4, 5, 6]], -40, -20, 10, 10), file=file)
    # one for each cycle
    for cycle in range(1, 101):
        print(heatmap_line(cycle, 'moving', [[1, 2, 3]], cycle / 2 - 50, 0, 5, 5), file=file)
```

### Counting Positions with NumPy

`x` and `y` are the coordinates of the positions to count, such as those of the ball or of the interceptions. `heatmap_line()` above is used.

```python
import numpy as np

# cells of 1 m: the whole field and about 2 m around it
left, right, top, bottom = -55, 55, -36, 36
counts, _, _ = np.histogram2d(y, x, bins=[bottom - top, right - left],
                              range=[[top, bottom], [left, right]])
with open('heatmaps.txt', 'w') as file:
    print(heatmap_line('*', 'position', counts.tolist(), left, top, 1, 1), file=file)
```

The first argument of `np.histogram2d()` is the direction of the rows, so `y` is given before `x`.

## Writing a File in C++

Use `rcsc::Heatmap` (`<rcsc/common/heatmap.h>`) of librcsc (20261226.01 or later).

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

`encode()` rounds the values to 3 decimal places, and chooses the smallest one of `z8`, `z16` and `z32` that can express them.
If only the colors are needed, `encode( rcsc::Heatmap::Precision::bits8() )` makes it smaller.

[The numbers of the cells](#the-numbers-of-the-cells) are given by `setIndex()`, and written by `encodeIndex()` after the line of the values.

```cpp
heatmap.setIndex( col, row, candidate_id );

fout << "1234,0 0 h " << heatmap.encode() << '\n';
fout << "1234,0 0 h " << heatmap.encodeIndex() << '\n';
```

## Troubleshooting

- "there is no line of a heatmap" is shown: check that the lines start with `<time> <level> h`. The level cannot be omitted.
- "the data are not base64, or do not match the number of the cells" is shown: check that the number of the values is `cols` × `rows`.
- The file was opened, but nothing is drawn: see the text under the list of the names in the window of "Heatmap..." of the View menu.
  - "Not shown.": turn on "Show the heatmap".
  - "No heatmap in this frame.": there is no heatmap of the time of the frame. "Keep the last one in the frames without a heatmap" draws the one before it.
    The time of a frame while the game is stopped has a number other than 0 after the comma, such as `3000,5`.
  - "The data of this frame are broken.": the number of the line and the reason are printed on the standard error.
- Most of the cells are not seen, or are dark: if only some of the cells have very large values, the range of the colors is widened by them,
  and the other cells have the transparent and dark colors near the minimum. Lower the maximum by "Fixed" of "Range of the colors", or change the values in the writer, e.g. to their logarithms.
- The range of the legend is not that of the values in the frame shown: the range of all the frames is used by default. Choose "The frame shown" of "Range of the colors".
- The numbers of the cells are not shown: check that the line of `#index` is after that of the values, and has the same time and the same grid.
