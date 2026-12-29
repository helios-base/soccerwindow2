# Smoke test: start soccerwindow2 with --help on the offscreen platform.
add_test(NAME soccerwindow2_help
  COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/smoke_help.sh $<TARGET_FILE:soccerwindow2>
  )
set_tests_properties(soccerwindow2_help
  PROPERTIES
  TIMEOUT 60
  )

# Check the icon files (PNG files, lists, colors). Inkscape is not needed.
add_test(NAME check_icons
  COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/check_icons.sh ${PROJECT_SOURCE_DIR}/icons
  )

# Check the desktop entry (soccerwindow2.desktop.in). It is skipped when
# desktop-file-validate (desktop-file-utils) is not found.
add_test(NAME check_desktop_entry
  COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/check_desktop_entry.sh ${PROJECT_SOURCE_DIR}
  )
set_tests_properties(check_desktop_entry
  PROPERTIES
  SKIP_RETURN_CODE 77
  )

# GUI smoke test with Qt Test
find_package(Qt${QT_VERSION_MAJOR} ${SOCCERWINDOW2_QT_MIN_VERSION} REQUIRED COMPONENTS Test)

add_executable(test_gui_smoke
  test_gui_smoke.cpp
  )
set_target_properties(test_gui_smoke
  PROPERTIES
  AUTOMOC ON
  )
target_link_libraries(test_gui_smoke
  PRIVATE
  soccerwindow2_gui
  Qt::Test
  )
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(test_gui_smoke PRIVATE -W -Wall)
endif()

add_test(NAME gui_smoke
  COMMAND test_gui_smoke
  )
set_tests_properties(gui_smoke
  PROPERTIES
  TIMEOUT 120
  ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
  )

# Qt Test programs of the GUI library: test_NAME.cpp is built as test_NAME
# and registered as the test NAME.
function(soccerwindow2_add_qt_test name)
  add_executable(test_${name}
    test_${name}.cpp
    )
  set_target_properties(test_${name}
    PROPERTIES
    AUTOMOC ON
    )
  target_link_libraries(test_${name}
    PRIVATE
    soccerwindow2_gui
    Qt::Test
    )
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(test_${name} PRIVATE -W -Wall)
  endif()
  add_test(NAME ${name}
    COMMAND test_${name}
    )
endfunction()

# the transports of the monitor client and MonitorClient, with local fake
# servers, and the "Connect to ..." dialog
soccerwindow2_add_qt_test(message_splitter)
soccerwindow2_add_qt_test(monitor_transport)
soccerwindow2_add_qt_test(monitor_client)
soccerwindow2_add_qt_test(connect_dialog)
set_tests_properties(message_splitter monitor_transport monitor_client connect_dialog
  PROPERTIES
  TIMEOUT 60
  )

# MainData::openRCG() with the game logs in test/data (text v5/v6 and JSON,
# uncompressed and gzip)
soccerwindow2_add_qt_test(rcg_loading)
target_compile_definitions(test_rcg_loading
  PRIVATE
  SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
  )
set_tests_properties(rcg_loading
  PROPERTIES
  TIMEOUT 60
  )

# FieldCanvas::renderFrame(), FrameScope and File > Save Image of This Frame
# (docs/plan/2026-11-28-00_frame-export.md 4.1), with test/data/head_v5.rcg
soccerwindow2_add_qt_test(field_canvas_render)
target_compile_definitions(test_field_canvas_render
  PRIVATE
  SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
  )
set_tests_properties(field_canvas_render
  PROPERTIES
  TIMEOUT 60
  )

# the export of images (docs/plan/2026-11-28-00_frame-export.md 4.2, 4.3):
# the timing and the ranges (pure functions), the image files and the job,
# the export dialog (with test/data/head_v5.rcg), the list of the ranges,
# and the marks on the slider
soccerwindow2_add_qt_test(export_timing)
soccerwindow2_add_qt_test(export_range)
soccerwindow2_add_qt_test(image_sequence_sink)
soccerwindow2_add_qt_test(export_dialog)
soccerwindow2_add_qt_test(export_range_list)
soccerwindow2_add_qt_test(log_player_slider)
# the videos by ffmpeg: with fake ffmpeg scripts, and with the real ffmpeg
# if it is installed (skipped otherwise; SOCCERWINDOW2_REQUIRE_FFMPEG=1 makes
# a missing ffmpeg a failure, as in the CI jobs that install it)
soccerwindow2_add_qt_test(ffmpeg_sink)
foreach(name image_sequence_sink export_dialog ffmpeg_sink)
  target_compile_definitions(test_${name}
    PRIVATE
    SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
endforeach()
set_tests_properties(export_timing export_range image_sequence_sink export_dialog
  export_range_list log_player_slider ffmpeg_sink
  PROPERTIES
  TIMEOUT 60
  )

# the export from the command line (docs/plan/2026-11-28-00_frame-export.md
# 4.5): ExportBatch, and soccerwindow2 itself without a display (main()
# chooses the offscreen platform) writing nothing in ~/.soccerwindow2
soccerwindow2_add_qt_test(export_batch)
target_compile_definitions(test_export_batch
  PRIVATE
  SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
  )
add_test(NAME soccerwindow2_export
  COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/smoke_export.sh $<TARGET_FILE:soccerwindow2>
  )
set_tests_properties(export_batch soccerwindow2_export
  PROPERTIES
  TIMEOUT 60
  )

# the check of the version of librcsc loaded at run time
# (docs/plan/2026-12-29-00_librcsc-version-check.md 4.1, S7, S8): the warning
# and its dialog, and soccerwindow2 itself with --version and with another
# version of librcsc, made by loading fake_librcsc_version (only its
# rcsc::version() differs) by LD_PRELOAD
soccerwindow2_add_qt_test(library_version_check)
# not linked with librcsc: only the declaration of rcsc/version.h is used
add_library(fake_librcsc_version MODULE
  fake_librcsc_version.cpp
  )
target_include_directories(fake_librcsc_version
  PRIVATE
  $<TARGET_PROPERTY:librcsc::rcsc,INTERFACE_INCLUDE_DIRECTORIES>
  )
add_test(NAME soccerwindow2_librcsc_version
  COMMAND sh ${CMAKE_CURRENT_SOURCE_DIR}/smoke_librcsc_version.sh
          $<TARGET_FILE:soccerwindow2> $<TARGET_FILE:fake_librcsc_version>
  )
set_tests_properties(library_version_check soccerwindow2_librcsc_version
  PROPERTIES
  TIMEOUT 60
  )

# the undo and redo of the formation editor
# (docs/plan/2026-11-28-01_formation-editor-undo.md 4.1, §6): the history and
# FormationEditData, and FormationEditorWindow, with
# test/data/formation_undo.conf
soccerwindow2_add_qt_test(formation_edit_history)
soccerwindow2_add_qt_test(formation_editor_window)
foreach(name formation_edit_history formation_editor_window)
  target_compile_definitions(test_${name}
    PRIVATE
    SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
endforeach()
set_tests_properties(formation_edit_history formation_editor_window
  PROPERTIES
  TIMEOUT 60
  )

# the revision history of the formation editor
# (docs/plan/2026-11-30-00_formation-revision-history.md 4.1, 4.2, §6): the
# contents and their summary of the changes, the store of the revisions,
# the revisions recorded at the opens and the saves, and the saves of the
# window with the memo dialog
soccerwindow2_add_qt_test(formation_contents)
soccerwindow2_add_qt_test(formation_revision_store)
soccerwindow2_add_qt_test(formation_revision_tracker)
soccerwindow2_add_qt_test(formation_revision_window)
foreach(name formation_contents formation_revision_store formation_revision_tracker formation_revision_window)
  target_compile_definitions(test_${name}
    PRIVATE
    SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
endforeach()
set_tests_properties(formation_contents formation_revision_store formation_revision_tracker formation_revision_window
  PROPERTIES
  TIMEOUT 60
  )

# the order of AgentID, the same before and after the comparison operators
# are defaulted (docs/plan/2026-12-18-00_cxx20-migration.md 4.2, S11)
soccerwindow2_add_qt_test(agent_id)
set_tests_properties(agent_id
  PROPERTIES
  TIMEOUT 60
  )

# "Save CLICK Rank" of ActionSequenceSelector with "1:nRandom", which skips
# the clicked items without reading beyond the array of the indices
# (docs/plan/2026-12-18-00_cxx20-migration.md 4.3)
soccerwindow2_add_qt_test(action_sequence_selector)
set_tests_properties(action_sequence_selector
  PROPERTIES
  TIMEOUT 60
  )

# the inputs of the heatmaps (docs/plan/2026-12-25-00_heatmap.md 4.1): the
# messages received by DebugServer over UDP, and the lines of the debug log
# files, longer than 8192 bytes
soccerwindow2_add_qt_test(debug_server)
soccerwindow2_add_qt_test(debug_log)
set_tests_properties(debug_server debug_log
  PROPERTIES
  TIMEOUT 60
  )

# the heatmaps (docs/plan/2026-12-25-00_heatmap.md 4.2, 4.3): the files read
# by HeatmapHolder, the pixels drawn by HeatmapPainter, and HeatmapWindow
# with its settings, with test/data/heatmap_python.txt (written by the
# standard library of Python) and test/data/head_v5.rcg
soccerwindow2_add_qt_test(heatmap_holder)
soccerwindow2_add_qt_test(heatmap_painter)
soccerwindow2_add_qt_test(heatmap_window)
foreach(name heatmap_holder heatmap_painter heatmap_window)
  target_compile_definitions(test_${name}
    PRIVATE
    SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
endforeach()
set_tests_properties(heatmap_holder heatmap_painter heatmap_window
  PROPERTIES
  TIMEOUT 60
  )

# the heatmaps sent by the debug clients (docs/plan/2026-12-25-00_heatmap.md
# 4.5): the messages, their holder, the files of the debug clients (.dcl),
# and the limit of the memory
soccerwindow2_add_qt_test(debug_client_heatmap)
target_compile_definitions(test_debug_client_heatmap
  PRIVATE
  SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
  )
set_tests_properties(debug_client_heatmap
  PROPERTIES
  TIMEOUT 60
  )

# the bugs found in the work of the heatmaps
# (docs/plan/2026-12-25-00_heatmap.md 4.8): the places of the circles and the
# rectangles of the debug logs when the field is rotated, and the debug log
# kept by the window of the debug messages unless the offline client is run
soccerwindow2_add_qt_test(debug_log_painter)
soccerwindow2_add_qt_test(debug_message_window)
foreach(name debug_log_painter debug_message_window)
  target_compile_definitions(test_${name}
    PRIVATE
    SOCCERWINDOW2_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )
endforeach()
set_tests_properties(debug_log_painter debug_message_window
  PROPERTIES
  TIMEOUT 60
  )

# The screenshots of the manual of the formation editor
# (docs/formation-editor.md; docs/plan/2026-11-28-01_formation-editor-undo.md
# 4.3, D8): capture_formation_editor FORMATION_CONF OUTPUT_DIR. It is not a
# test, but the test formation_editor_capture runs it with the test formation
# so that it keeps working.
add_executable(capture_formation_editor
  capture_formation_editor.cpp
  )
target_link_libraries(capture_formation_editor
  PRIVATE
  soccerwindow2_gui
  Qt::Test
  )
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(capture_formation_editor PRIVATE -W -Wall)
endif()
add_test(NAME formation_editor_capture
  COMMAND capture_formation_editor
  ${CMAKE_CURRENT_SOURCE_DIR}/data/formation_undo.conf
  ${CMAKE_CURRENT_BINARY_DIR}/formation_editor_capture
  )
set_tests_properties(formation_editor_capture
  PROPERTIES
  TIMEOUT 60
  )

# MonitorClient with a real rcssserver. It runs only when the environment
# variable RCSSSERVER is set to the path of rcssserver, and is skipped
# (exit status 77) otherwise, e.g. in CI:
#   RCSSSERVER=/path/to/rcssserver ctest -R monitor_client_live --output-on-failure
soccerwindow2_add_qt_test(monitor_client_live)
set_tests_properties(monitor_client_live
  PROPERTIES
  TIMEOUT 120
  SKIP_RETURN_CODE 77
  )
