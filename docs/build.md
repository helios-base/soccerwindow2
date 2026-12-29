# Building soccerwindow2

This document describes how to build, test, install, and package soccerwindow2 in detail.
For a quick start, see [README.md](../README.md).

- [Requirements](#requirements)
- [Installing the dependencies on Ubuntu](#installing-the-dependencies-on-ubuntu)
- [Building with CMake (recommended)](#building-with-cmake-recommended)
- [Running the tests](#running-the-tests)
- [Creating the source tarball](#creating-the-source-tarball)
- [Building with Autotools](#building-with-autotools)
- [How game logs are read](#how-game-logs-are-read)
- [Starting soccerwindow2 from the desktop](#starting-soccerwindow2-from-the-desktop)
- [The library path of librcsc (RPATH)](#the-library-path-of-librcsc-rpath)
- [Notes](#notes)

## Requirements

| Software | Version | Note |
|---|---|---|
| C++ compiler | C++20 | GCC or Clang. Both CMake and Autotools compile soccerwindow2 with `-std=c++20` (without the GNU extensions; see [Checking the C++ standard](#checking-the-c-standard)). The header files of librcsc require C++20 since its migration to C++20 (2026-12-19) |
| Qt | 5.15 or later, or 6.2 or later | Core, Gui, Widgets, Network (and Test for the tests) |
| Qt WebSockets | the same version as Qt | optional, for the WebSocket connection to rcssserver |
| CMake | 3.16 or later | for the CMake build (recommended) |
| Autoconf / Automake | | for the Autotools build |
| librcsc | 20261229.01 or later | https://github.com/helios-base/librcsc (the `develop` branch is the latest). Both builds check the version (see [How librcsc is found](#how-librcsc-is-found)) |
| zlib | | optional, to save game logs in gzip (gzip game logs are read by librcsc; see [How game logs are read](#how-game-logs-are-read)) |
| libdeflate | | optional, for librcsc to read gzip game logs faster (see [How game logs are read](#how-game-logs-are-read)) |
| ffmpeg | | optional, at run time: the videos of "File > Export Images / Video" ([export.md](export.md)), run as a program (`ffmpeg` on Ubuntu), with libx264 for H.264. The test of the videos (`ffmpeg_sink`) uses it if it is installed |

soccerwindow2 is tested by GitHub Actions on Ubuntu 24.04 (GCC 13.3, Qt 5.15.13 / 6.4.2) and Ubuntu 26.04 (GCC 15.2, Qt 5.15.18 / 6.10.2)
with both CMake and Autotools. The minimum versions above (e.g. Qt 5.15 and 6.2) are not tested.

## Installing the dependencies on Ubuntu

The following commands are for Ubuntu 24.04 and 26.04.
Install the common packages first:

```
sudo apt update
sudo apt install build-essential cmake autoconf automake libtool zlib1g-dev libdeflate-dev
```

Install `libdeflate-dev` before building librcsc, so that librcsc uses it to read gzip game logs faster
(see [How game logs are read](#how-game-logs-are-read)).

Then install Qt6 or Qt5 (you can install both and choose one when you build soccerwindow2).

Qt6:
```
sudo apt install qt6-base-dev qt6-base-dev-tools qmake6 libgl-dev libglx-dev libopengl-dev
sudo apt install qt6-websockets-dev      # optional
```

Qt5:
```
sudo apt install qtbase5-dev qtbase5-dev-tools qt5-qmake
sudo apt install libqt5websockets5-dev   # optional
```

To export videos ("File > Export Images / Video"; see [export.md](export.md)), install ffmpeg (it is run as a program, not linked):
```
sudo apt install ffmpeg                  # optional
```

`qmake6` / `qt5-qmake` are needed only for the Autotools build.
Qt WebSockets is needed only to connect to rcssserver over WebSocket.
Without it, soccerwindow2 is built without the WebSocket connection (UDP and TCP can be used),
and CMake and configure show a warning.

### librcsc

Build and install librcsc by following its README.
For example, its CMake build installs librcsc into `~/.local` by default:

```
sudo apt install libboost-dev   # librcsc needs the Boost headers (see its README for the other packages)
git clone -b develop https://github.com/helios-base/librcsc.git
cd librcsc
./cmake-helper.sh build
./cmake-helper.sh install
```

soccerwindow2 looks for librcsc in `~/.local` and `~/local` by default (in this order),
so librcsc installed into either of them by CMake or Autotools is found without any setting.
See [How librcsc is found](#how-librcsc-is-found) for the details of the CMake build.

## Building with CMake (recommended)

### cmake-helper.sh

`cmake-helper.sh` in the top directory runs the frequently used CMake commands.
It prints each command before running it, so you can also learn the actual cmake commands.
It can be run from any directory; it always works in the top directory of soccerwindow2.

```
./cmake-helper.sh build        # configure (if needed) and build
./cmake-helper.sh test         # build and run the tests
./cmake-helper.sh run          # build and run soccerwindow2
./cmake-helper.sh run -- -c    # build and run soccerwindow2 with options (e.g. connect to rcssserver)
./cmake-helper.sh install      # build and install (into ~/.local by default)
./cmake-helper.sh uninstall    # remove the installed files
./cmake-helper.sh help         # show the usage
```

The second argument selects the Qt version and the build directory:

| Argument | Qt | Build directory |
|---|---|---|
| `auto` (default) | Qt6 if available, otherwise Qt5 | `build` |
| `qt6` | Qt6 | `build-qt6` |
| `qt5` | Qt5 | `build-qt5` |

For example, `./cmake-helper.sh build qt5` builds soccerwindow2 with Qt5 in `build-qt5`.

All the commands:

| Command | What it does | The main cmake command (for `qt6`) |
|---|---|---|
| `configure [QT]` | (re)configure the build directory | `cmake -S . -B build-qt6 -DSOCCERWINDOW2_QT_VERSION=6` |
| `build [QT]` | configure (if needed) and build | `cmake --build build-qt6 --parallel JOBS` |
| `test [QT]` | build and run the tests | `cd build-qt6 && ctest --output-on-failure` |
| `run [QT] [-- ARGS...]` | build and run soccerwindow2 | `build-qt6/soccerwindow2 ARGS...` |
| `install [QT] [--prefix DIR]` | build and install | `cmake --install build-qt6 [--prefix DIR]` |
| `uninstall [QT]` | remove the files installed from the build directory | `cmake --build build-qt6 --target uninstall` |
| `dist [QT]` | create the source tarball | `cmake --build build-qt6 --target dist` |
| `distcheck [QT]` | create and check the source tarball | `cmake --build build-qt6 --target distcheck` |
| `clean [QT\|all]` | remove the build directory | `rm -rf build-qt6` |
| `help` | show the usage | |

Environment variables:

- `CMAKE_ARGS`: additional options for configure. Configure is run again when it is set. For example:
  ```
  CMAKE_ARGS="-DLIBRCSC_INSTALL_DIR=/opt/librcsc" ./cmake-helper.sh build
  ```
- `JOBS`: the number of parallel build jobs (default: the number of CPUs).

`clean` removes only the build directories that contain `CMakeCache.txt`.

### Using cmake directly

```
cmake -S . -B build
cmake --build build --parallel
cmake --install build
```

The executable is created as `build/soccerwindow2`.

Configure options (`cmake -S . -B build -D<option>=<value>`):

| Option | Default | Description |
|---|---|---|
| `SOCCERWINDOW2_QT_VERSION` | `AUTO` | `AUTO` (Qt6 if available, otherwise Qt5), `5`, or `6` |
| `LIBRCSC_INSTALL_DIR` | `~/.local;~/local` | where librcsc is installed (the environment variable `LIBRCSC_PREFIX` is also searched; see [How librcsc is found](#how-librcsc-is-found)) |
| `CMAKE_INSTALL_PREFIX` | `~/.local` | the installation directory |
| `CMAKE_BUILD_TYPE` | `Release` | the build type |
| `BUILD_TESTING` | `ON` | build the tests |
| `ENABLE_WEBSOCKET` | `ON` | use Qt WebSockets for the WebSocket connection to rcssserver if it is found (`OFF`: build without it) |
| `SOCCERWINDOW2_DIST_DIR` | the top source directory | where the `dist` target creates the source tarball |

If Qt is installed in an unusual location, add it to `CMAKE_PREFIX_PATH`
(e.g. `-DCMAKE_PREFIX_PATH=/opt/Qt/6.5.3/gcc_64`).

The installed executable records the library path of librcsc (RPATH), so `LD_LIBRARY_PATH` is not needed
(see [The library path of librcsc (RPATH)](#the-library-path-of-librcsc-rpath)).

### How librcsc is found

The CMake build looks for librcsc in the following order:

1. `librcscConfig.cmake` (in `PREFIX/lib/cmake/librcsc/`), which is installed by the CMake build of librcsc.
   It is searched in the directories of `LIBRCSC_INSTALL_DIR` (default: `~/.local;~/local`) and the environment variable `LIBRCSC_PREFIX`,
   and in the places given explicitly by `librcsc_DIR`, `librcsc_ROOT`, or `CMAKE_PREFIX_PATH`.
   The other places (e.g. the system directories) are not searched for it.
2. The header files and the library, by `cmake/FindLibrcsc.cmake`.
   This is for librcsc installed by Autotools, which does not install `librcscConfig.cmake`.
   They are searched in the same directories, and then in the system directories.

The configuration shows which one is used, for example:

```
-- Found librcsc 20261229.01 by librcscConfig.cmake:
--   librcsc_DIR=/home/user/.local/lib/cmake/librcsc
--   library: /home/user/.local/lib/librcsc.so.20.0.0
--   include directory: /home/user/.local/include
```

or `Found librcsc 20261229.01 by cmake/FindLibrcsc.cmake (without librcscConfig.cmake):`.

librcsc 20261229.01 or later is required. The configuration stops if the librcsc found is older, for example:

```
Could NOT find Librcsc: Found unsuitable version "20261227.01", but
required is at least "20261229.01" (found
/home/user/.local/lib/librcsc.so)
```

The version is `0` for a librcsc older than 20261225.01, which does not have the version in its header files.
Update librcsc in that case ([librcsc](#librcsc)). `configure` of the Autotools build checks the same version.

- `librcscConfig.cmake` is preferred to librcsc without it.
  For example, if librcsc is installed into `~/.local` by Autotools and into `~/local` by CMake, the one in `~/local` is used.
  To use a specific librcsc, give its directory by `-DLIBRCSC_INSTALL_DIR=DIR` (only `DIR` is searched for `librcscConfig.cmake`),
  or `librcscConfig.cmake` by `-Dlibrcsc_DIR=DIR/lib/cmake/librcsc`.
- `-DCMAKE_DISABLE_FIND_PACKAGE_librcsc=ON` disables `librcscConfig.cmake`, and `cmake/FindLibrcsc.cmake` is used.
- `distcheck` uses librcsc in the same way as the build directory where it is run.

### Installing and uninstalling

`cmake --install build` (or `./cmake-helper.sh install`) installs the following files:

- `PREFIX/bin/soccerwindow2`
- `PREFIX/bin/sswindow2` (a script that runs `soccerwindow2 -c -d`)
- `PREFIX/share/icons/hicolor/SIZExSIZE/apps/soccerwindow2.png` (SIZE: 16, 32, 48, 64, 128, 256) and
  `PREFIX/share/icons/hicolor/scalable/apps/soccerwindow2.svg`: the application icon in the hicolor icon theme of freedesktop.org
- `PREFIX/share/applications/soccerwindow2.desktop`: the desktop entry, with which the desktop environments can find and start soccerwindow2
  (see [Starting soccerwindow2 from the desktop](#starting-soccerwindow2-from-the-desktop)).
  Its `Exec` has the absolute path of `PREFIX/bin/soccerwindow2`, which is determined at the installation
  (`--prefix` of `cmake --install` is used, and `DESTDIR` is not included).

The default installation directory was `~/local` before. A build directory configured before keeps it in the cache.
To move to `~/.local`, uninstall the files with that build directory, and create the build directory again:

```
./cmake-helper.sh uninstall    # remove the files installed into ~/local
./cmake-helper.sh clean
./cmake-helper.sh install      # install into ~/.local
```

Alternatively, give the installation directory explicitly by `-DCMAKE_INSTALL_PREFIX=$HOME/.local`.

To uninstall, run the `uninstall` target (or `./cmake-helper.sh uninstall`):

```
cmake --build build --target uninstall
```

It removes the files listed in `install_manifest.txt`, which is created in the build directory by the install.
The directories (e.g. `PREFIX/bin` and `PREFIX/share/icons/hicolor/...`) are not removed.
Run it with the same build directory that was used for the install.

## Running the tests

```
./cmake-helper.sh test       # CMake
cd build && ctest --output-on-failure    # CMake (ctest --test-dir build ... with CMake 3.20 or later)
make check                   # Autotools (the smoke tests and the icon check)
```

The tests are:

- `soccerwindow2_help` (CMake and Autotools): starts soccerwindow2 with `--help` and checks that no signal/slot connection error occurs.
- `soccerwindow2_export` (CMake and Autotools): exports `test/data/head_v5.rcg` from the command line (`--export-images`, with one range and two ranges)
  without a display, and checks the images, those with a heatmap (with the default settings, those saved in `~/.soccerwindow2`, and the options),
  the exit status of a wrong option, and that `~/.soccerwindow2` is not written.
- `soccerwindow2_librcsc_version` (CMake and Autotools): checks that `--version` prints the version of librcsc,
  and, only in the CMake build on Linux, that soccerwindow2 warns and continues when another version of librcsc is loaded at run time
  (see [The library path of librcsc (RPATH)](#the-library-path-of-librcsc-rpath)).
  The other version is made by loading a small library, whose `rcsc::version()` returns another version (`test/fake_librcsc_version.cpp`), by `LD_PRELOAD`.
  It fails if `LD_LIBRARY_PATH` has the directory of a librcsc other than that used to build soccerwindow2.
- `library_version_check` (CMake only, with Qt Test): checks the warning when another version of librcsc is loaded and its dialog.
- `check_icons` (CMake and Autotools): checks the icon files in `icons/` (see [icons.en.md](icons.en.md)). Inkscape is not needed.
- `check_desktop_entry` (CMake and Autotools): checks the desktop entry with `desktop-file-validate` (skipped if it is not installed).
- `gui_smoke` (CMake only, with Qt Test): opens the main window and the other windows and dialogs, and checks the signal/slot connections, the main shortcut keys, the color schemes, the icons, the tool buttons, the colors saved in the settings file, and the "Connect to ..." dialog.
- `message_splitter`, `monitor_transport`, `monitor_client` (CMake only, with Qt Test): check the connection to rcssserver
  (the transports of UDP, TCP, and WebSocket, and the monitor client) with fake servers in the test programs.
- `connect_dialog` (CMake only, with Qt Test): checks the "Connect to ..." dialog.
- `rcg_loading` (CMake only, with Qt Test): opens the small game logs in `test/data/` (the text format of version 5 and 6, and the JSON format),
  uncompressed and in gzip, and checks the frames. It also checks that a file that does not exist, a directory, and a broken gzip file
  are failures and do not clear the data already loaded.
  The gzip cases are skipped if soccerwindow2 is built without zlib (the test creates the gzip files with zlib).
- `field_canvas_render`, `export_timing`, `export_range`, `export_range_list`, `image_sequence_sink`, `export_dialog`, `log_player_slider`
  (CMake only, with Qt Test): check the export of images (`docs/plan/2026-11-28-00_frame-export.md`): the frames drawn into images
  as the field view draws them, "Save Image of This Frame", the timing and the ranges of the export, the image files,
  the export dialog and its presets, and the marks on the slider.
- `ffmpeg_sink` (CMake only, with Qt Test): checks the videos by ffmpeg with fake ffmpeg scripts, and with the real ffmpeg and ffprobe
  if they are installed (skipped otherwise). With the environment variable `SOCCERWINDOW2_REQUIRE_FFMPEG=1`, a missing ffmpeg is a failure,
  as in the CMake Qt6 jobs of the CI, which install ffmpeg.
- `export_batch` (CMake only, with Qt Test): checks the export from the command line: the options, the ranges (the goals and the parts of the game),
  the images, the videos with a fake ffmpeg, and the failures and their reasons.
- `formation_edit_history`, `formation_editor_window` (CMake only, with Qt Test): check Undo and Redo of the formation editor
  (`docs/plan/2026-11-28-01_formation-editor-undo.md`) with `test/data/formation_undo.conf`: the history, the edits of the training data
  and the roles undone and redone (including the model and the state on the field), the failed edits that change nothing,
  the check of the changes to save, the operations on the field (drags, the ball moved by the right button and merged, ReverseY),
  the Undo and Redo items and keys of the window (also in another window), the data list (the column widths, the drop position,
  the index column not edited), and the save prompt cancelled.
- `formation_contents`, `formation_revision_store`, `formation_revision_tracker`, `formation_revision_window` (CMake only, with Qt Test):
  check the revision history of the formation editor (`docs/plan/2026-11-30-00_formation-revision-history.md`) with copies of
  `test/data/formation_undo.conf`: the canonical text of the contents of a formation (the same text for the same contents),
  the summary of the changes between two contents, the store of the revisions (the IDs, the metadata and the notes as files,
  the files that cannot be used, two histories merged, the export), the revisions recorded when a file is opened and saved
  (the contents changed outside, the saves without a change, the changes continued, Save As), and the saves of the window
  with the memo dialog (cancelled, at close, the history that cannot be written).
- `agent_id` (CMake only, with Qt Test): checks the order of `AgentID` (the side, then the number) by all its comparison operators
  and in `std::map`.
- `action_sequence_selector` (CMake only, with Qt Test): checks "Save CLICK Rank" of the action sequence selector with "1:nRandom":
  for each clicked item, the given number of the items not clicked are written.
- `debug_server` (CMake only, with Qt Test): sends messages of up to 65507 bytes (the limit of UDP over IPv4) to the debug server
  over UDP in the test program, and checks that they are read to the end. It also checks the errors printed for broken messages,
  the formats of `time` and `hear`, and that a heatmap of 65506 bytes (`debug-heatmap`) is received with the main message of the same time.
- `debug_log` (CMake only, with Qt Test): checks that the debug log files are read to the end of each cycle after lines longer than 8192 bytes,
  and that the lines of the heatmaps (the type `h`) are read into the data of the cycle with their headers checked (broken ones are skipped).
  It also checks that "Clear data" removes the cycle read, and that opening the log again keeps it.
- `heatmap_holder` (CMake only, with Qt Test): checks the reading of the files of heatmaps ([heatmap.en.md](heatmap.en.md)): a file made by the
  standard library of Python (`test/data/heatmap_python.txt`, made by `heatmap_python.py`), the times, the last heatmap before a time,
  the numbers of the cells, the broken lines, the files that cannot be used, and gzip.
- `heatmap_painter` (CMake only, with Qt Test): draws the heatmaps on the field and checks the colors of the pixels: the positions of the cells
  (with the sides reversed, zoomed, and rotated), the cells not drawn, the heatmap of each frame, the ranges of the colors, the smooth colors,
  the legend, the border of the grid, the texts in the cells, and that the lines are not hidden.
  The heatmaps in the debug logs of the agents are checked for both sides, only in the frame of the cycle read, with the buttons of the levels,
  with the range in the header, after the logs were cleared, and together with that of a file (the order of the drawing, the options of each of them, and the legends).
  The heatmaps of the debug clients (opened from `.dcl` files) are checked for the players and the coaches of both sides, in each frame
  with the ranges and the last one kept, before the kick-off, and together with those of a file and of a debug log.
  It also checks the text of a cell for the status bar, "File > Open Heatmap..." and `--heatmap-file`.
- `heatmap_window` (CMake only, with Qt Test): checks "View > Heatmap...": the choice of the heatmap, each option, the fixed range and its errors,
  the settings saved in `~/.soccerwindow2` and read again (not those of the command line), the value in the status bar at the mouse,
  the debug logs read by the window of the debug messages (the texts of why nothing is drawn, the synchronization, the levels and "Clear data"),
  the heatmaps of the debug clients (the texts of why nothing is drawn, the frames followed, the heatmaps received while the window is open,
  and "File > Open debug view" in the main window), and that a change in one of the three tabs does not change the others.
- `debug_client_heatmap` (CMake only, with Qt Test): checks the heatmaps received from the debug clients (`debug-heatmap`): the messages
  with and without the main message, the broken ones and the errors printed, the numbers of the cells, the name chosen first,
  "Save debug view" and "Open debug view", the data cleared, the limit of the memory (the oldest ones discarded down to 90 % of it),
  the illegal agents, and the time searched before the kick-off.
- `debug_log_painter` (CMake only, with Qt Test): draws the circles and the rectangles of a debug log, filled and not filled,
  for an agent of each side with and without "View > Reverse Side", and checks by the pixels that they are at their places also when the field is rotated.
- `debug_message_window` (CMake only, with Qt Test): opens the window of "Debug Message" in a frame whose time is not in the debug log, and checks
  that the log is kept when no command of the offline client is chosen (also by "Synchronize with Field"), and that the log is removed before
  the command is run and the log made by the command is read (a shell script in a temporary directory is used as the command).
- `formation_editor_capture` (CMake only): runs `capture_formation_editor`, which takes the screenshots of the manual of the formation editor
  ([formation-editor.en.md](formation-editor.en.md)), with `test/data/formation_undo.conf`, so that it keeps working.
- `monitor_client_live` (CMake only, with Qt Test): connects to a real rcssserver over UDP, TCP, and WebSocket
  (see [Testing the connection with rcssserver](#testing-the-connection-with-rcssserver)).
  It is skipped unless the environment variable `RCSSSERVER` is set.

No display is needed: the tests use the offscreen platform.
They also use a temporary home directory, so `~/.soccerwindow2` is neither read nor modified.
To see the windows of the GUI test, run it directly with the `-platform` option:

```
build/test/test_gui_smoke -platform xcb
```

### Checking the C++ standard

`test/check_cxx_standard.sh` checks that soccerwindow2 is compiled with `-std=c++20` (C++20 without the GNU extensions):
the last `-std=` option in the compiler flags must be `-std=c++20`.
Give it a CMake build directory, or the top directory of an Autotools build after `configure`.
The CI runs it after configuring.

```
test/check_cxx_standard.sh build-qt6   # CMake: CXX_FLAGS in each flags.make
test/check_cxx_standard.sh .           # Autotools: CXX, QT_CXXFLAGS (from qmake), and CXXFLAGS in src/model/Makefile and src/qt/Makefile
```

With Autotools, `configure` adds `-std=c++20` to `CXX`, and removes the `-std=` options from the compiler flags of Qt given by qmake,
which come after `CXX` in the command lines.

### Checking the macros of config.h

`test/check_config_macros.sh` checks that `config.h` defines the macros used by the sources,
so that a check removed by mistake from `CMakeLists.txt` or `configure.ac`, or a misspelled macro, is found.
Give it the source directory and one or more `config.h` (of CMake or Autotools).
The CI runs it after configuring.

```
test/check_config_macros.sh . build-qt6/config.h config.h   # the CMake and Autotools builds
```

It lists the `HAVE_` macros used by the sources in `src/` and `test/` with whether each `config.h` defines them.
The optional features `HAVE_LIBZ` and `HAVE_QT_WEBSOCKETS` are only listed; the other macros must be defined.
`PACKAGE_NAME` and `VERSION` must be defined with the same value in all the given `config.h`.
The exit status is 0 if OK, 1 if not, and 2 for a usage error.

### Testing the connection with rcssserver

`monitor_client_live` starts rcssserver and connects to it with the monitor client of soccerwindow2.
It runs only when the environment variable `RCSSSERVER` is set to the path of rcssserver
(the `develop` branch, which supports TCP and WebSocket), so it is skipped in the CI:

```
RCSSSERVER=/path/to/rcssserver ctest --test-dir build -R monitor_client_live --output-on-failure
```

rcssserver is started with a temporary configuration directory (`RCSS_CONF_DIR`, so `~/.rcssserver` is not used)
and the ports 16000 (UDP), 16100 (TCP), and 16180 (WebSocket), so it does not interfere with another rcssserver.
For each transport and protocol version, the test checks that the client connects, receives the frames,
sends a command, and leaves the server. The WebSocket transport is tested only in a build with Qt WebSockets.

## Creating the source tarball

```
./cmake-helper.sh dist          # or: cmake --build build --target dist
./cmake-helper.sh distcheck     # or: cmake --build build --target distcheck
```

- `dist` creates `soccerwindow2-YYYYMMDD.tar.gz` in the top source directory, where YYYYMMDD is the commit date of HEAD.
  The tarball is extracted to the `soccerwindow2/` directory.
- The tarball is created from the committed files of HEAD by `git archive`, so git and a git working tree are required.
  Uncommitted changes are not included (a warning is shown).
- The development files and the unused files (e.g. the old icons in `icons/legacy/`) are excluded by `export-ignore` in `.gitattributes`.
- `distcheck` creates the tarball, extracts it in `<build directory>/distcheck`, makes the sources read-only,
  and checks that it can be configured, built, tested, installed, and uninstalled (no file must be left).
  The working directory is removed if all the checks pass, and is left for inspection if a check fails.
- The output directory can be changed by `-DSOCCERWINDOW2_DIST_DIR=<dir>`.

The tarball does not contain the files generated by Autotools (e.g. `configure`).
To build it with Autotools, run `./bootstrap` first.

## Building with Autotools

```
./bootstrap
./configure
make
make check
make install
```

The executable is created as `src/qt/soccerwindow2`.
`configure` needs only the C++ compiler (soccerwindow2 has no C sources; no C compiler is needed).
The default installation directory is `/usr/local`; change it by `--prefix=DIR` (e.g. `--prefix=$HOME/.local`, as `reconfig.sh` does).
`make install` installs the same files as the CMake build, including the application icon and the desktop entry.

Configure options and variables:

| Option / variable | Description |
|---|---|
| `--with-qt=auto\|5\|6` | the Qt version (default: `auto`, Qt6 if available) |
| `--with-librcsc=PREFIX` | where librcsc is installed (by default, `~/.local`, `~/local`, `/opt/local`, `/usr/local`, and `/usr` are searched in this order) |
| `--prefix=DIR` | the installation directory |
| `QMAKE=...` | the qmake command to use (e.g. `QMAKE=qmake6`) |
| `QT_MOC=...` | the moc command to use |
| `QT_RCC=...` | the rcc command to use |
| `--disable-rpath` | do not embed the library path of librcsc in the executable (see [The library path of librcsc (RPATH)](#the-library-path-of-librcsc-rpath)) |
| `--disable-websocket` | do not use Qt WebSockets (build without the WebSocket connection to rcssserver). By default, it is used if it is found |

The Qt5 qmake of Ubuntu (`/usr/bin/qmake`) is managed by qtchooser.
If Qt5 is not selected, set `QT_SELECT=qt5`.

`configure` shows the directory where librcsc is found (`checking for the installation directory of librcsc... DIR`),
and stops if it is older than required (`checking whether librcsc is 20261229.01 or later... no`).
It embeds the library path of librcsc in the executable (RPATH) and shows it
(`checking for the library path of librcsc to embed (RPATH)... DIR/lib`), so `LD_LIBRARY_PATH` is not needed.
`make check` runs the tests without adding librcsc to `LD_LIBRARY_PATH` in that case.

Other targets:

- `make uninstall`: uninstall
- `make dist` / `make distcheck`: create / check the source tarball of the Autotools build (`soccerwindow2-2026.tar.gz`)

## How game logs are read

soccerwindow2 reads the whole game log (rcg) into memory by `rcsc::gzread_file()` of librcsc, and parses it there.
A gzip file is decompressed by librcsc: with libdeflate if librcsc is built with it, and with zlib otherwise.
If librcsc is built with neither, gzip game logs cannot be read.
Install libdeflate (`libdeflate-dev` on Ubuntu) before building librcsc, so that librcsc uses it.

For example, the time to open game logs (`RCG parser elapsed time` printed by `soccerwindow2 -l`) is as follows
(CMake Release, 2026-11-25). Until 2026-11-25, soccerwindow2 read game logs through `rcsc::gzifstream`.

| Game log | Size (decompressed) | librcsc with libdeflate | librcsc with zlib only | `rcsc::gzifstream` (until 2026-11-25) |
|---|---|---|---|---|
| JSON, gzip | 53.6 MB | 64–72 ms | 110–111 ms | 142–154 ms |
| text version 5, gzip | 28.7 MB | 58–59 ms | 92–96 ms | 114–125 ms |
| text version 6, gzip | 22.3 MB | 40–49 ms | 58–76 ms | 74–97 ms |

## Starting soccerwindow2 from the desktop

The desktop environments (e.g. GNOME) find `PREFIX/share/applications/soccerwindow2.desktop`
when `PREFIX/share` is one of the directories that they search:
`~/.local/share` (the default of the CMake build) and the directories in `XDG_DATA_DIRS`
(usually `/usr/local/share` (the default of the Autotools build) and `/usr/share`).

- Search "soccerwindow2" (or "RoboCup") in the Activities of GNOME, and start it.
- Right-click the icon and choose "Connect to the Server" to start it in the same way as `sswindow2` (`soccerwindow2 -c -d`).
- If it does not appear just after the installation, log out and log in again.
- With another installation directory (e.g. `~/local`), the desktop environments do not find it
  unless `PREFIX/share` is added to `XDG_DATA_DIRS`.

`Exec` of the desktop entry has the absolute path of the executable, so `PREFIX/bin` does not need to be in `PATH`.
To start soccerwindow2 by typing `soccerwindow2` in a terminal, `PREFIX/bin` must be in `PATH`.
On Ubuntu, `~/.profile` adds `~/.local/bin` to `PATH` at the login if the directory exists,
so log in again after the first installation into `~/.local`.

## The library path of librcsc (RPATH)

Both the CMake build and the Autotools build embed the library path of librcsc in the executable (RPATH),
so soccerwindow2 starts without `LD_LIBRARY_PATH`, also from the desktop.
Because the path is absolute, build soccerwindow2 again after moving librcsc (e.g. from `~/local` to `~/.local`).

The path is not embedded in the following cases:

- the Autotools build with `--disable-rpath`, or the CMake build with `-DCMAKE_SKIP_INSTALL_RPATH=ON` (e.g. for a package of a distribution),
- librcsc is in a directory that the dynamic linker always searches (e.g. `/usr/lib`).

In the first case, or when librcsc has been moved after building soccerwindow2,
set `LD_LIBRARY_PATH` to the library directory of librcsc, e.g. in `~/.bashrc`:

```
export LD_LIBRARY_PATH=$HOME/.local/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}   # librcsc in ~/.local
export LD_LIBRARY_PATH=$HOME/local/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}    # librcsc in ~/local
```

The desktop environments do not read `~/.bashrc`. To start soccerwindow2 from the desktop, build it with the RPATH.

Note that `LD_LIBRARY_PATH` is searched before the recorded library path (RUNPATH),
and that the file name of librcsc (`librcsc.so.20`) does not change with its version.
If `LD_LIBRARY_PATH` has the directory of another librcsc (e.g. an old one), soccerwindow2 loads it,
and it may not work correctly. soccerwindow2 checks the version of librcsc loaded when it starts,
and if it is not the version used to build soccerwindow2, writes a warning to the standard error, for example:

```
soccerwindow2: warning: librcsc 20261227.01 is loaded, but soccerwindow2 is built with librcsc 20261229.01.
soccerwindow2 may not work correctly.
Remove the directory of the loaded librcsc from LD_LIBRARY_PATH, or build soccerwindow2 again with it.
```

When soccerwindow2 shows the window, the warning is also shown by a dialog. soccerwindow2 continues after the warning.
`soccerwindow2 --version` prints the version of librcsc loaded (`librcsc Version 20261229.01`),
and also the version used to build if they differ.

## Notes

- Color scheme of the widgets:
  soccerwindow2 follows the color scheme of the desktop by default ("View > UI Color Scheme > System").
  Choose "Light" or "Dark" in the same menu to use the light or dark palette regardless of the desktop.
  The selection is saved in `~/.soccerwindow2` and used at the next start.
  The command line option `--ui-color-scheme={system,light,dark}` overrides it only for that run.
  The icons have the images for both the light and dark color schemes (see [icons.en.md](icons.en.md)).
- Connecting to rcssserver over TCP or WebSocket:
  see [README.md](../README.md#connecting-to-rcssserver-over-udp-tcp-or-websocket) for the options (`--transport`, `--port`, `--ws-path`).
  `configure` shows whether the WebSocket connection is built (`checking for QWebSocket... yes`),
  and CMake shows it in the build settings (`WebSocket connection (Qt WebSockets): TRUE`).
- Font settings:
  the font settings saved in `~/.soccerwindow2` by a Qt6 build cannot be read by a Qt5 build.
  If you switch from a Qt6 build back to a Qt5 build, the font settings are reset to the defaults.
- Shorter rebuilds with ccache:
  if ccache is installed, the compiler can be run through it, as the CI does.
  With CMake (3.17 or later), set the environment variable `CMAKE_CXX_COMPILER_LAUNCHER=ccache` when a build directory is configured
  for the first time (e.g. `CMAKE_CXX_COMPILER_LAUNCHER=ccache ./cmake-helper.sh build`). The build directory keeps the setting,
  and the `distcheck` target also uses it while the variable is set.
  With Autotools, put the directory of the compilers of ccache (`/usr/lib/ccache` on Debian and Ubuntu) at the head of `PATH`
  when running `configure` and `make` (e.g. `PATH=/usr/lib/ccache:$PATH make`).
