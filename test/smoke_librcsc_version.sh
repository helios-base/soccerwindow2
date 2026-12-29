#!/bin/sh
#
# Smoke test: the check of the version of librcsc loaded at run time, and
# the version of librcsc printed by --version
# (docs/plan/2026-12-29-00_librcsc-version-check.md 4.1, S7, S8).
#
# Usage: smoke_librcsc_version.sh [/path/to/soccerwindow2 [/path/to/fake_librcsc_version.so]]
#
# The program path is given by the first argument or by the environment
# variable SOCCERWINDOW2. The second argument is the library built from
# test/fake_librcsc_version.cpp, whose rcsc::version() returns 19700101.01.
# The game log test/data/head_v5.rcg (3 frames) is found next to this script.
#
# The test passes when:
#   - --version prints "librcsc Version YYYYMMDD.NN" after the version of
#     soccerwindow2, and no warning, and
#   - with the fake library loaded by LD_PRELOAD (another version of librcsc
#     at run time):
#       - --version prints the warning on the standard error, and the
#         versions of librcsc loaded and used to build, and
#       - the export from the command line prints the warning and continues:
#         it writes the 3 images and exits with status 0.
#
# The cases with the fake library are skipped (and the test passes) if the
# library is not given (make check of Autotools, which does not build it) or
# if the system is not Linux (LD_PRELOAD is of the dynamic linker of Linux).
#
# HOME, XDG_CONFIG_HOME and XDG_RUNTIME_DIR are set to a temporary directory
# so that the user's ~/.soccerwindow2 is neither read nor modified.
#
# Exit status: 0 = pass, 1 = fail, 99 = error (Automake convention).

program="${1:-${SOCCERWINDOW2:-}}"
fake_library="${2:-}"
if [ -z "$program" ]; then
    echo "usage: $0 /path/to/soccerwindow2 [/path/to/fake_librcsc_version.so] (or set SOCCERWINDOW2)" >&2
    exit 99
fi
if [ ! -x "$program" ]; then
    echo "error: $program is not an executable file" >&2
    exit 99
fi
if [ -n "$fake_library" ] && [ ! -f "$fake_library" ]; then
    echo "error: $fake_library is not found" >&2
    exit 99
fi
game_log="$(cd "$(dirname "$0")" && pwd)/data/head_v5.rcg"
if [ ! -f "$game_log" ]; then
    echo "error: $game_log is not found" >&2
    exit 99
fi

tmpdir=$(mktemp -d "${TMPDIR:-/tmp}/sw2-librcsc.XXXXXX") || exit 99
trap 'rm -rf "$tmpdir"' EXIT
trap 'exit 99' HUP INT TERM

HOME="$tmpdir/home"
XDG_CONFIG_HOME="$HOME/.config"
XDG_RUNTIME_DIR="$tmpdir/runtime"
QT_QPA_PLATFORM=offscreen
export HOME XDG_CONFIG_HOME XDG_RUNTIME_DIR QT_QPA_PLATFORM
unset DISPLAY WAYLAND_DISPLAY
mkdir -p "$HOME" && mkdir -m 700 "$XDG_RUNTIME_DIR" || exit 99

result=0

# fail NAME MESSAGE: report a failure with the output of NAME
fail()
{
    echo "FAIL: $1: $2" >&2
    echo "----- stdout of $1 -----" >&2
    cat "$tmpdir/$1.out" >&2
    echo "----- stderr of $1 -----" >&2
    cat "$tmpdir/$1.err" >&2
    result=1
}

# run NAME EXPECTED_STATUS PRELOAD ARGS...: run soccerwindow2 with the
# library PRELOAD (if not empty) in LD_PRELOAD, the output into
# $tmpdir/NAME.out and .err
run()
{
    name="$1"
    expected="$2"
    preload="$3"
    shift 3
    if [ -n "$preload" ]; then
        LD_PRELOAD="$preload" "$program" "$@" > "$tmpdir/$name.out" 2> "$tmpdir/$name.err"
    else
        "$program" "$@" > "$tmpdir/$name.out" 2> "$tmpdir/$name.err"
    fi
    status=$?
    if [ "$status" -ne "$expected" ]; then
        fail "$name" "exited with status $status, not $expected"
    fi
}

# the same librcsc as the header files: --version exits with status 1 after
# printing the versions, as --help does
run version 1 "" --version
if ! grep -q '^soccerwindow2 Version ' "$tmpdir/version.out"; then
    fail version "the version of soccerwindow2 was not printed"
fi
if ! grep -E -q '^librcsc Version [0-9]{8}\.[0-9]{2}$' "$tmpdir/version.out"; then
    fail version "the version of librcsc was not printed alone"
fi
if grep -q 'warning: librcsc' "$tmpdir/version.err"; then
    fail version "a warning of the version of librcsc was printed (is another librcsc in LD_LIBRARY_PATH?)"
fi

if [ -z "$fake_library" ]; then
    echo "SKIP: the cases with another version of librcsc (no fake library given)"
elif [ "$(uname -s)" != "Linux" ]; then
    echo "SKIP: the cases with another version of librcsc (LD_PRELOAD is used only on Linux)"
else
    warning='soccerwindow2: warning: librcsc 19700101.01 is loaded, but soccerwindow2 is built with librcsc '

    run fake_version 1 "$fake_library" --version
    if ! grep -q -F -e "$warning" "$tmpdir/fake_version.err"; then
        fail fake_version "the warning was not printed"
    fi
    # also fails if LD_PRELOAD did not work (the real version is printed)
    if ! grep -q -F -e 'librcsc Version 19700101.01 (soccerwindow2 is built with librcsc ' "$tmpdir/fake_version.out"; then
        fail fake_version "the versions of librcsc loaded and used to build were not printed"
    fi

    # it continues after the warning (D1)
    run fake_export 0 "$fake_library" --export-images "$tmpdir/images" --export-size 320x240 "$game_log"
    listed=$(cd "$tmpdir/images" 2> /dev/null && ls | tr '\n' ' ')
    if [ "$listed" != "image-00000.png image-00001.png image-00002.png " ]; then
        fail fake_export "the files in $tmpdir/images are [$listed]"
    fi
    if ! grep -q -F -e "$warning" "$tmpdir/fake_export.err"; then
        fail fake_export "the warning was not printed"
    fi
fi

if [ "$result" -eq 0 ]; then
    echo "PASS: $program (the version of librcsc)"
fi
exit "$result"
