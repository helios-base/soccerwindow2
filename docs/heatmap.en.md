# Heatmaps

[日本語](heatmap.md) | English

This document describes how to draw values on a grid, such as the result of an analysis or the evaluation by an agent, as a heatmap on the field of soccerwindow2,
and the format of its files.

- [Overview](#overview)
- [Usage](#usage)
  - [Opening a File in the Window](#opening-a-file-in-the-window)
  - [Showing the Debug Log of an Agent](#showing-the-debug-log-of-an-agent)
  - [Showing the Debug Client of an Agent](#showing-the-debug-client-of-an-agent)
  - [Changing the View](#changing-the-view)
  - [Reading the Values of the Cells](#reading-the-values-of-the-cells)
  - [Opening a File from the Command Line](#opening-a-file-from-the-command-line)
- [How It Is Drawn](#how-it-is-drawn)
- [The Format of the File](#the-format-of-the-file)
  - [The Lines](#the-lines)
  - [The Items of a Heatmap](#the-items-of-a-heatmap)
  - [The Values](#the-values)
  - [The Range in the Header](#the-range-in-the-header)
  - [The Numbers of the Cells](#the-numbers-of-the-cells)
- [Writing a File in Python](#writing-a-file-in-python)
  - [Only with the Standard Library](#only-with-the-standard-library)
  - [Counting Positions with NumPy](#counting-positions-with-numpy)
- [Writing in C++](#writing-in-c)
  - [To a File](#to-a-file)
  - [To the Debug Log of an Agent](#to-the-debug-log-of-an-agent)
  - [By the Debug Client](#by-the-debug-client)
- [Troubleshooting](#troubleshooting)

## Overview

- A heatmap divides the field into cells of the same size, and has one value for each cell.
- A file written by an external tool, such as a Python script, is opened by soccerwindow2 and drawn on the field while the game log is replayed.
- The heatmaps that an agent wrote in its debug log are drawn in the same way.
- The heatmaps that an agent sent by its debug client are drawn during the game too. They can be saved in the files of the debug view (`.dcl`) and opened later.
- A file or a debug log can have any number of heatmaps with different names. The one chosen by its name is drawn.
- The heatmaps of the file, those of the debug logs and those of the debug clients are chosen and set separately. They can be shown at the same time.
- A heatmap is either of the whole game (e.g. the distribution of positions) or of a cycle (e.g. evaluation values that change every cycle).

## Usage

### Opening a File in the Window

Choose a file by "Open Heatmap..." of the File menu.
The heatmap whose name is written first in the file is drawn.
If the file has a heatmap of the same name as that of the file opened before, that one is drawn.

Another file replaces the heatmaps. They are kept when another game log is opened.

### Showing the Debug Log of an Agent

The heatmaps that an agent [wrote in its debug log](#to-the-debug-log-of-an-agent) are drawn as the figures in the debug log are: those of the cycle read by the window of "Debug Message".

1. Open the game log, and show a frame of a cycle that is in the debug log.
2. Select the player. The keys for the left team are `1` to `9`, `0` (10), `-` (11) and `=` (the coach), and those for the right team are the same with `Ctrl`.
3. Open the window by "Debug Message" of the Debug menu. It opens the log of the player selected (`<team name>-<uniform number>.log`, or `<team name>-coach.log` of the coach), and reads the cycle of the frame shown.

- The logs are read from the directory given by `--debug-log-dir DIR` at the start, or from the one used before. For the first time, choose it by "Open log dir..." below.
- For another directory, choose the side of the team and the directory by "Open log dir..." of the window. The log of the number of the tab chosen in the window is read.
- To open the log of another player too, select the player, and close and open the window again.
- The heatmap of the player (or the coach) selected is drawn, only when the cycle read by the window has the time of the frame shown. Choosing a tab of the window selects that player, and reads the cycle of the log of the player.
- When the frame changes in the replay, the heatmap disappears with the figures. "Synchronize with Field" of the window reads the cycle of the frame shown, and it is drawn again. Moving to the previous or the next cycle in the window moves the field to that frame too, and the heatmap of that cycle is drawn.
- Turning off a button of a level in the window hides the heatmaps written with that level too.
- The heatmaps of an agent of the right team are rotated by 180 degrees, to the direction of the game log.
- The name to draw is the one written first in the first cycle read. Choose another name in [the tab "Debug Log" of the window of the heatmaps](#changing-the-view). The list has the names in the cycle read. The name chosen is kept when the cycle or the player changes, and nothing is drawn in a cycle without it.
- If the heatmap of a file is shown, that of the log is drawn over it ([how it is drawn](#how-it-is-drawn)).
- In the exported images and videos ("Export Images / Video" of the File menu), it is drawn only in the frame of the cycle read by the window, as the figures are. The export from the command line cannot open the debug logs.
- The figures and the heatmaps of the debug logs are removed by opening another game log, and by "Clear data" of the window.

> [!WARNING]
> If the time of the frame shown is not in the debug log, the window of "Debug Message" tries to make the log again by the offline client. The file of the log is removed when the command is run (it is kept if the selection of the command is canceled). Copy the logs you need to another place before you open them.

### Showing the Debug Client of an Agent

The heatmaps that an agent [sent by its debug client](#by-the-debug-client) are drawn as the debug view (the objects seen by the players, and the figures) is: those of the time of the frame shown.

- During the game:
  1. Connect soccerwindow2 to rcssserver as a monitor, and start the debug server by "Start/Stop the debug server" (`Ctrl+S`) of the Debug menu. `soccerwindow2 --connect --debug-server-mode` starts it too.
  2. Start the agents connected to the debug server (`--debug-server-connect` of helios-base).
  3. Select the player (by the same keys as [for the debug logs](#showing-the-debug-log-of-an-agent)).
- After the game: open the game log, and open the directory of the `.dcl` files by "Open debug view" of the File menu. The `.dcl` files can be those written by the agents (`--debug-server-logging` of helios-base), or those saved by "Save debug view" of soccerwindow2.

- The heatmap of the time of the frame shown is drawn in the replay and during the game. The window of "Debug Message" is not used.
- Before the kick-off, the time while the game is stopped is taken as 0 to find it (as for the debug view).
- Whether it is drawn is chosen by "Show the heatmap" in [the tab "Debug Client" of the window of the heatmaps](#changing-the-view), not by the switch of the debug view.
- The heatmaps of an agent of the right team are rotated by 180 degrees, to the direction of the game log.
- The name to draw is that of the first heatmap received. Choose another name in the tab "Debug Client". The list has the names received from the player (or the coach) selected, in the order they were received. The name chosen is kept when the player changes.
- If the heatmap of a file or of a debug log is shown, that of the debug client is drawn over it ([how it is drawn](#how-it-is-drawn)).
- It is drawn in each frame of the images and videos exported from the GUI ("Export Images / Video" of the File menu) too.
- "Save debug view" saves the heatmaps with the debug view in the `.dcl` files. Those of the players 1 to 11, up to the time of the last frame received, are saved. Those of the coach are not saved, as its debug view is not.
- They are removed with the debug view by opening another game log, or by connecting to rcssserver again. "Open debug view" replaces those received or opened before.
- The heatmaps received are kept compressed. If they are more than 1 GB in all, the oldest ones of all the players are discarded until they are 90 % of 1 GB or less. In the frames before the time discarded, the tab says "The heatmaps before 1234 were discarded". For the first time, this is printed on the standard error too.

| A heatmap | Its size (roughly) | One a cycle of a player, in a game (6000 cycles) |
|---|---|---|
| Cells of 1 m, 3 decimal places (the default of `addHeatmap()`) | about 20 KB | about 117 MB |
| Cells of 1 m, 8 bits (`Precision::bits8()`), smooth evaluation values | about 5 KB | about 28 MB |

### Changing the View

"Heatmap..." of the View menu opens the window of the heatmaps. The game log can be replayed while it is open. A change is seen on the field at once.

The window has three tabs: "File" for the heatmaps of the file, "Debug Log" for those of the debug logs, and "Debug Client" for those of the debug clients. Each of them has the following items, and a change in one tab does not change the others.

| Item | Description | Default |
|---|---|---|
| Show the heatmap | Shows or hides the heatmap. That of "File" is turned on when a file is opened | On |
| The list of the names | Chooses the heatmap to draw by its name. The text under the list tells which heatmap is drawn, or why nothing is drawn | |
| Keep the last one in the frames without a heatmap | In a frame without a heatmap, the last one before it is drawn. Its time is shown in the legend. The tab "Debug Log" does not have it | Off |
| Colors | The colors (the table below) | Inferno |
| Opacity | The opacity | 80 % |
| Fade the low values | The part of the range of the colors, from its minimum, in which a lower value is more transparent. 0 %: not faded | 25 % |
| Smooth the colors between the cells | The colors change smoothly between the neighboring cells | Off |
| Range of the colors | The values of the first and the last colors: of all the frames, of the frame shown, or fixed. "Now" takes the range used now as the fixed one. The tab "Debug Log" does not have "All the frames" ([how it is drawn](#how-it-is-drawn)) | File: All the frames, Debug Log and Debug Client: The frame shown |
| Legend | Draws the name and the range of the colors at the bottom right. Those of the debug logs and of the debug clients have the agent after the name (e.g. `evaluation (left 7)`) | On |
| Border of the grid | Draws the border (a white dashed line) of a grid that covers only a part of the field | On |
| Numbers in the cells, Values in the cells | Writes the numbers and the values in the cells ([the next section](#reading-the-values-of-the-cells)) | Off |
| Decimal places | The number of the decimal places of the values in the cells and in the status bar | 3 |

| Colors | Good for |
|---|---|
| Inferno | How large the values are. From black through purple and red to light yellow: a larger value is lighter |
| Thermo | Small differences of the values. Blue, green, yellow and red in this order. The green is hard to tell from the ground |
| Red | How large the values are. From light yellow to dark red: a larger value is darker |
| Blue and red | Positive and negative values. Blue is negative, white is 0, and red is positive. The range of the colors is widened to have 0 at its center. "Fade the low values" is not used |

The settings of each tab are saved in `~/.soccerwindow2` when the window is closed or another tab is chosen. They are used the next time soccerwindow2 is started, and in the exported images and videos.
The file opened, the name chosen, and whether the heatmap is shown are not saved.

### Reading the Values of the Cells

- The status bar shows the value of the cell at the mouse (e.g. `evaluation: 0.345  (32.10, -4.50)`). It is `-` for a cell without a value.
  Those of a debug log and of a debug client have the agent that wrote them (e.g. `evaluation (left 7): 0.345`). If two or more are shown, they are in the order of the file, the debug log and the debug client.
- "Values in the cells" and "Numbers in the cells" write the value (`0.345`), the number (`12`), or both (`12:0.345`) in each cell.
  They are written only when the field is zoomed in enough for the texts of all the cells to fit. Zoom in on the field if no text is written.
- The number is that written in the file ([the numbers of the cells](#the-numbers-of-the-cells)).
  Without it, the cells are counted row by row, to the right, from 0 at the top left cell.

### Opening a File from the Command Line

These options are for the heatmaps of the file.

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
- The export draws the heatmap with the settings saved by the tab "File" of the window (the legend, the range of the colors, the texts in the cells, ...).
- The export tells the reason and quits with the exit code 1 if the file cannot be read, or if it does not have the name given by `--heatmap`.

## How It Is Drawn

With the default [settings](#changing-the-view), a heatmap is drawn as follows.

- It is drawn half-transparently on the ground and under the lines of the field. The lines, the players and the ball are not hidden.
- The minimum is black and the maximum is light yellow: a larger value is lighter.
- The range of the colors is from the minimum to the maximum of all the heatmaps of the same name. A color means the same value in any frame.
- The whole debug log is not searched, so that the range of the colors of a heatmap of a debug log is from `min` to `max` in its header. For a color to mean the same value in every cycle, the writer gives the same range in the header of every cycle ([the range in the header](#the-range-in-the-header)), or choose "Fixed" of "Range of the colors".
- That of a debug client is also from the range in the header of the heatmap drawn by default. All those received are kept, so that "All the frames" gives the range of all those of the same name received from the player (during the game, it is widened as they are received).
- The cells without a value, and those of the minimum of the range or less, are not drawn (the ground is seen). "Blue and red" draws the minimum too.
- In the lowest 25 % of the range, a lower value is more transparent and is blended with the ground.
  This is for the data with a large area of low values, such as a distribution of probabilities, not to look like a blob with a dark edge.
- If all the values are the same, they are drawn in the color of the maximum. They are not drawn if all of them are 0.
- For a file, the heatmap of the time of the frame is drawn, or that of the whole game if there is none. Nothing is drawn without both of them.
- The colors in the legend are those seen on the ground, after they are blended with it.
- If two or more are shown, they are drawn in the order of the file, the debug log and the debug client from the bottom. Their legends are piled up in the same order from the bottom.
- Where they overlap, the colors are mixed and are not those of the legends. The texts in the cells of the lower one are hard to see too.
  Turn off "Show the heatmap" of one of them, or change "Colors" and "Opacity", if they are hard to read.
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
| level | An integer. It is not used for a file: write `0` (it is there to have the same form as the debug logs of the agents). In a debug log, the buttons of the levels in the window of "Debug Message" hide the heatmaps with the figures |

- The lines that start with `#`, the empty lines, and those whose third item is not `h` are skipped. A debug log of an agent (`.log`) can be opened as it is. However, a file is never rotated, so that the heatmaps of an agent of the right team are drawn in the opposite direction. Open the logs of the right team by [the window of "Debug Message"](#showing-the-debug-log-of-an-agent).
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
| `min`, `max` | The range of the values: their minimum and maximum, or a wider range that contains all of them ([the range in the header](#the-range-in-the-header)). Both are `nan` if no cell has a value |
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

### The Range in the Header

`min` and `max` can be wider than the minimum and the maximum of the values, if the range contains all the values.
For example, evaluation values that are always from 0 to 1 can have `0 1`, even if those of the cycle are from 0.0 to 0.5.

- The range in the header is the range of the colors of "The frame shown". If the same range is written in every cycle, a color means the same value for the heatmaps of a debug log too ([how it is drawn](#how-it-is-drawn)).
- The codes of `z8` and `z16` divide the range equally, so that a wider range makes the errors larger as well.
- librcsc gives it by `rcsc::Heatmap::setHeaderRange()` (20261227.01 or later) ([writing in C++](#writing-in-c)).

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

## Writing in C++

Use `rcsc::Heatmap` (`<rcsc/common/heatmap.h>`) of librcsc (20261226.01 or later).

### To a File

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

### To the Debug Log of an Agent

An agent writes a heatmap by `addHeatmap()` of `rcsc::dlog` (`<rcsc/common/logger.h>`), in the same debug log as the messages and the figures.

```cpp
#include <rcsc/common/heatmap.h>
#include <rcsc/common/logger.h>

if ( rcsc::dlog.isEnabled( rcsc::Logger::ROLE ) )
{
    // 20 m x 20 m around the agent, cells of 0.5 m x 0.5 m
    rcsc::Heatmap heatmap( "evaluation", rcsc::Rect2D::from_center( self_pos, 20.0, 20.0 ), 0.5, 0.5 );
    for ( int row = 0; row < heatmap.rows(); ++row )
    {
        for ( int col = 0; col < heatmap.cols(); ++col )
        {
            heatmap.setValue( col, row, evaluate( heatmap.cellCenter( col, row ) ) );
        }
    }
    rcsc::dlog.addHeatmap( rcsc::Logger::ROLE, heatmap );
}
```

- Use the coordinates of the agent as they are: its team attacks to the right. soccerwindow2 rotates those of the right team.
- `dlog` writes the time of the cycle. `addHeatmap()` also writes the numbers given by `setIndex()`.
- Nothing is written if the level is not enabled. With `isEnabled()`, the values are not calculated in vain either. In soccerwindow2, turning off a button of a level in the window of "Debug Message" hides the heatmaps of that level too.
- Any number of heatmaps with different names can be written in a cycle. If the same name is written twice or more, the last one is used.
- `addHeatmap( level, heatmap, rcsc::Heatmap::Precision::bits8() )` makes the file of the log smaller.

soccerwindow2 decides the range of the colors of a heatmap of a debug log by the range in its header.
For a color to mean the same value in every cycle, give the same range in every cycle by `setHeaderRange()` (librcsc 20261227.01 or later) before `addHeatmap()` ([the range in the header](#the-range-in-the-header)).
If some values are out of the range, it is widened to contain them.

```cpp
heatmap.setHeaderRange( 0.0, 1.0 ); // the evaluation values are always from 0 to 1
```

### By the Debug Client

A player sends a heatmap to soccerwindow2 with its debug view by `addHeatmap()` (librcsc 20261226.01 or later) of `rcsc::DebugClient` (`<rcsc/player/debug_client.h>`).

```cpp
#include <rcsc/common/heatmap.h>
#include <rcsc/player/debug_client.h>

// in the PlayerAgent
rcsc::Heatmap heatmap( "evaluation", rcsc::Rect2D::from_center( self_pos, 20.0, 20.0 ), 0.5, 0.5 );
...
debugClient().addHeatmap( heatmap );
```

- Each heatmap is sent by a datagram of its own, not with the debug view. It is written in the `.dcl` file too, in the same form.
- A datagram has up to 65507 bytes. Up to 12000 cells always fit with any precision, and up to 48000 cells with `addHeatmap( heatmap, rcsc::Heatmap::Precision::bits8() )` (the whole field has about 8000 cells of 1 m). One that does not fit is not sent, but is written in the `.dcl` file.
- Use the coordinates of the agent as they are. soccerwindow2 rotates those of the right team.
- The numbers given by `setIndex()` are sent by the next datagram.
- Any number of heatmaps with different names can be sent in a cycle. If `addHeatmap()` is called twice or more with the same name, the last one is sent.
- If the agent is neither connected to the debug server nor writing the `.dcl` file, `addHeatmap()` does nothing (it does not encode the heatmap either). The values are calculated by the caller: if it takes time, switch it by an option of the agent, for example.
- `rcsc::CoachDebugClient` of the coach does not have `addHeatmap()` yet.
- The range of the colors is that in the header of the heatmap drawn by default. As for the debug logs, give the same range in every cycle by `setHeaderRange()`.

## Troubleshooting

- "there is no line of a heatmap" is shown: check that the lines start with `<time> <level> h`. The level cannot be omitted.
- "the data are not base64, or do not match the number of the cells" is shown: check that the number of the values is `cols` × `rows`.
- The file or the debug log was opened, or the heatmaps were sent by the debug client, but nothing is drawn: see the text under the list of the names, in the tab "File", "Debug Log" or "Debug Client" of the window of "Heatmap..." of the View menu.
  - "No file is open.": no file of heatmaps is open. Open one by "Open...".
  - "Not shown.": turn on "Show the heatmap".
  - "No heatmap in this frame.": the file has no heatmap of the time of the frame. "Keep the last one in the frames without a heatmap" draws the one before it.
    The time of a frame while the game is stopped has a number other than 0 after the comma, such as `3000,5`.
  - "The data of this frame are broken.": the number of the line and the reason are printed on the standard error.
  - "Select the player or the coach whose debug log has the heatmaps.": the heatmap of the player selected is drawn from the debug logs. [Select the player](#showing-the-debug-log-of-an-agent).
  - "The window of the debug messages has not read the debug log of left 7.": the log of the player selected is not opened by the window of "Debug Message". [Open the log of the player](#showing-the-debug-log-of-an-agent).
  - "No heatmap of left 7 in 100, which the window of the debug messages has read.": the cycle read by the window has no heatmap. Move to a cycle that has one.
    If this is shown in every cycle, check that the level of the log is enabled in the agent. If "Illegal heatmap" is printed on the standard error, the headers of the lines are broken.
  - "Choose a heatmap.": no name to draw is chosen. Choose one in the list.
  - "No heatmap "evaluation" of left 7 in 100.": the cycle read by the window has no heatmap of the name chosen. Choose another name, or move to a cycle that has it.
  - "The window of the debug messages has read 100, not this frame.": the cycle read by the window is not of the time of the frame shown. Push "Synchronize with Field" of the window.
  - "Its level is off in the window of the debug messages.": the button of the level of the heatmap is turned off in the window.
  - "No cell of it has a value.": all the cells have no value (the range in the header is `nan`).
  - "The data of this heatmap are broken.": the header is right, but the values are broken. The reason is printed on the standard error.
  - "Select the player or the coach whose debug client sends the heatmaps.": the heatmap of the player selected is drawn from the debug clients. [Select the player](#showing-the-debug-client-of-an-agent).
  - "No heatmap has been received from left 7.": no heatmap has been received from the player selected. Check that the debug server is started, that the agent is connected to it, and that it calls `addHeatmap()`.
    A heatmap of too many cells is not sent ([by the debug client](#by-the-debug-client)). If "debug-heatmap" is printed on the standard error, the headers are broken.
  - "No heatmap "evaluation" has been received from left 7.": no heatmap of the name chosen has been received from the player selected (the name chosen for another player is kept). Choose one in the list again.
  - "No cell of "evaluation" of left 7 has a value.": all the cells of all those of the name received have no value.
  - "No heatmap "evaluation" of left 7 in 100.": none of the time of the frame shown has been received. "Keep the last one in the frames without a heatmap" draws the one before it.
  - "No game log is open.": open a game log, or connect to rcssserver.
  - "The heatmaps before 1234 were discarded, because they were more than 1024 MB.": those received were more than the limit in all, and that of the time of the frame shown was discarded ([showing the debug client of an agent](#showing-the-debug-client-of-an-agent)).
  - "The last one is kept: ...": there is none of the time of the frame shown, and the last one before it is drawn.
- Most of the cells are not seen, or are dark: if only some of the cells have very large values, the range of the colors is widened by them,
  and the other cells have the transparent and dark colors near the minimum. Lower the maximum by "Fixed" of "Range of the colors", or change the values in the writer, e.g. to their logarithms.
- The range of the legend is not that of the values in the frame shown: for a file, the range of all the frames is used by default. Choose "The frame shown" of "Range of the colors".
- The colors of a heatmap of a debug log mean different values in different cycles: the range of the colors is that in the header of the cycle. Give the same [range in the header](#the-range-in-the-header) in the writer, or choose "Fixed" of "Range of the colors".
- The numbers of the cells are not shown: check that the line of `#index` is after that of the values, and has the same time and the same grid.
