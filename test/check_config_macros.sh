#!/bin/sh
#
# check_config_macros.sh: check that config.h defines the macros used by the
# sources of soccerwindow2.
#
# Usage: test/check_config_macros.sh <SourceDir> <config.h> [<config.h> ...]
#
# The HAVE_ macros used by the sources (the .h and .cpp files in src/ and
# test/, except src/qt/obsolete/, which is not built) are listed, with whether
# each config.h defines them. config.h is made by CMake (config.h in the build
# directory) or by configure (config.h in the top build directory).
# HAVE_CONFIG_H is not listed, because both builds give it by -DHAVE_CONFIG_H.
#
# Every HAVE_ macro used by the sources must be defined in every config.h,
# except the optional features HAVE_LIBZ and HAVE_QT_WEBSOCKETS, which are only
# listed. A misspelled macro and a macro whose check is missing in
# CMakeLists.txt or configure.ac are reported as errors.
#
# PACKAGE_NAME and VERSION, which the sources also use (e.g. src/qt/main.cpp),
# must be defined in every config.h, with the same value in all of them, so
# that CMake and Autotools build the same name and version.
#
# The CI runs this script after configuring soccerwindow2.
# See docs/plan/2026-12-18-00_cxx20-migration.md S18 and 4.4.
#
# Exit status: 0 if OK, 1 if not, 2 for a usage error.

set -u

optional="HAVE_LIBZ HAVE_QT_WEBSOCKETS"
required_values="PACKAGE_NAME VERSION"

usage()
{
    echo "Usage: $0 <SourceDir> <config.h> [<config.h> ...]" >&2
}

if [ $# -lt 2 ]; then
    usage
    exit 2
fi

src_dir=$1
shift
if [ ! -d "$src_dir/src/model" ] || [ ! -d "$src_dir/src/qt" ]; then
    echo "$src_dir: not the source directory of soccerwindow2 (no src/model or src/qt)" >&2
    exit 2
fi
for config in "$@"; do
    if [ ! -f "$config" ]; then
        echo "$config: no such file" >&2
        exit 2
    fi
done

# the source files (relative to the source directory)
sources()
{
    (cd "$src_dir" \
         && find src test \( -name '*.h' -o -name '*.cpp' \) \
                 -not -path 'src/qt/obsolete/*' -print \
         | sort)
}

# the HAVE_ macros used by the sources
macros=$(sources | (cd "$src_dir" && xargs grep -ohE '\bHAVE_[A-Za-z0-9_]+') \
             | sort -u | grep -vx 'HAVE_CONFIG_H')
if [ -z "$macros" ]; then
    echo "no HAVE_ macros are found in $src_dir/src and $src_dir/test" >&2
    exit 1
fi

# (no loop variable here: the functions of sh share the variables with the caller)
is_optional()
{
    case " $optional " in
        *" $1 "*) return 0 ;;
    esac
    return 1
}

# the files that use the macro (to report an error)
users()
{
    sources | (cd "$src_dir" && xargs grep -lw "$1") | tr '\n' ' '
}

# the value of the macro in config.h (empty if it is not defined)
value_of()
{
    sed -n "s/^#define $1[[:space:]][[:space:]]*//p" "$2" | head -n 1
}

echo "HAVE_ macros used by the sources: $(echo "$macros" | wc -l)"
echo "config.h: $*"

status=0
for m in $macros; do
    line=$(printf '  %-22s' "$m")
    missing=
    for config in "$@"; do
        if grep -qE "^#define $m([[:space:]]|\$)" "$config"; then
            line="$line yes"
        else
            line="$line no"
            missing="$missing $config"
        fi
    done
    if [ -n "$missing" ]; then
        if is_optional "$m"; then
            line="$line (optional)"
        else
            line="$line ERROR: not defined in$missing (used by $(users "$m"))"
            status=1
        fi
    fi
    echo "$line"
done

for m in $required_values; do
    line=$(printf '  %-22s' "$m")
    first=
    differs=no
    missing=
    for config in "$@"; do
        value=$(value_of "$m" "$config")
        if [ -z "$value" ]; then
            line="$line (none)"
            missing="$missing $config"
            continue
        fi
        line="$line $value"
        if [ -z "$first" ]; then
            first=$value
        elif [ "$value" != "$first" ]; then
            differs=yes
        fi
    done
    if [ -n "$missing" ]; then
        line="$line ERROR: not defined in$missing"
        status=1
    elif [ "$differs" = yes ]; then
        line="$line ERROR: the values differ"
        status=1
    fi
    echo "$line"
done

if [ "$status" -eq 0 ]; then
    echo "OK: the macros used by the sources are defined (except the optional ones)"
fi
exit $status
