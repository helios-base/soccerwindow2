#!/usr/bin/env python3
"""Make heatmap_python.txt, the heatmaps read by the tests heatmap_holder and
heatmap_painter, without librcsc (the function heatmap_line() is that of
docs/heatmap.md):

    python3 heatmap_python.py > heatmap_python.txt
"""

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


print('# made by heatmap_python.py: the frames of head_v5.rcg are the cycles 1, 2 and 4')
print()
# the whole game: 4 columns and 2 rows of 10 m x 10 m
print(heatmap_line('*', 'whole', [[0, 1, 2, None], [3, 4, 5, 6]], -40, -20, 10, 10))
# the cycles 1 and 2, but not 4: another area at each cycle
print(heatmap_line('1', 'frame', [[-1, 1]], 10, 10, 5, 5))
print(heatmap_line('2,0', 'frame', [[0.5], [None], [3]], -30, 5, 4, 4))
# numbers as they are
print('* 0 h numbers 3 1 0 0 1 1 -0.5 2 v 2 nan -0.5')
# no value
print(heatmap_line('*', 'empty', [[None, None]], 0, 0, 1, 1))
