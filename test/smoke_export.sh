#!/bin/sh
#
# Smoke test: the export from the command line, without a display
# (docs/plan/2026-11-28-00_frame-export.md 4.5, S14).
#
# Usage: smoke_export.sh [/path/to/soccerwindow2]
#
# The program path is given by the first argument or by the environment
# variable SOCCERWINDOW2. The game log test/data/head_v5.rcg (3 frames) is
# found next to this script.
#
# The test passes when:
#   - --export-images writes the 3 images and exits with status 0,
#   - two ranges (--export-range given twice, also as --name=value) are
#     written each in its own directory, by --export-image-prefix and
#     --export-image-format,
#   - a heatmap (--heatmap-file and --heatmap) is drawn in the images,
#   - an option of the export without --export-video or --export-images,
#     and an unknown name of the colors of the heatmaps
#     (--heatmap-colors), exit with status 1 and tell why on the standard
#     error,
#   - ~/.soccerwindow2 is not written, and
#   - the settings of the heatmaps in ~/.soccerwindow2 are used, except for
#     those given by the options (docs/plan/2026-12-25-00_heatmap.md D7, S25).
#
# soccerwindow2 itself chooses the offscreen platform for the export: the
# test runs it without DISPLAY, WAYLAND_DISPLAY and QT_QPA_PLATFORM.
# HOME, XDG_CONFIG_HOME and XDG_RUNTIME_DIR are set to a temporary directory
# so that the user's ~/.soccerwindow2 is neither read nor modified.
#
# Exit status: 0 = pass, 1 = fail, 99 = error (Automake convention).

program="${1:-${SOCCERWINDOW2:-}}"
if [ -z "$program" ]; then
    echo "usage: $0 /path/to/soccerwindow2 (or set SOCCERWINDOW2)" >&2
    exit 99
fi
if [ ! -x "$program" ]; then
    echo "error: $program is not an executable file" >&2
    exit 99
fi
game_log="$(cd "$(dirname "$0")" && pwd)/data/head_v5.rcg"
if [ ! -f "$game_log" ]; then
    echo "error: $game_log is not found" >&2
    exit 99
fi

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/sw2-export.XXXXXX") || exit 99
trap 'rm -rf "$tmpdir"' EXIT
trap 'exit 99' HUP INT TERM

HOME="$tmpdir/home"
XDG_CONFIG_HOME="$HOME/.config"
XDG_RUNTIME_DIR="$tmpdir/runtime"
export HOME XDG_CONFIG_HOME XDG_RUNTIME_DIR
unset DISPLAY WAYLAND_DISPLAY QT_QPA_PLATFORM
mkdir -p "$HOME" && mkdir -m 700 "$XDG_RUNTIME_DIR" || exit 99

result=0

# run NAME EXPECTED_STATUS ARGS...: the output into $tmpdir/NAME.out and .err
run()
{
    name="$1"
    expected="$2"
    shift 2
    "$program" "$@" > "$tmpdir/$name.out" 2> "$tmpdir/$name.err"
    status=$?
    if [ "$status" -ne "$expected" ]; then
        echo "FAIL: $name: exited with status $status, not $expected" >&2
        echo "----- stderr of $name -----" >&2
        cat "$tmpdir/$name.err" >&2
        result=1
    fi
}

# expect_files NAME DIR FILES...: DIR has just these files
expect_files()
{
    name="$1"
    dir="$2"
    shift 2
    listed=$(cd "$dir" 2> /dev/null && ls | tr '\n' ' ')
    if [ "$listed" != "$* " ]; then
        echo "FAIL: $name: the files in $dir are [$listed], not [$* ]" >&2
        result=1
    fi
}

run images 0 --export-images "$tmpdir/images" --export-size 320x240 "$game_log"
expect_files images "$tmpdir/images" image-00000.png image-00001.png image-00002.png

# the cycles 1, 2 and 4: -1 is the first frame, 2- the last two
run ranges 0 --export-images "$tmpdir/ranges" --export-range=-1 --export-range 2- \
    --export-image-prefix shot- --export-image-format jpg --export-size 320x240 "$game_log"
expect_files ranges "$tmpdir/ranges" -1 2-
expect_files ranges "$tmpdir/ranges/-1" shot-00000.jpg
expect_files ranges "$tmpdir/ranges/2-" shot-00000.jpg shot-00001.jpg

# a heatmap in the images: the first image differs from that without it
heatmaps="$(dirname "$game_log")/heatmap_python.txt"
run heatmap 0 --export-images "$tmpdir/heatmap" --export-size 320x240 \
    --heatmap-file "$heatmaps" --heatmap frame "$game_log"
expect_files heatmap "$tmpdir/heatmap" image-00000.png image-00001.png image-00002.png
if cmp -s "$tmpdir/images/image-00000.png" "$tmpdir/heatmap/image-00000.png"; then
    echo "FAIL: heatmap: the image is the same as that without the heatmap" >&2
    result=1
fi

run wrong 1 --export-fps 30 "$game_log"
if ! grep -q 'soccerwindow2: --export-fps is an option of the export' "$tmpdir/wrong.err"; then
    echo "FAIL: wrong: the reason was not told" >&2
    cat "$tmpdir/wrong.err" >&2
    result=1
fi

run wrong_colors 1 --export-images "$tmpdir/wrong_colors" --heatmap-file "$heatmaps" --heatmap-colors blue "$game_log"
if ! grep -q -e '--heatmap-colors blue: ' "$tmpdir/wrong_colors.err"; then
    echo "FAIL: wrong_colors: the reason was not told" >&2
    cat "$tmpdir/wrong_colors.err" >&2
    result=1
fi

if [ -e "$HOME/.soccerwindow2" ]; then
    echo "FAIL: ~/.soccerwindow2 was written" >&2
    result=1
fi

# expect_same NAME yes|no: whether the first image of NAME is that of heatmap
expect_same()
{
    if cmp -s "$tmpdir/heatmap/image-00000.png" "$tmpdir/$1/image-00000.png"; then same=yes; else same=no; fi
    if [ "$same" != "$2" ]; then
        echo "FAIL: $1: the image is the same as that of the default settings: $same, not $2" >&2
        result=1
    fi
}

# the settings saved by the window of the heatmaps, and the options that
# overwrite them by the default values
printf '[HeatmapFile]\ncolors=thermo\nopacity=0.3\n' > "$HOME/.soccerwindow2"
cp "$HOME/.soccerwindow2" "$tmpdir/settings"
run saved 0 --export-images "$tmpdir/saved" --export-size 320x240 \
    --heatmap-file "$heatmaps" --heatmap frame "$game_log"
expect_same saved no
run options 0 --export-images "$tmpdir/options" --export-size 320x240 \
    --heatmap-file "$heatmaps" --heatmap frame --heatmap-colors inferno --heatmap-opacity 0.8 "$game_log"
expect_same options yes
if ! cmp -s "$tmpdir/settings" "$HOME/.soccerwindow2"; then
    echo "FAIL: ~/.soccerwindow2 was changed" >&2
    result=1
fi

if [ "$result" -eq 0 ]; then
    echo "PASS: $program --export-images"
fi
exit "$result"
