#!/bin/sh
#
# Check that soccerwindow2 is compiled with -std=c++20 (C++20 without the GNU
# extensions). Used by the CI after configuring.
#
# Usage: check_cxx_standard.sh BUILD_DIR
#
#   BUILD_DIR  a CMake build directory (with CMakeCache.txt) or the top
#              directory of a configured Autotools build (with Makefile)
#
# The last -std= option in the compiler flags must be -std=c++20:
#   CMake:     CXX_FLAGS in each flags.make of soccerwindow2 (the program, the
#              libraries, and the tests). The projects built in the build
#              directory with their own CMakeCache.txt (e.g. distcheck) are
#              skipped.
#   Autotools: the flags in the order of the command lines: CXX, QT_CXXFLAGS
#              (only src/qt, from qmake), and CXXFLAGS, in src/model/Makefile
#              and src/qt/Makefile.
#
# See docs/plan/2026-12-18-00_cxx20-migration.md S1 to S4.
#
# Exit status: 0 = OK, 1 = not -std=c++20, 99 = error.

expected=-std=c++20

# print the last -std= option in the arguments (nothing if there is none)
last_std()
{
    last=
    for flag in "$@"; do
        case "$flag" in
            -std=*) last=$flag ;;
        esac
    done
    echo "$last"
}

# print the value of a variable defined in a Makefile made by configure
makefile_value()
{
    sed -n "s/^$2 = //p" "$1"
}

if [ $# -ne 1 ] || [ ! -d "$1" ]; then
    echo "usage: $0 BUILD_DIR" >&2
    exit 99
fi
build_dir=$(cd "$1" && pwd) || exit 99

status=0

if [ -f "$build_dir/CMakeCache.txt" ]; then
    checked=0
    for flags_file in $(find "$build_dir" -name flags.make | sort); do
        # skip the projects with their own CMakeCache.txt
        root=$(dirname "$flags_file")
        while [ "$root" != "$build_dir" ] && [ ! -f "$root/CMakeCache.txt" ]; do
            root=$(dirname "$root")
        done
        if [ "$root" != "$build_dir" ]; then
            continue
        fi

        flags=$(sed -n 's/^CXX_FLAGS = //p' "$flags_file")
        if [ -z "$flags" ]; then
            continue
        fi
        checked=$((checked + 1))
        # word splitting of $flags is intended
        # shellcheck disable=SC2086
        std=$(last_std $flags)
        if [ "$std" != "$expected" ]; then
            echo "${flags_file#"$build_dir"/}: ${std:-no -std= option} (CXX_FLAGS = $flags)"
            status=1
        fi
    done
    if [ "$checked" -eq 0 ]; then
        echo "no flags.make with CXX_FLAGS in $build_dir (is it configured?)" >&2
        exit 99
    fi
    if [ "$status" -eq 0 ]; then
        echo "CMake: $expected is the last -std= option in $checked flags.make files"
    fi
elif [ -f "$build_dir/src/model/Makefile" ] && [ -f "$build_dir/src/qt/Makefile" ]; then
    for dir in src/model src/qt; do
        makefile=$build_dir/$dir/Makefile
        cxx=$(makefile_value "$makefile" CXX)
        cxxflags=$(makefile_value "$makefile" CXXFLAGS)
        qt_cxxflags=
        if [ "$dir" = src/qt ]; then
            qt_cxxflags=$(makefile_value "$makefile" QT_CXXFLAGS)
        fi
        # shellcheck disable=SC2086
        std=$(last_std $cxx $qt_cxxflags $cxxflags)
        if [ "$std" = "$expected" ]; then
            echo "Autotools: $dir: $expected is the last -std= option (CXX = $cxx)"
        else
            echo "Autotools: $dir: ${std:-no -std= option} (CXX = $cxx, QT_CXXFLAGS = $qt_cxxflags, CXXFLAGS = $cxxflags)"
            status=1
        fi
    done
else
    echo "$build_dir: neither a CMake build directory nor a configured Autotools build" >&2
    exit 99
fi

exit $status
