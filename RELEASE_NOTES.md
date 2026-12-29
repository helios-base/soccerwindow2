# Release Notes

soccerwindow2 does not publish versioned releases.
This file summarizes new features and major changes as they are merged.

## Unreleased

- Added this release notes file to track new features and major changes.
- Qt6 support:
  - soccerwindow2 can now be built with Qt6 (6.2 or later) as well as Qt5 (5.15 or later).
  - Qt4 and Qt5 versions older than 5.15 are no longer supported.
  - Font settings saved in `~/.soccerwindow2` by a Qt6 build cannot be read by a Qt5 build.
    If you switch from a Qt6 build back to a Qt5 build, the font settings are reset to the defaults.
- Color scheme of the widgets:
  - Choose the color scheme from "View > UI Color Scheme": System (the color scheme of the desktop, default), Light, or Dark.
    The selection is saved in `~/.soccerwindow2` and used at the next start.
  - Light and Dark use the palettes of the Fusion style (Light has the same colors as the Qt5 build), regardless of the desktop and the version of Qt.
    Note that Qt6 follows the dark color scheme of the desktop with System, while a Qt5 build usually does not.
  - The command line option `--ui-color-scheme {system,light,dark}` overrides the saved selection for that run only.
  - The checked buttons in the tool bars are drawn with a translucent background and a border of the highlight color, so that the checked state can be seen clearly with both light and dark color schemes.
- New icons:
  - All the icons of the tool bars and the menus are redrawn with the same line widths and colors.
    Each icon has the images for the light and dark color schemes in 16px and 32px (for high-DPI displays),
    and the images are switched automatically when the color scheme is changed.
  - Some icons are redesigned so that their functions can be understood from the icons,
    e.g. Insert Data, Replace Data, and ReverseY of the formation editor, the debug server, and opening a game log.
  - The number icons of the debug levels are drawn at run time.
  - New application icons: soccerwindow2 (a soccer ball in front of the field of the formation editor) and the formation editor.
    The window icons have the images of 16px to 256px.
  - The icons are drawn as SVG files in `icons/` and converted to PNG files by `icons/generate.sh` with Inkscape.
    The PNG files are committed and embedded with the Qt resource system, so Inkscape is needed only to change the icons.
    See `docs/icons.md` (Japanese) or `docs/icons.en.md` (English) to add or modify an icon.
  - The old XPM icons are kept in `icons/legacy/` as a record. They are not used by the build and are not included in the source tarball.
- Installation: the application icon is installed in the hicolor icon theme of freedesktop.org
  (`PREFIX/share/icons/hicolor/SIZExSIZE/apps/soccerwindow2.png` and `PREFIX/share/icons/hicolor/scalable/apps/soccerwindow2.svg`)
  instead of `PREFIX/share/soccerwindow2/soccerwindow2.xpm`.
- Starting from the desktop: the desktop entry `PREFIX/share/applications/soccerwindow2.desktop` is installed,
  so that soccerwindow2 can be found and started from the desktop environments (e.g. search "soccerwindow2" in the Activities of GNOME).
  Its context menu has "Connect to the Server", which starts soccerwindow2 in the same way as `sswindow2` (`soccerwindow2 -c -d`).
  `Exec` of the desktop entry has the absolute path of the installed executable.
- Connecting to rcssserver over TCP and WebSocket (2026-11-22):
  - rcssserver (the `develop` branch) accepts monitors over TCP and WebSocket as well as UDP.
    Select the transport by `--transport {udp,tcp,ws}` (default: `udp`) and give the port of the transport by `--port`
    (`server::port` for UDP, `server::tcp_port` for TCP, or `server::ws_port` for WebSocket).
    See "Connecting to rcssserver over UDP, TCP, or WebSocket" in `README.md`.
  - WebSocket uses the request path `/monitor` by default; change it by `--ws-path` (e.g. `/player`).
    It requires Qt WebSockets, which is optional: without it, soccerwindow2 is built without the WebSocket connection.
    Use `-DENABLE_WEBSOCKET=OFF` (CMake) or `./configure --disable-websocket` (Autotools) to build without it explicitly.
  - TCP and WebSocket require the monitor protocol version 3 or later, or -1 (JSON). The versions 1 and 2 are refused before connecting.
  - "Monitor > Connect to ..." opens a new dialog to choose the host, the transport, the port, and the path of WebSocket.
    The choice is kept until soccerwindow2 is closed, and is also used by "Connect" and by starting rcssserver. It is not saved in `~/.soccerwindow2`.
  - When soccerwindow2 starts rcssserver (the launcher dialog or "(Re)start server") for TCP or WebSocket,
    `server::tcp_port=PORT` or `server::ws_port=PORT` is added to the arguments, because these ports are disabled by default.
  - The reason of a connection failure or a disconnection (e.g. `(error no_more_monitor)`, a refused connection, or no message for `--wait-seconds`)
    is shown in the status bar. Over TCP and WebSocket, the disconnection by rcssserver is detected at once,
    so `--auto-quit-mode` quits without waiting for `--wait-seconds`.
  - Fixed: a message received over UDP was not terminated by NUL, and the seconds in the log of the auto quit mode were wrong.
  - Fixed: the CMake build included `config.h` made by an in-tree Autotools build in the top source directory, if it existed.
  - New tests: the transports and the monitor client with fake servers, the "Connect to ..." dialog, and
    `monitor_client_live`, which connects to a real rcssserver when the environment variable `RCSSSERVER` is set (see `docs/build.md`).
- Ubuntu 26.04 and the new build of librcsc (2026-11-23):
  - soccerwindow2 can be built on Ubuntu 26.04 (GCC 15, Qt 5.15.18 / 6.10.2, CMake 4) with both CMake and Autotools.
    Fixed the compile errors with GCC 15 (`<algorithm>` was not included) and the deprecation warning with Qt 6.6 or later (`QColor::setNamedColor()`).
  - CMake build: librcsc is found by `librcscConfig.cmake`, which the CMake build of librcsc installs,
    and by `cmake/FindLibrcsc.cmake` as before if it does not exist (e.g. librcsc installed by Autotools).
    The configuration shows which one is used. See "How librcsc is found" in `docs/build.md`.
  - Autotools build: `configure` looks for librcsc in `~/.local` before `~/local` (the default installation directory of librcsc is now `~/.local`),
    and shows the directory where librcsc is found.
  - Boost is no longer required (it was used only in one place, and librcsc no longer requires it in its header files).
  - CI: Ubuntu 24.04 and 26.04 are tested, the same as librcsc (Ubuntu 22.04 is no longer tested).
    The CMake jobs build librcsc by CMake and check both `librcscConfig.cmake` and `cmake/FindLibrcsc.cmake`.
  - New test: the colors saved in `~/.soccerwindow2` are read back with the alpha channel.
- Faster loading of game logs (2026-11-25):
  - A game log (rcg) is now read into memory at once by `rcsc::gzread_file()` of librcsc and parsed there,
    instead of being read through `rcsc::gzifstream`. This uses the faster rcg parser of librcsc (librcsc PR #123).
  - A gzip file is decompressed by librcsc: with libdeflate if librcsc is built with it, and with zlib otherwise.
    Install `libdeflate-dev` before building librcsc. If librcsc is built with neither, gzip game logs cannot be read.
    See "How game logs are read" in `docs/build.md`.
  - Opening a game log takes about half the time with libdeflate: e.g. about 145 → 67 ms for a JSON game log (53.6 MB decompressed),
    116 → 58 ms for a text game log of version 5, and 93 → 48 ms for version 6.
    With zlib only, it also gets faster (e.g. about 145 → 110 ms for the JSON game log).
    The time printed as `RCG parser elapsed time` (misspelled `RCG paser elapsed time` before) includes reading (and decompressing) the file, as before.
  - librcsc of 2026-11-25 or later (the `develop` branch after PR #123) is required.
    With an older librcsc, the build fails because `rcsc/gz/gzread_file.h` is not found.
  - New test: `rcg_loading` opens small game logs of the text (version 5 and 6) and JSON formats, uncompressed and in gzip.
  - CI: the CMake jobs build librcsc with libdeflate (the test `rcg_loading` reads gzip game logs with it), and the Autotools jobs build it with zlib only, the same as the CI of librcsc.
- Saving the frame shown as an image (2026-11-28):
  - "File > Save Image of This Frame..." (Ctrl+Shift+I) saves the frame shown to a PNG or JPEG file, as large as the field view
    and with the device pixel ratio of the screen (e.g. twice as many pixels on a HiDPI screen with the scale 2).
    The image is drawn when the item is chosen, before the file dialog, so the log may go on playing behind the dialog.
  - The default file name is the name of the game log without `.rcg`/`.rcg.gz` and the cycle (`1234`, or `1234.3` when stopped), e.g. `head_v5-1.png`.
    For the frames received from a server and in the anonymous mode, `soccerwindow2` is used instead of the name of the game log.
    The format is given by the extension (PNG if there is none).
  - The texts in the image are drawn with grayscale antialiasing, while the field view draws them without antialiasing.
    Everything else is the same as the field view, including the debug drawings.
  - This is the first step of the export of images and videos ported from rcssmonitor (`docs/plan/2026-11-28-00_frame-export.md`).
  - New test: `field_canvas_render` checks that the image is the same as the field view, that the frame shown and the state of the view
    do not change after drawing other frames, and the menu item.
- Exporting a range of the frames as images (2026-11-28):
  - "File > Export Images / Video..." (Ctrl+Shift+E) opens a new dialog that exports a range of the frames of the game log as PNG or JPEG files.
    It replaces the old "File > Save Image" dialog.
  - The dialog is modeless: the range can be taken from the position shown while it is open ("Now"), and "Clear" makes it the whole log.
    The start and the end are cycles (`1234`) or stopped frames (`1234.3`, or `1234,3` as the score board shows it).
    An end at a cycle includes its stopped frames (the old dialog did not include them), and a cycle not in the log is moved to the next or the previous frame.
  - The size of the images: as the field view, 1280 x 720, 1920 x 1080, 3840 x 2160, or any.
    "Enlarge the texts, logos and lines with the image" makes the image look as the field view enlarged.
  - The rate: images a second and the speed of the game. The images are named by their numbers from 0 (`image-00000.png`),
    or by the cycles (`image-c01234.00.png`) when an image is a frame.
  - Before the export, the files already there are asked about once (not for each image), and the disk space is estimated.
    A progress dialog shows the time left and can stop the export. The field view does not change.
    The export is not available while connected to a server; the frames kept after disconnecting can be exported.
  - The settings of the dialog are saved in the group `Export` of `~/.soccerwindow2` when an export starts.
    `--image-save-dir`, `--image-name-prefix` and `--image-save-format` given on the command line were used instead of the saved ones for that run
    (replaced by `--export-image-prefix` and `--export-image-format` later; see below).
  - `--auto-image-save` still saved the whole log with the old code at this step (removed later; see below).
  - New tests: `export_timing`, `export_range`, `image_sequence_sink` and `export_dialog`.
- Marking, choosing and exporting several ranges (2026-11-28):
  - "File > Export Images / Video" is now a submenu: "Open the Export Dialog..." (Ctrl+Shift+E), "Start the Range Here" (`[`),
    "End the Range Here" (`]`) and "Clear the Range". The range can be marked at the position shown without opening the dialog.
  - The slider of the log player shows the ranges to export as bands (the current one darker) and the goals as orange ticks,
    also when the tool bar is put at the left or the right of the window.
  - The export dialog has a list of ranges (Add, Remove, Up, Down, and a name of each), and "Presets":
    the whole log, a half (the halves of the extra time and the penalty shootout too), a goal scene (10 s before to 5 s after the goal by default),
    all the goals as a range each, and the frames around the position shown (5 s before and after by default). The seconds are saved.
    The seconds are of the playback: the stopped frames count too, so that 5 s after a goal are the stopped frames before the kick-off
    (a goal scene is 151 frames by default).
    The halves are found by the cycles of the server's parameters in the game log, and the goals are the same as "Go to the next score" uses.
  - Several ranges are exported each in its own directory (by its name), or all in one sequence of images.
  - The ranges belong to the game log open: they are cleared when another log is opened or a server is connected.
  - New tests: `export_range_list` and `log_player_slider`, and more in `export_range` and `export_dialog`.
- Exporting videos by ffmpeg (2026-11-28):
  - The export dialog can write a video instead of the images ("Video (ffmpeg)"): an external ffmpeg, found in the `PATH` or chosen,
    encodes the frames to H.264 by libx264 (libopenh264 or mpeg4 when libx264 is missing, as the dialog tells) in a `.mp4`, `.mov` or `.mkv` file.
    Install ffmpeg to use it (`sudo apt install ffmpeg` on Ubuntu); it is run as a program, and soccerwindow2 is built without it.
  - The dialog has only the quality (CRF, 18 by default) and the encoding speed (preset, `medium` by default).
    The status of ffmpeg (its version and the encoder) is shown when "Video" is chosen.
  - Several ranges are written as a video each (`FILE-NAME.ext`), or all in one video.
    A video stopped is removed; the videos of the ranges already finished are kept. The sizes of a video are made even.
  - "As the Playback" sets the speed of the export to that of the log player.
  - New test: `ffmpeg_sink`, with fake ffmpeg scripts, and with the real ffmpeg if it is installed.
    The CMake Qt6 jobs of the CI install ffmpeg and require the test with the real ffmpeg (`SOCCERWINDOW2_REQUIRE_FFMPEG=1`).
- Exporting from the command line (2026-11-28):
  - `--export-video FILE` or `--export-images DIR` exports a game log without a window and quits,
    e.g. `soccerwindow2 --export-video goals.mp4 --export-range goals game.rcg.gz` writes a video of each goal (`goals-goal1-c1957.mp4`, ...; `goals.mp4` if there is only one).
    No display is needed (soccerwindow2 uses the offscreen platform of Qt for it), e.g. on a server or in a script.
  - The other options are the same as rcssmonitor's: `--export-range RANGE` (`START-END`, `all`, `first-half`, `second-half`, `half-N`,
    `extra-N`, `penalties`, `game`, or `goals[:BEFORE:AFTER]`; given again for more ranges), `--export-join`, `--export-fps`, `--export-speed`,
    `--export-size WxH`, `--export-scale R`, `--export-image-format`, `--export-image-prefix`, `--export-crf`, `--export-preset` and `--ffmpeg PATH`.
    See "Export Options" of `soccerwindow2 --help`.
  - The defaults are fixed values (1280 x 720, 10 images/s, the speed 1, PNG, CRF 18, preset `medium`), not the settings of the export dialog.
    The files already there are overwritten without asking. Nothing is written in `~/.soccerwindow2`
    (the colors and the fonts of the field view are read from it).
  - The progress is told on the standard error. The exit status is 0 when exported, and 1 with the reason (`soccerwindow2: ...`) otherwise.
  - `--export-image-prefix` and `--export-image-format` given without `--export-video` and `--export-images` start soccerwindow2 with the window,
    and the export dialog uses them instead of the saved ones for that run.
  - The options of "Image Save Options" are removed: `--auto-image-save`, `--image-save-dir`, `--image-name-prefix` and `--image-save-format`
    (soccerwindow2 tells them as unsupported options and quits). The old dialog of `--auto-image-save` is removed.
    Instead of `--auto-image-save --image-save-dir DIR --image-name-prefix PREFIX --image-save-format FORMAT`, use
    `--export-images DIR --export-image-prefix PREFIX --export-image-format FORMAT` (PNG or JPEG): the images of the whole game log
    are named by the numbers of the frames as before (`image-00000.png`, ...), 1280 x 720 by default (`--export-size WxH`; the old one used
    the size of the field view; `--export-scale 1` lays out a larger image as the field view of its size, as the old one did).
  - The colors and the fonts of the field view are saved in `~/.soccerwindow2` when the main window is closed (they were saved at the exit of the program).
  - New tests: `export_batch`, and `soccerwindow2_export` (`test/smoke_export.sh`, also run by `make check`), which exports without a display
    and checks that `~/.soccerwindow2` is not written.
- Fixed the ends of the ranges of the export (2026-11-28): `Now` of the end, `]` and "Around the position shown" wrote an end
  at the first frame of a cycle followed by stopped frames as `1234`, which as an end includes the stopped frames (e.g. the 50 frames after a goal).
  They write `1234.0` now, as rcssmonitor does.
- The manual of the export, `docs/export.md` (2026-11-28): saving the frame shown, the export dialog, the command line, the sizes of the files,
  and recipes of ffmpeg to edit the videos (still frames, pauses between the scenes, fading).
- Undo and redo in the formation editor (2026-11-29):
  - "Edit > Undo" (Ctrl+Z) and "Edit > Redo" (Ctrl+Shift+Z) of the formation editor undo and redo the changes of the training data and the roles:
    Add Data, Insert Data, Replace Data, Delete Data, changing the order of the data, editing the coordinates in the data list,
    "Open training data", and Apply of the panel. The items show the name of the operation, e.g. "Undo Add Data".
  - Undo also puts back the ball and the players on the field and the selected data as they were before the operation.
    Up to 100 steps are kept. New formation, Open formation and Clear All clear the history.
    Moving the ball and the players on the field is recorded since 2026-11-30 (the next item).
  - An operation is now done completely or not at all:
    Add Data in the pair mode reports the error and adds nothing when its paired data cannot be added (e.g. "Too near data"; the error was ignored and the first data was kept),
    and Replace Data in the pair mode reports the error and changes nothing when its paired data cannot be added (only the first data was replaced).
  - Insert Data in the pair mode with the ball on the center line (|y| < 0.5) inserts one data, as Add Data does (it failed with "Too near data").
  - "Open training data" changes nothing when the file cannot be read (the data read halfway was kept).
  - Apply sets the paired numbers of all the players at once, so that pairs can be exchanged (e.g. from 2-3 and 4-5 to 2-4 and 3-5). They were not changed, without an error.
  - "Data is changed. Save?" is asked only when the training data or the roles differ from those opened or saved:
    not after Apply without changes, and not after undoing back to the saved state.
    The positions are compared at the precision saved in the file (0.01), so a position snapped to the grid is the same as the one read from the file.
  - The index and the data list no longer select another data while they are updated after an edit.
    For example, after deleting the last data with Player Auto Move, the ball and the players on the field were replaced by another data.
  - librcsc of 2026-11-28 or later (the `develop` branch after PR #125) is required. With an older librcsc, the build fails
    (`rcsc::FormationData` cannot be copied, and `rcsc::Formation::setPositionPairs()` is not found).
  - With this librcsc, a formation file in which a player with the pair `-1` comes after the player referring to it is read with the pairs referring to each other,
    so Apply without changes no longer reports "Inconsistency detected." for such a file. A JSON formation file whose pairs are inconsistent cannot be opened.
  - New tests: `formation_edit_history` (the history and the edits of the formation editor) and `formation_editor_window` (Undo and Redo of the window),
    with `test/data/formation_undo.conf`.
- Undo of the operations on the field in the formation editor (2026-11-30):
  - Dragging a player ("Move Player 7"; one drag is one step), moving the ball by a drag or the right button ("Move Ball"),
    and ReverseY ("ReverseY") are recorded and can be undone. Moving the ball by Ball Sync Move is not recorded.
  - Consecutive moves of the ball are one step, so that moving the ball many times to see the positions of the model does not fill the history.
    One undo puts back the state before the first move, including the players arranged by hand that Player Auto Move replaced.
    Another operation between the moves starts a new step, and moving the ball back to where it started leaves no step.
  - Ctrl+Z and Ctrl+Shift+Z also work in the main window, where the field is operated, while the formation editor is shown.
    A text field or a spin box with the focus keeps the keys for its own undo. Undo and Redo are disabled while the formation editor is hidden.
    Undo is refused while a drag is in progress.
  - Pressing the left button on the ball or a player no longer moves it to the pressed point: it moves with the first move of the mouse,
    with the snap and the pair mode. A click without a move changes nothing and is not recorded.
  - ReverseY updates the panel.
  - New tests of the operations on the field, and of a key that works in all the windows not being assigned to another action (`gui_smoke`).
- Fixes of the formation editor found while writing its manual (2026-11-30):
  - "Data is changed. Save?" answered with Yes, then the file dialog of saving cancelled (it is shown when the formation has no file yet, or when saving fails):
    the formation editor is not closed and the changes are kept, as with Cancel. Close, New formation, Open formation, and quitting soccerwindow2 discarded the changes.
  - The data list shows the X and Y values without cutting them: the default size of the window has room for them,
    and the X and Y columns share the width when the window is widened (the X column was cut, and only the Y column was widened).
  - A data dragged up in the data list goes where the drop indicator shows (it went one row above).
  - The Index column of the data list (and p1 to p11) is no longer edited by a double click, which now expands the data.
    Changing a player's label made editing its coordinates fail ("Illegal player number").
  - The grid size of the tool bar goes up to 2.0, the largest value used (up to 3.0 could be chosen).
  - Texts: the status tip of Insert Data says that the data is inserted before the current data (it said after),
    the status tip of Fit Model is fixed ("trainig"), "Show Goalie Movable Area" (was "Movalble"),
    the window title is "Formation Editor - ... -" also after "Save formation as..." and New formation, and is reset by Clear All,
    and small fixes of punctuation and the file filters.
- The manual of the formation editor (2026-11-30): `docs/formation-editor.md` (Japanese) and `docs/formation-editor.en.md` (English),
  with screenshots: the window, the operations on the field, the modes, editing the data and the roles, undo and redo, the view, the files
  (including the automatic backup), an example of the work, the keys, and troubleshooting.
  The screenshots in `docs/images/` are taken by `capture_formation_editor` (built with CMake) on the offscreen platform,
  and the test `formation_editor_capture` runs it with the test formation.
- Revision history of formations in the formation editor (2026-11-30, `docs/plan/2026-11-30-00_formation-revision-history.md`):
  - Saving a formation with changed contents records a revision in the hidden directory `.formation-history/<file name>/`
    next to the formation file (e.g. `formations-dt/.formation-history/normal-formation.conf/`), independently of Git.
    A revision is a copy of the file saved (`<ID>.conf`) and its metadata (`<ID>.json`): the time, the author (the login name),
    the parent revision, the summary of the changes, and the memo.
    See "Files of the Revision History" in `docs/formation-editor.en.md` (Japanese: `docs/formation-editor.md`) to read the files.
  - Saving shows a dialog to write the memo of the intent of the change, with the summary of the changes
    (the data added, removed, changed, or reordered, and the changed roles). The memo can be empty, and Cancel cancels the save
    (also when the save is asked by "Data is changed. Save?" at Close, New formation, Open formation, or quitting soccerwindow2).
    A save without a change of the contents (only the version changes) shows no dialog and records no revision.
  - Repeated saves for the same intent can be grouped into one change: "Continue the change of the previous revision" in the dialog
    is checked when the formation editor saves the same file again without opening it again. The revision of each save is kept.
  - The contents changed outside the formation editor (e.g. by Git or by hand) are recorded as an "external" revision
    when the file is opened (if it has a history) or before they are overwritten by a save, so that they are not lost.
    Opening a file without a history writes nothing: the history starts at the first save.
  - Save As to another file starts a new history, which records the file saved as it ("origin").
  - If the revision cannot be recorded (e.g. the directory cannot be written), the formation is still saved and a warning is shown.
  - The history can be committed to Git (the files of two histories can be merged without conflicts), or ignored by `.gitignore`
    (`.formation-history/`). A build that copies the whole directory of the formations (e.g. `file(COPY formations-dt ...)` of HELIOS-Base)
    copies the history too.
  - The automatic backup (the copies `<file>_<date and time>` next to the formation file) is no longer made: the history replaces it.
  - The revision history dock (2026-12-01): "View > Revision History" shows the revisions grouped by the changes, newest first,
    with the time, the first line of the memo, and the summary of the changes.
    Selecting a revision shows its details and its memo, which can be edited.
    Selecting a change shows the summary of the whole change and the memos of its revisions.
    Notes, e.g. the effect found by games, can be added to a revision (`<ID>.note-<note ID>.json`), edited, and removed.
    "Merge with Previous" and "Split Here" group the changes again, "Export..." saves the formation file of a revision,
    and "Delete" deletes a revision or all the revisions of a change. Whether the dock is shown is saved in `~/.soccerwindow2`.
  - Comparing, restoring, and importing revisions (2026-12-01):
    - "Compare" in the revision history dock draws a revision on the field apart from the background formation,
      over it and under the formation edited, with orange lines and circles of orange edges.
      The formation edited, the background formation (e.g. the formation of the other side opened by `--fedit-back`),
      and the revision compared can be seen at once.
      The status bar and the title of the formation editor show the background formation and the revision compared.
    - "Restore" restores the training data and the roles of a revision as one step that can be undone.
      The next save records the revision restored (`restored_from`).
    - "Import Backups..." imports the old automatic backups (`<file>_YYYYmmdd-HHMMSS`) into the history as "imported" revisions
      in the order of their times. The backup files are not removed.
  - File > Close background formation removes the background formation (2026-12-01).
    A background formation file that cannot be read no longer removes the current background formation.
  - The manual of the formation editor (`docs/formation-editor.en.md`, Japanese: `docs/formation-editor.md`) has a new chapter
    "Revision History and Memos" (2026-12-01): saving and memos, grouping the saves into changes, the list of the revisions,
    comparing, restoring, importing the old backups, putting the history in Git, and the files of the history, with screenshots.
    `capture_formation_editor` takes the screenshots of the revision history with an example history made in a temporary directory.
  - New tests: `formation_contents`, `formation_revision_store`, `formation_revision_tracker`, and `formation_revision_window`.
- C++20 (2026-12-19, `docs/plan/2026-12-18-00_cxx20-migration.md`):
  - A C++ compiler that supports C++20 is required. Both CMake and Autotools compile soccerwindow2 with `-std=c++20` (without the GNU extensions).
  - librcsc after its migration to C++20 (2026-12-19, PR https://github.com/helios-base/librcsc/pull/134) requires C++20,
    and can be used only by soccerwindow2 after this change. librcsc before the migration can also be used.
  - When librcsc is replaced with the one after the migration, build soccerwindow2 again: the symbols of librcsc have changed.
  - The key combinations of the shortcuts are written as `QKeySequence( Qt::ControlModifier | Qt::Key_O )`
    instead of `Qt::CTRL | Qt::Key_O`, a bitwise operation between different enumeration types with Qt5, which is deprecated in C++20
    and was warned. The shortcut keys are not changed.
  - `test/check_cxx_standard.sh` checks that soccerwindow2 is compiled with `-std=c++20`. The CI runs it.
  - The code uses the features of C++20 instead of the older code: `starts_with()`, `ends_with()`, `contains()`, `std::numbers::pi`,
    and the defaulted comparison operators (`AgentID`, `ExportRangeSpec`). The behavior is not changed, except that saving a game log
    whose name is shorter than 3 characters no longer throws an exception. New test: `agent_id`.
  - The code uses the ways of C++11 to C++17 instead of the older code (2026-12-20): `nullptr`, `using` instead of `typedef`,
    deleted functions instead of the private copy functions without definitions, `std::make_shared` and `std::make_unique`,
    lambdas instead of `std::bind`, range-based for instead of `Q_FOREACH` and the loops with iterators, `override`,
    `static constexpr`, and `std::vector` instead of a variable length array (a GNU extension). The behavior is not changed.
  - The lines of the XPM tiles of the team graphics are held in standard containers (2026-12-20). This removes a possible write
    beyond a buffer for an XPM with more than one character per pixel.
  - Fixed "Save CLICK Rank" of the action sequence selector with "1:nRandom" (2026-12-20), which read beyond an array
    when a clicked item was drawn at random. New test: `action_sequence_selector`.
  - Autotools (2026-12-20): `configure` no longer checks the header files, the types, and the functions for C whose results
    the sources do not use, and no longer needs a C compiler. `config.h` no longer defines the unused macros (`HAVE_FLOOR` and so on).
    The build no longer adds `-Wno-deprecated-copy`.
  - `test/check_config_macros.sh` checks that `config.h` of CMake or Autotools defines the macros used by the sources (2026-12-20).
    The CI runs it.
- CI: the compilation of the builds and the source tarball checks is shortened by ccache (2026-12-20,
  `docs/plan/2026-12-18-00_cxx20-migration.md` D16). Each job saves and restores its cache of ccache.
  `docs/build.md` describes how to use ccache in a local build.
- `--export-range` is read by the option parser of librcsc (2026-12-23, `docs/plan/2026-12-23-00_export-range-param-map.md`):
  - librcsc of 2026-12-23 or later (the `develop` branch after PR https://github.com/helios-base/librcsc/pull/144) is required.
    Its option parser accepts an option given more than once, and soccerwindow2 no longer parses the command line again to collect the ranges.
    With an older librcsc, the build fails (`no match for call to '(rcsc::ParamMap::Registrar)'` with `std::vector<std::string>*` in `options.cpp`).
  - The use of `--export-range` is not changed. The ranges are those that the option parser reads: `--export-range` given as the value of another option
    (e.g. `--export-image-prefix --export-range`) is no longer taken as a range.
- Preparations for the view of heatmaps (2026-12-25, `docs/plan/2026-12-25-00_heatmap.md`):
  - The debug server receives messages of up to 65507 bytes, the limit of UDP over IPv4. Messages longer than 8192 bytes were cut.
  - Fixed: a message of 8192 bytes or more, and a token whose name has 32 characters or more, made the debug server write beyond a buffer.
  - Fixed: the errors printed for a broken message of the debug client read beyond the end of the message (2026-12-26).
  - Fixed: a message of the debug client cut in the middle of `hear` (e.g. the last line of a `.dcl` file) made an endless loop
    which used up the memory (2026-12-26).
  - A message of the debug client whose time has no stopped cycle (`(time 100)`) is read, instead of being discarded (2026-12-26).
  - A line of a debug log file can have any length. After a line of 8192 bytes or more, the rest of its cycle was not read.
  - The lines of the type `h` (heatmaps) in debug log files are skipped without an error. They will be shown by a later version.
  - Removed the old code to show the values of a field evaluator, which was not working: `src/qt/obsolete/`,
    the classes used only by it, and the settings `evaluator_*` of `~/.soccerwindow2`
    (they are no longer read or written; those already in the file are left as they are).
  - New tests: `debug_server` and `debug_log`.
- Heatmaps (2026-12-26, `docs/plan/2026-12-25-00_heatmap.md`):
  - "File > Open Heatmap..." and the command line option `--heatmap-file FILE` read a file of heatmaps (values on a grid, such as
    the result of an analysis) and draw one of them on the field, under the lines and the players. `--heatmap NAME` chooses it by its name.
  - A heatmap is of the whole game or of a cycle. Those of the cycles follow the replay, with the same range of the colors in all the frames.
  - The low values, up to 25 % of the range, are faded into the ground, so that a cloud of probabilities has no dark edge.
  - The exported images and videos have the heatmap too, also with `--export-images` and `--export-video` on the command line.
  - "View > Heatmap..." opens a window to choose the heatmap and how it is drawn, while the game log is replayed: the colors, the opacity,
    the low values faded, the colors smoothed between the cells, the range of the colors (of all the frames, of the frame shown, or fixed),
    and the last heatmap kept in the frames without one. The settings are saved in `~/.soccerwindow2`, and are also used by the exports.
  - A legend of the range of the colors is drawn at the bottom right of the field, and a dashed border around a grid that covers only a part of the pitch.
    Both can be turned off in the window.
  - The status bar shows the value of the cell at the mouse. The values and the numbers of the cells can be written in the cells, when they are zoomed in.
    The numbers are those written in the file (the heatmap `NAME#index`), or are counted from the top left cell.
  - The command line options `--heatmap-colors NAME` and `--heatmap-opacity RATE` are used instead of the settings only in that run.
  - The heatmaps that an agent wrote in its debug log by `rcsc::dlog.addHeatmap()` are drawn as the figures in the debug log are (2026-12-27):
    those of the player or the coach selected, of the cycle read by the window of "Debug Message", in the frame of the same time.
    The buttons of the levels in the window hide them too. Those of the right team are rotated to the direction of the game log.
    The legend and the status bar have the agent that wrote the heatmap (e.g. "left 7"), and the window of the heatmaps tells why nothing is drawn.
    The range of the colors is that in the header of the heatmap, which `rcsc::Heatmap::setHeaderRange()` of librcsc 20261227.01 or later sets
    (e.g. the theoretical one, for the same colors in every cycle).
  - "Clear data" of the window of "Debug Message" and opening another game log remove the figures and the heatmaps of the debug logs drawn on the field (2026-12-27).
  - The heatmaps of the file and those of the debug logs are chosen and set separately, in the two tabs of the window ("File" and "Debug Log") (2026-12-27).
    Both can be shown at the same time: that of the debug log is drawn over that of the file, and each of them has its legend and its value in the status bar.
    The options of the command line are for the heatmaps of the file.
  - The heatmaps that an agent sent by `rcsc::DebugClient::addHeatmap()` of librcsc (each as a datagram of its own, `debug-heatmap`) are drawn
    during the game and in the replay, without the window of "Debug Message" (2026-12-27): those of the player or the coach selected, of the time of the frame shown
    (before the kick-off, the time while the game is stopped is taken as 0, as for the debug view). Those of the right team are rotated to the direction of the game log.
    They are chosen and set in the third tab of the window of the heatmaps ("Debug Client"), which also has the last heatmap kept and the range of all the frames,
    and are drawn over those of the file and of the debug log. "Show the heatmap" of the tab shows and hides them, not the switch of the debug view.
  - "File > Save debug view" writes the heatmaps of the players 1 to 11 in the `.dcl` files with the debug view, and "File > Open debug view" reads them
    (also from the `.dcl` files written by the agents) (2026-12-27).
  - The heatmaps of the debug clients are kept compressed. If they are more than 1 GB in all, the oldest ones are discarded down to 90 % of it,
    and the window and the standard error tell the time discarded (2026-12-27).
  - The files are written by a few lines of Python with its standard library, or by `rcsc::Heatmap` of librcsc.
    `docs/heatmap.en.md` (`docs/heatmap.md` in Japanese) describes the settings and the format, with examples.
  - New tests: `heatmap_holder`, `heatmap_painter`, `heatmap_window` and `debug_client_heatmap` (2026-12-27).
- Fixes of the debug logs of the agents (`docs/plan/2026-12-25-00_heatmap.md` 4.8):
  - Fixed: the circles and the rectangles in a debug log were drawn moved by their diameters, or by their widths and heights,
    when the field is rotated for the agent (an agent of the right team, or of the left team with "View > Reverse Side") (2026-12-27).
  - Fixed: the window of "Debug Message" removed a debug log before the command of the offline client was decided, when the time of the frame shown
    was not in the log. The log is removed only when the command is run, and is kept if the selection of the command is canceled (2026-12-27).
  - New tests: `debug_log_painter` and `debug_message_window`.
- librcsc 20261226.01 or later (the `develop` branch) is required, and both builds check it (2026-12-26,
  https://github.com/helios-base/soccerwindow2/issues/134): CMake and `configure` stop with the version required,
  instead of an error of the compiler, if librcsc is older.
- The version of librcsc loaded at run time is checked (2026-12-29, `docs/plan/2026-12-29-00_librcsc-version-check.md`):
  - If the librcsc loaded is not the version used to build soccerwindow2 (e.g. an old librcsc in `LD_LIBRARY_PATH`,
    which is searched before the recorded library path), soccerwindow2 writes a warning to the standard error when it starts,
    and also shows it by a dialog when it shows the window. soccerwindow2 continues after the warning.
  - `--version` also prints the version of librcsc loaded, and the version used to build if they differ.
  - librcsc 20261229.01 or later is required, which has `rcsc::check_library_version()`.
  - New tests: `library_version_check` and `soccerwindow2_librcsc_version`.
- Fixed the column widths of the data view in the formation editor (the intended margins were not applied).
- CMake build:
  - The minimum required CMake version is now 3.16.
  - Qt6 (6.2 or later) is preferred when available; Qt5 (5.15 or later) is used otherwise.
    Use `-DSOCCERWINDOW2_QT_VERSION=5` or `-DSOCCERWINDOW2_QT_VERSION=6` to choose the Qt version explicitly.
  - Boost is now used as header-only; the Boost.System library is no longer required.
  - `LIBRCSC_INSTALL_DIR` and the `LIBRCSC_PREFIX` environment variable are now searched before the system default paths.
  - The installed executable records the library path of librcsc (RPATH), so `LD_LIBRARY_PATH` is no longer needed.
  - Fixed the installation of `sswindow2` from a clean source tree.
  - The default installation directory is changed from `~/local` to `~/.local`, which the desktop environments search for the desktop entry and the icons.
    A build directory configured before keeps `~/local` in the cache. To move to `~/.local`, run `./cmake-helper.sh uninstall` (to remove the files in `~/local`)
    and `./cmake-helper.sh clean` before installing, or give `-DCMAKE_INSTALL_PREFIX=$HOME/.local`.
  - Added the `uninstall` target (`cmake --build build --target uninstall`), which removes the files listed in `install_manifest.txt`.
- Removed the outdated qmake project files (`*.pro`). Use CMake (recommended) or Autotools to build soccerwindow2.
- Added automated tests in `test/`.
  Run them with `./cmake-helper.sh test` or `cd build && ctest --output-on-failure` (CMake), or `make check` (Autotools).
  The tests use the offscreen platform and a temporary home directory, so no display is needed and `~/.soccerwindow2` is not modified.
  - A smoke test starts soccerwindow2 with `--help` and checks that no signal/slot connection error occurs.
  - A GUI smoke test with Qt Test (CMake only) opens the main window and the other windows and dialogs,
    and checks the signal/slot connections, the main shortcut keys (no shortcut key is assigned twice in a window),
    the color schemes, the icons, and the checked tool buttons.
  - An icon check (`check_icons`, CMake and Autotools) checks the icon files in `icons/` without Inkscape.
  - A desktop entry check (`check_desktop_entry`, CMake and Autotools) checks the desktop entry with `desktop-file-validate` (skipped if it is not installed).
  - The tests can be disabled with `-DBUILD_TESTING=OFF` in the CMake build.
- Source tarball:
  - `cmake --build build --target dist` creates `soccerwindow2-YYYYMMDD.tar.gz` (YYYYMMDD is the commit date of HEAD) from the committed files by `git archive`.
    The tarball is created in the top source directory (change it with `-DSOCCERWINDOW2_DIST_DIR=<dir>`) and is extracted to the `soccerwindow2/` directory.
    Uncommitted changes are not included. The development files and the unused files are excluded by `export-ignore` in `.gitattributes`.
  - `cmake --build build --target distcheck` creates the tarball and checks that it can be configured, built, tested, and installed in `build/distcheck` (the same as `make distcheck` of the Autotools build). It also checks the installed desktop entry, that the installed executable starts without `LD_LIBRARY_PATH`, and that the uninstall leaves no file.
- Documentation: `README.md` now has a short quick start for CMake, and the details of building, testing, installing, and packaging are described in `docs/build.md`.
- Added the GitHub Actions workflow (`.github/workflows/build.yml`).
  It builds soccerwindow2 with Qt5 and Qt6 on Ubuntu 22.04 and 24.04 by both CMake and Autotools, and runs the tests and the source tarball checks.
- Added `cmake-helper.sh`, shortcuts for the frequently used CMake commands.
  For example, `./cmake-helper.sh build qt6`, `./cmake-helper.sh test`, `./cmake-helper.sh run -- -c`, and `./cmake-helper.sh dist`.
  The actual cmake commands are printed before they are run. Run `./cmake-helper.sh help` for the usage.
- Autotools build:
  - Qt6 (6.2 or later) is now supported. Use `./configure --with-qt=5` or `./configure --with-qt=6` to choose the Qt version (default: auto, Qt6 preferred).
    The qmake, moc, and rcc commands can also be specified by the `QMAKE`, `QT_MOC`, and `QT_RCC` variables.
  - Only the required Qt modules (Core, Gui, Widgets, and Network) are linked.
  - Fixed VPATH builds (building in a directory other than the source directory) and `make distcheck`.
  - The source tarball created by `make dist` now contains the CMake build files.
  - The Boost.System library is no longer required. The minimum Boost version is now 1.41.
  - The library path of librcsc is embedded in the executable (RPATH), so `LD_LIBRARY_PATH` is no longer needed, also when starting from the desktop.
    It is not embedded with `--disable-rpath` or when librcsc is in a directory that the dynamic linker always searches (e.g. `/usr/lib`).
    `make check` runs the tests without adding librcsc to `LD_LIBRARY_PATH` when the path is embedded.
  - `reconfig.sh` installs soccerwindow2 into `~/.local` (it was `~/local`).
