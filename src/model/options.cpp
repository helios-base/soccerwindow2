// -*-c++-*-

/*!
  \file options.cpp
  \brief global option holder class Source File.
*/

/*
 *Copyright:

 Copyright (C) Hidehisa AKIYAMA

 This code is free software; you can redistribute it and/or modify
 it under the terms of the GNU General Public License as published by
 the Free Software Foundation; either version 3, or (at your option)
 any later version.

 This code is distributed in the hope that it will be useful,
 but WITHOUT ANY WARRANTY; without even the implied warranty of
 MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 GNU General Public License for more details.

 You should have received a copy of the GNU General Public License
 along with this code; see the file COPYING.  If not, write to
 the Free Software Foundation, 675 Mass Ave, Cambridge, MA 02139, USA.

 *EndCopyright:
 */

/////////////////////////////////////////////////////////////////////

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#ifndef PACKAGE_NAME
#define PACKAGE_NAME "soccerwindow2"
#endif
#ifndef VERSION
#define VERSION "unknown-version"
#endif

#include "options.h"

#include <rcsc/common/server_param.h>
#include <rcsc/param/param_map.h>
#include <rcsc/param/cmd_line_parser.h>
#include <rcsc/math_util.h>
#include <rcsc/version.h>

#include <iostream>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>

const double Options::MIN_FIELD_SCALE = 1.0;
const double Options::MAX_FIELD_SCALE = 5000.0;

const double Options::ZOOM_RATIO = 1.5;

const int Options::MIN_SCORE_BOARD_HEIGHT = 20;
const int Options::MAX_SCORE_BOARD_HEIGHT = 60;

const int Options::DEFAULT_TIMER_INTERVAL = 100;

const int Options::CURSOR_TIMEOUT = 5000;

namespace {

//! the names of Options::HeatmapColors, in its order
const char * const HEATMAP_COLORS_NAMES[] = { "thermo", "inferno", "red", "blue-red" };

}

/*-------------------------------------------------------------------*/
/*!
  singleton interface
*/
Options &
Options::instance()
{
    static Options s_instance;
    return s_instance;
}

/*-------------------------------------------------------------------*/
/*!

 */
Options::Options()
    // monitor client options
    : M_connect( false ),
      M_host( "127.0.0.1" ),
      M_port( 6000 ),
      M_transport( "udp" ),
      M_ws_path( "/monitor" ),
      M_client_version( 5 ),
      M_wait_seconds( 5 ),
      M_auto_quit_mode( false ),
      M_kill_server( false ),
      M_server_pid( 0 ),
      M_server_path( "rcssserver" ),
      M_time_shift_replay( true ),
      // logplayer options
      M_game_log_filepath( "" ),
      M_auto_loop_mode( false ),
      M_timer_interval( DEFAULT_TIMER_INTERVAL ),
      // window options
      M_pos_x( -1 ),
      M_pos_y( -1 ),
      M_width( -1 ),
      M_height( -1 ),
      M_maximize( false ),
      M_full_screen( false ),
      M_tool_bar_area( "top" ),
      M_hide_menu_bar( false ),
      M_hide_tool_bar( false ),
      M_hide_status_bar( false ),
      M_ui_color_scheme( UI_COLOR_SCHEME_SYSTEM ),
      // screen state
      M_canvas_width( -1 ),
      M_canvas_height( -1 ),
      M_field_center( 0.0, 0.0 ),
      M_field_scale( 8.0 ),
      M_score_board_font_height( 14 ),
      M_score_board_height( 0 ),
      M_zoomed( false ),
      M_sized_with_score_board( true ),
      M_sized_paint_style( PAINT_DEFAULT ),
      M_focus_type( FOCUS_POINT ),
      M_focus_point( 0.0, 0.0 ),
      M_selected_number( 0 ),
      M_agent_select_type( SELECT_UNSELECT ),
      M_team_graphic_scale( 1.0 ),
      // view options
      M_anonymous_mode( false ),
      M_field_grass_type( GRASS_NORMAL ),
      M_paint_style( PAINT_DEFAULT ),
      M_keepaway_mode( false ),
      M_anti_aliasing( true ),
      M_gradient( false ),
      M_cursor_hide( false ),
      M_reverse_side( false ),
      M_player_reverse_draw( false ),
      M_show_score_board( true ),
      M_show_team_graphic( true ),
      M_show_flags( false ),
      M_show_draw_data( true ),
      M_show_grid_coord( true ),
      M_grid_step( 0 ),
      M_show_ball( true ),
      M_show_players( true ),
      M_show_player_number( true ),
      M_show_player_type( false ),
      M_show_view_area( true ),
      M_show_focus_point( false ),
      M_show_illegal_defense_state( true ),
      M_show_pointto( true ),
      M_show_attentionto( false ),
      M_show_stamina( true ),
      M_show_stamina_capacity( false ),
      M_show_body_shadow( true ),
      M_show_catchable_area( false ),
      M_show_tackle_area( false ),
      M_show_kick_accel_area( false ),
      M_show_offside_line( false ),
      M_show_card( true ),
      M_enlarge_mode( true ),
      M_ball_size( 0.35 ),
      M_player_size( 0.0 ),
      M_focus_point_size( 2.0 ),
      M_show_voronoi_diagram( false ),
      M_show_delaunay_triangulation( false ),
      M_voronoi_target( rcsc::NEUTRAL ),
      M_ball_auto_trace( false ),
      M_ball_trace_start( 0 ),
      M_ball_trace_end( 0 ),
      M_player_auto_trace( false ),
      M_player_trace_start( 0 ),
      M_player_trace_end( 0 ),
      M_auto_trace_start( -10 ),
      M_auto_trace_period( 20 ),
      M_line_trace( true ),
      M_ball_future_cycle( 0 ),
      M_player_future_cycle( 0 ),
      M_player_movable_cycle( 0 ),
      // debug server options
      M_debug_server_mode( false ),
      M_debug_server_port( 6000 + 32 ),
      M_debug_log_dir( "/tmp" ),
      // debug view options
      M_show_debug_view( true ),
      M_show_debug_view_ball( true ),
      M_show_debug_view_self( true ),
      M_show_debug_view_teammates( true ),
      M_show_debug_view_opponents( true ),
      M_show_debug_view_comment( true ),
      M_show_debug_view_shape( true ),
      M_show_debug_view_target( true ),
      M_show_debug_view_message( true ),
      M_show_debug_log_objects( true ),
      // mark assignment editor options
      M_show_mark_assignment_view( false ),
      // offline team command
      M_offline_team_command_left( "" ),
      M_offline_team_command_right( "" ),
      // image save options
      // files
      M_intercept_decision_file( "intercept_decision.csv" ),
      M_intercept_evaluate_file( "intercept_evaluate.csv" ),
      M_draw_data_file( "" ),
      M_heatmap_file( "" ),
      // other options
      M_monitor_client_mode( false ),
      M_mouse_measure_mode( MEASURE_BALL_MOVE ),
      M_mouse_measure_first_length( -1.0 ),
      // formation editor
      M_fedit_mode( false ),
      M_fedit_ball_sync_move( false ),
      M_fedit_player_auto_move( true ),
      M_fedit_data_auto_select( true ),
      M_fedit_pair_mode( true ),
      M_fedit_snap_mode( true ),
      M_fedit_grid_size( 0.5 ),
      M_fedit_opacity( 0.7 ),
      M_fedit_show_background_data( true ),
      M_fedit_show_index( true ),
      M_fedit_show_triangulation( true ),
      M_fedit_show_circumcircle( false ),
      M_fedit_show_shoot_lines( false ),
      M_fedit_show_free_kick_circle( false )
{
    // the range of all the frames is not found for the debug logs
    // (docs/plan/2026-12-25-00_heatmap.md D14)
    getHeatmapOptions( HEATMAP_DEBUG_LOG ).range_ = HEATMAP_RANGE_FRAME;
    // that written by the agent, as in the debug logs (S45)
    getHeatmapOptions( HEATMAP_DEBUG_CLIENT ).range_ = HEATMAP_RANGE_FRAME;
}

/*-------------------------------------------------------------------*/
/*!

 */
Options::~Options()
{

}

/*-------------------------------------------------------------------*/
/*!

 */
bool
Options::setTransport( const std::string & name )
{
    std::string lower = name;
    std::transform( lower.begin(), lower.end(), lower.begin(),
                    []( unsigned char c ) { return static_cast< char >( std::tolower( c ) ); } );

    if ( lower == "udp"
         || lower == "tcp"
         || lower == "ws" )
    {
        M_transport = lower;
        return true;
    }

    if ( lower == "websocket" )
    {
        M_transport = "ws";
        return true;
    }

    return false;
}

/*-------------------------------------------------------------------*/
/*!

 */
bool
Options::HeatmapOptions::setColors( const std::string & name )
{
    const auto it = std::find( std::begin( HEATMAP_COLORS_NAMES ), std::end( HEATMAP_COLORS_NAMES ), name );
    if ( it == std::end( HEATMAP_COLORS_NAMES ) )
    {
        return false;
    }

    colors_ = static_cast< HeatmapColors >( std::distance( std::begin( HEATMAP_COLORS_NAMES ), it ) );
    return true;
}

/*-------------------------------------------------------------------*/
/*!

 */
std::string
Options::HeatmapOptions::colorsName() const
{
    return HEATMAP_COLORS_NAMES[ colors_ ];
}

/*-------------------------------------------------------------------*/
/*!
  analyze command line options
*/
bool
Options::parseCmdLine( int argc,
                       char ** argv )
{
    rcsc::ParamMap system_options( "System Options" );
    rcsc::ParamMap client_options( "Monitor Client Options" );
    rcsc::ParamMap logplayer_options( "Log Player Options" );
    rcsc::ParamMap window_options( "Window Options" );
    rcsc::ParamMap view_options( "View Options" );
    rcsc::ParamMap debug_server_options( "Debug Server Options" );
    rcsc::ParamMap debug_view_options( "Debug View Options" );
    rcsc::ParamMap export_options( "Export Options" );
    rcsc::ParamMap editor_options( "Formation Editor Options" );
    rcsc::ParamMap misc_options( "Miscellaneous Options" );

    bool help = false;
    bool version = false;
    std::string transport = M_transport;
    std::string geometry;
    std::string canvas_size;
    std::string field_grass_type;
    std::string paint_style;
    std::string ui_color_scheme;
    // the options of the heatmaps are for those of the file
    HeatmapOptions & heatmap = getHeatmapOptions( HEATMAP_FILE );
    std::string heatmap_colors = heatmap.colorsName();
    double heatmap_opacity = heatmap.opacity_;

    system_options.add()
        ( "help", "h",
          rcsc::BoolSwitch( &help ),
          "print this message." )
        ( "version", "v",
          rcsc::BoolSwitch( &version ),
          "print version." )
        ;

    client_options.add()
        ( "connect", "c",
          rcsc::BoolSwitch( &M_connect ),
          "start as a soccer monitor." )
        ( "host", "",
          &M_host,
          "set host name to be connected." )
        ( "port", "",
          &M_port,
          "set port number of rcssserver: server::port for udp,"
          " server::tcp_port for tcp, or server::ws_port for ws." )
        ( "transport", "",
          &transport,
#ifdef HAVE_QT_WEBSOCKETS
          "set the transport to connect to rcssserver: udp, tcp or ws."
#else
          "set the transport to connect to rcssserver: udp or tcp"
          " (ws is not available in this build)."
#endif
          " tcp and ws require the client version 3 or later, or -1." )
        ( "ws-path", "",
          &M_ws_path,
          "set the request path of the WebSocket transport: /monitor or /player." )
        ( "client-version", "",
          &M_client_version,
          "set a monitor client protocol version. -1 means the JSON format." )
        ( "wait-seconds", "",
          &M_wait_seconds,
          "set maximal seconds to wait a message from rcssserver." )
        ( "auto-quit-mode", "",
          rcsc::BoolSwitch( &M_auto_quit_mode ),
          "enable automatic quit after game end." )
        ( "kill-server", "",
          rcsc::BoolSwitch( &M_kill_server ),
          "kill rcssserver when soccerwindow2 is quit." )
        ( "server-pid", "",
          &M_server_pid,
          "set rcssserver process ID to kill it." )
        ( "server-path", "",
          &M_server_path,
          "set a rcssserver command line." )
        ( "time-shift-replay", "",
          &M_time_shift_replay,
          "enable time shift replay mode." )
        ;

    logplayer_options.add()
        ( "game-log", "l",
          &M_game_log_filepath,
          "set the path to Game Log file(.rcg) to be loaded.")
        ( "auto-loop-mode", "",
          rcsc::BoolSwitch( &M_auto_loop_mode ),
          "enable automatic replay loop." )
        ( "timer-interval", "",
          &M_timer_interval,
          "set the logplayer timer interval [msec]." )
        ;

    window_options.add()
        ( "geometry", "",
          &geometry,
          "specifies the window geometry ([WxH][+X+Y]). e.g. --geometry=1024x768+1+1" )
        //         ( "pos-x", "",
        //           &M_pos_x,
        //           "set left x position of the main window." )
        //         ( "pos-y", "",
        //           &M_pos_y,
        //           "set top y position of the main window." )
        //         ( "width", "",
        //           &M_width,
        //           "set width of the main window." )
        //         ( "height", "",
        //           &M_height,
        //           "set height of the main window." )
        ( "maximize", "",
          rcsc::BoolSwitch( &M_maximize ),
          "start with a maximized frame." )
        ( "full-screen", "",
          rcsc::BoolSwitch( &M_full_screen ),
          "start with a full screen frame." )
        ( "canvas-size", "",
          &canvas_size,
          "specifies the canvas size(WxH). e.g. --canvas-size=1024x768" )
        ( "tool-bar-area", "",
          &M_tool_bar_area,
          "specify the initial tool bar position {top,bottom,left,right}." )
        ( "hide-menu-bar", "",
          rcsc::BoolSwitch( &M_hide_menu_bar ),
          "start without a menu bar (available only by Qt3 version)." )
        ( "hide-tool-bar", "",
          rcsc::BoolSwitch( &M_hide_tool_bar ),
          "start without a tool bar." )
        ( "hide-status-bar", "",
          rcsc::BoolSwitch( &M_hide_status_bar ),
          "start without a status bar." )
        ( "ui-color-scheme", "",
          &ui_color_scheme,
          "set the color scheme of the widgets {system,light,dark}. The value selected from the menu is used by default." )
        ;

    view_options.add()
        ( "hide-cursor", "",
          rcsc::BoolSwitch( &M_cursor_hide ),
          "hide cursor icon if no operations" )
        ( "anonymous-mode", "",
          rcsc::BoolSwitch( &M_anonymous_mode ),
          "hide team names." )
        ( "paint-style", "",
          &paint_style,
          "set a paint style {default,rcssmonitor}." )
        ( "field-grass-type", "",
          &field_grass_type,
          "set a field grass type {mono,lines,checker}." )
        ( "keepaway-mode", "",
          rcsc::BoolSwitch( &M_keepaway_mode ),
          "start as a keepaway mode monitor." )
        ( "show-score-board", "",
          rcsc::BoolSwitch( &M_show_score_board ),
          "show score board." )
        ( "hide-score-board", "",
          rcsc::NegateSwitch( &M_show_score_board ),
          "hide score board." )
        ( "show-team-graphic", "",
          rcsc::BoolSwitch( &M_show_team_graphic ),
          "show team graphic." )
        ( "hide-team-graphic", "",
          rcsc::NegateSwitch( &M_show_team_graphic ),
          "hide team graphic." )
        ( "anti-aliasing", "",
          &M_anti_aliasing,
          "set an anti-aliasing draw mode (only for Qt4 version)." )
        ( "gradient", "",
          &M_gradient,
          "set a gradient draw mode (only for Qt4 version)." )
        ( "reverse-side", "",
          rcsc::BoolSwitch( &M_reverse_side ),
          "reverse left<->right." )
        ( "player-reverse-draw", "",
          rcsc::BoolSwitch( &M_player_reverse_draw ),
          "reverse the player draw order." )
        ( "show-player-number", "",
          rcsc::BoolSwitch( &M_show_player_number ),
          "show player\'s uniform number." )
        ( "hide-player-number", "",
          rcsc::NegateSwitch( &M_show_player_number ),
          "hide player\'s uniform number." )
        ( "show-player-type", "",
          rcsc::BoolSwitch( &M_show_player_type ),
          "show player\'s heterogeneous type ID." )
        ( "hide-player-type", "",
          rcsc::NegateSwitch( &M_show_player_type ),
          "hide player\'s heterogeneous type ID." )
        ( "show-view-area", "",
          rcsc::BoolSwitch( &M_show_view_area ),
          "show player\'s view area." )
        ( "hide-view-area", "",
          rcsc::NegateSwitch( &M_show_view_area ),
          "show player\'s view area." )
        ( "show-focus-point", "",
          rcsc::BoolSwitch( &M_show_focus_point ),
          "show player\'s view area." )
        ( "hide-focus-point", "",
          rcsc::NegateSwitch( &M_show_focus_point ),
          "hide player\'s focus point." )
        ( "show-illegal-defense-state", "",
          rcsc::BoolSwitch( &M_show_illegal_defense_state ),
          "show player\'s illegal defense state." )
        ( "show-pointto", "",
          rcsc::BoolSwitch( &M_show_pointto ),
          "show player\'s pointto information." )
        ( "hide-pointto", "",
          rcsc::NegateSwitch( &M_show_pointto ),
          "hide player\'s pointto information." )
        ( "show-attentionto", "",
          rcsc::BoolSwitch( &M_show_attentionto ),
          "show player\'s attentionto information." )
        ( "hide-attentionto", "",
          rcsc::NegateSwitch( &M_show_attentionto ),
          "hide player\'s attentionto information." )
        ( "show-stamina", "",
          rcsc::BoolSwitch( &M_show_stamina ),
          "show player\'s stamina." )
        ( "hide-stamina", "",
          rcsc::NegateSwitch( &M_show_stamina ),
          "hide player\'s stamina." )
        ( "show-stamina-capacity", "",
          rcsc::BoolSwitch( &M_show_stamina_capacity ),
          "show player\'s stamina capacity." )
        ( "hide-stamina-capacity", "",
          rcsc::NegateSwitch( &M_show_stamina_capacity ),
          "hide player\'s stamina capacity." )
        ( "show-card", "",
          rcsc::BoolSwitch( &M_show_card ),
          "show player\'s card status." )
        ( "hide-card", "",
          rcsc::NegateSwitch( &M_show_card ),
          "hide player\'s card status." )
        ( "enlarge-mode", "",
          rcsc::BoolSwitch( &M_enlarge_mode ),
          "show enlarged objects." )
        ( "ball-size", "",
          &M_ball_size,
          "set a ball radius in enlarge mode." )
        ( "player-size", "",
          &M_player_size,
          "set a fixed player radius in enlarge mode." )
        ( "focus-point-size", "",
          &M_focus_point_size,
          "set the radius of the focus point." )
        ;

    debug_server_options.add()
        ( "debug-server-mode", "d",
          rcsc::BoolSwitch( &M_debug_server_mode ),
          "start as a debug server." )
        ( "debug-server-port", "",
          &M_debug_server_port,
          "set port number for the debug server." )
        ( "debug-log-dir", "",
          &M_debug_log_dir,
          "set the default log file location." )
        ( "offline-team-command-left", "",
          &M_offline_team_command_left,
          "set an offline team command for the left team." )
        ( "offline-team-command-right", "",
          &M_offline_team_command_right,
          "set an offline team command for the right team." )
        ;

    debug_view_options.add()
        ( "show-debug-view", "",
          rcsc::BoolSwitch( &M_show_debug_view ),
          "show debug view information.")
        ( "hide-debug-view", "",
          rcsc::NegateSwitch( &M_show_debug_view ),
          "hide debug view information.")
        ( "show-debug-view-ball", "",
          rcsc::BoolSwitch( &M_show_debug_view_ball ),
          "show debug view ball information.")
        ( "hide-debug-view-ball", "",
          rcsc::NegateSwitch( &M_show_debug_view_ball ),
          "hide debug view ball information.")
        ( "show-debug-view-self", "",
          rcsc::BoolSwitch( &M_show_debug_view_self ),
          "show debug view self information.")
        ( "hide-debug-view-self", "",
          rcsc::NegateSwitch( &M_show_debug_view_self ),
          "hide debug view self information.")
        ( "show-debug-view-teammates", "",
          rcsc::BoolSwitch( &M_show_debug_view_teammates ),
          "show debug view teammate information.")
        ( "hide-debug-view-teammates", "",
          rcsc::NegateSwitch( &M_show_debug_view_teammates ),
          "hide debug view teammate information.")
        ( "show-debug-view-opponents", "",
          rcsc::BoolSwitch( &M_show_debug_view_opponents ),
          "show debug view opponent information.")
        ( "hide-debug-view-opponents", "",
          rcsc::NegateSwitch( &M_show_debug_view_opponents ),
          "hide debug view opponent information.")
        ( "show-debug-view-comment", "",
          rcsc::BoolSwitch( &M_show_debug_view_comment ),
          "show debug view comment information.")
        ( "hide-debug-view-comment", "",
          rcsc::NegateSwitch( &M_show_debug_view_comment ),
          "hide debug view comment information.")
        ( "show-debug-view-shape", "",
          rcsc::BoolSwitch( &M_show_debug_view_shape ),
          "show debug view shape information.")
        ( "hide-debug-view-shape", "",
          rcsc::NegateSwitch( &M_show_debug_view_shape ),
          "hide debug view shape information.")
        ( "show-debug-view-target", "",
          rcsc::BoolSwitch( &M_show_debug_view_target ),
          "show debug view target information.")
        ( "hide-debug-view-target", "",
          rcsc::NegateSwitch( &M_show_debug_view_target ),
          "hide debug view target information.")
        ( "show-debug-view-message", "",
          rcsc::BoolSwitch( &M_show_debug_view_message ),
          "show debug view message information.")
        ( "hide-debug-view-message", "",
          rcsc::NegateSwitch( &M_show_debug_view_message ),
          "hide debug view message information.")
        ( "show-debug-log-objects", "",
          rcsc::BoolSwitch( &M_show_debug_log_objects ),
          "show misc data in debug log files.")
        ( "hide-debug-log-objects", "",
          rcsc::NegateSwitch( &M_show_debug_log_objects ),
          "hide misc data in debug log files.")
        ;

    // the export on the command line (docs/plan/2026-11-28-00_frame-export.md
    // 4.5): the texts as given, which ExportBatch checks. --export-range is a
    // std::vector< std::string > of librcsc's ParamMap, which appends all of
    // its values in the order given (docs/plan/2026-12-23-00_export-range-param-map.md
    // S1). The options are made again here before they are registered,
    // because ParamMap keeps the values already in the vector (S2). The
    // defaults are written in the help, not as the values (an option not
    // given is not in ExportOptions::given).
    M_export_options = ExportOptions();
    export_options.add()
        ( "export-video", "",
          &M_export_options.video,
          "export the game log as a video FILE (.mp4, .mov or .mkv) by ffmpeg,"
          " without a window, and quit." )
        ( "export-images", "",
          &M_export_options.images,
          "export the game log as images into DIR, without a window, and quit." )
        ( "export-range", "",
          &M_export_options.ranges,
          "a range to export: START-END (cycles, or 1234.3 for a stopped frame;"
          " an end may be empty), all, first-half, second-half, half-N, extra-N,"
          " penalties, game, or goals[:BEFORE:AFTER] (a range for each goal, from"
          " BEFORE seconds before it to AFTER seconds after it, the seconds of the"
          " playback, the stopped frames too; 10 and 5 by default)."
          " Given again for more ranges. (Default: all)" )
        ( "export-join", "",
          rcsc::BoolSwitch( &M_export_options.join ),
          "export the ranges in one video (or one sequence of images), not each"
          " in its own (FILE-NAME.ext, or DIR/NAME)." )
        ( "export-fps", "",
          &M_export_options.fps,
          "the images a second. (Default: 10)" )
        ( "export-speed", "",
          &M_export_options.speed,
          "how many times as fast as the game is played. (Default: 1)" )
        ( "export-size", "",
          &M_export_options.size,
          "the size of the images in pixels, WxH (even numbers for a video)."
          " (Default: 1280x720)" )
        ( "export-scale", "",
          &M_export_options.scale,
          "the device pixel ratio R: the images look as a view of their size / R,"
          " enlarged R times (the texts and the lines). (Default: the height / 720)" )
        ( "export-image-format", "",
          &M_export_options.image_format,
          "the format of the images: png or jpg. Without --export-video or"
          " --export-images, the first one of the export dialog. (Default: png)" )
        ( "export-image-prefix", "",
          &M_export_options.image_prefix,
          "the start of the names of the images. Without --export-video or"
          " --export-images, the first one of the export dialog. (Default: image-)" )
        ( "export-crf", "",
          &M_export_options.crf,
          "the quality of the video (CRF): 0 to 51, smaller is better and larger."
          " (Default: 18)" )
        ( "export-preset", "",
          &M_export_options.preset,
          "the encoding speed of the video: ultrafast, superfast, veryfast, faster,"
          " fast, medium, slow, slower or veryslow. (Default: medium)" )
        ( "ffmpeg", "",
          &M_export_options.ffmpeg,
          "the path of ffmpeg for --export-video. (Default: ffmpeg in the PATH)" )
        ;

    editor_options.add()
        ( "fedit-conf", "",
          &M_fedit_conf_file,
          "set a file path to the formation conf file.")
        ( "fedit-data", "",
          &M_fedit_data_file,
          "set a file path to the formation data file.")
        ( "fedit-back", "",
          &M_fedit_background_file,
          "set a file path to the background formation conf file.")
        ( "fedit-opacity", "",
          &M_fedit_opacity,
          "set the opacity value to draw formation information. [0.0, 1.0]")

        ;

    misc_options.add()
        //     ( "intercept-decision-file", "",
        //       &M_intercept_decision_file_path,
        //       "training data file for intercept decision." )
        //     ( "intercept-evaluate-file", "",
        //       &M_intercept_evaluate_file_path,
        //       "training data file for intercept evaluation." )
        ( "draw-data-file", "",
          &M_draw_data_file,
          "the path to an additiona draw data file")
        ( "heatmap-file", "",
          &M_heatmap_file,
          "the path to a file of heatmaps, drawn on the field (docs/heatmap.en.md)." )
        ( "heatmap", "",
          &heatmap.name_,
          "the name of the heatmap of the file to be drawn (default: the first one in the file)." )
        ( "heatmap-colors", "",
          &heatmap_colors,
          "the colors of the heatmap of the file: inferno, thermo, red or blue-red"
          " (default: the one chosen in the window of the heatmaps)." )
        ( "heatmap-opacity", "",
          &heatmap_opacity,
          "the opacity of the heatmap of the file: 0.0 (transparent) to 1.0"
          " (default: the one chosen in the window of the heatmaps)." )
        ;

    rcsc::CmdLineParser parser( argc, argv );

    parser.parse( system_options );
    parser.parse( client_options );
    parser.parse( logplayer_options );
    parser.parse( window_options );
    parser.parse( view_options );
    parser.parse( debug_server_options );
    parser.parse( debug_view_options );
    parser.parse( export_options );
    parser.parse( editor_options );
    parser.parse( misc_options );

    if ( help
         || parser.failed()
         //|| parser.positionalOptions().size() > 1
         )
    {
        if ( parser.failed() )
        {
            std::cout << "Detect unsupported options:\n";
            parser.printOptionNameArgs( std::cout, '\n' );
            std::cout << std::endl;
        }

        std::cout << "Usage: " << PACKAGE_NAME
                  << " [options ... ] [<GameLogFile>] [<Formation1st>] [Formation2nd]\n";
        system_options.printHelp( std::cout, false );
        client_options.printHelp( std::cout );
        logplayer_options.printHelp( std::cout );
        window_options.printHelp( std::cout );
        view_options.printHelp( std::cout );
        debug_server_options.printHelp( std::cout );
        debug_view_options.printHelp( std::cout );
        export_options.printHelp( std::cout, false );
        editor_options.printHelp( std::cout );
        misc_options.printHelp( std::cout );
        return false;
    }

    if ( version )
    {
        // the version of librcsc loaded, and that used to build if they
        // differ (docs/plan/2026-12-29-00_librcsc-version-check.md S6, D3)
        std::cout << PACKAGE_NAME << " Version " << VERSION << '\n'
                  << "librcsc Version " << rcsc::version();
        if ( ! rcsc::check_library_version() )
        {
            std::cout << " (" << PACKAGE_NAME << " is built with librcsc " << RCSC_VERSION_STRING << ')';
        }
        std::cout << std::endl;
        return false;
    }


    //
    // initialize other variables using parsed values.
    //

    // the options of the export given (--export-range as many times as given)
    for ( const std::string & name : parser.parsedOptionNames() )
    {
        if ( export_options.findLongName( name ) )
        {
            M_export_options.given.push_back( name );
        }
    }
    // the format of the images, for the export and for the export dialog (D15)
    if ( M_export_options.isGiven( "export-image-format" ) )
    {
        std::string format = M_export_options.image_format;
        std::transform( format.begin(), format.end(), format.begin(),
                        []( unsigned char c ) { return static_cast< char >( std::tolower( c ) ); } );
        if ( format != "png" && format != "jpg" && format != "jpeg" )
        {
            std::cerr << "--export-image-format " << M_export_options.image_format
                      << ": png or jpg is expected." << std::endl;
            return false;
        }
    }

    if ( ! setTransport( transport ) )
    {
        std::cerr << "Unsupported transport [" << transport << "]."
                  << " It must be udp, tcp or ws." << std::endl;
        return false;
    }

    if ( ! heatmap.setColors( heatmap_colors ) )
    {
        std::cerr << "--heatmap-colors " << heatmap_colors
                  << ": inferno, thermo, red or blue-red is expected." << std::endl;
        return false;
    }

    if ( ! ( 0.0 <= heatmap_opacity && heatmap_opacity <= 1.0 ) ) // NaN too
    {
        std::cerr << "--heatmap-opacity " << heatmap_opacity
                  << ": a number from 0.0 to 1.0 is expected." << std::endl;
        return false;
    }
    heatmap.opacity_ = heatmap_opacity;

    for ( const std::string & opt : parser.positionalOptions() )
    {
        if ( ( opt.length() > 4 && opt.ends_with( ".rcg" ) )
             || ( opt.length() > 7 && opt.ends_with( ".rcg.gz" ) ) )
        {
            if ( ! M_game_log_filepath.empty() )
            {
                std::cerr << "You set several game log files." << std::endl;
                return false;
            }
            M_game_log_filepath = opt;
        }
        else if ( opt.length() > 5 && opt.ends_with( ".conf" ) )
        {
            if ( M_fedit_conf_file.empty() )
            {
                M_fedit_conf_file = opt;
                //std::cerr << "foreground formation = [" << opt << "]" << std::endl;
            }
            else if ( M_fedit_background_file.empty() )
            {
                M_fedit_background_file = opt;
                //std::cerr << "background formation = [" << opt << "]"<< std::endl;
            }
            else
            {
                std::cerr << "You set too many formation files." << std::endl;
                return false;
            }
        }
        else
        {
            std::cerr << "Unsupported file: [" << opt << "]" << std::endl;
            return false;
        }
    }
    // if ( M_game_log_file_path.empty()
    //      && ! parser.positionalOptions().empty() )
    // {
    //     M_game_log_file_path = parser.positionalOptions().front();
    // }

    if ( M_timer_interval < 0 )
    {
        std::cerr << "Illegal timer interval " << M_timer_interval
                  << ". set default value." << std::endl;
        M_timer_interval = DEFAULT_TIMER_INTERVAL;
    }

    if ( M_timer_interval < 5 )
    {
        std::cerr << "Too small timer interval " << M_timer_interval
                  << ". The minimum value is 5 [ms]." << std::endl;
        M_timer_interval = 5;
    }

    if ( M_timer_interval > 5000 )
    {
        std::cerr << "Too huge timer interval " << M_timer_interval
                  << ". The maximum value is 5000 [ms]." << std::endl;
        M_timer_interval = 5000;
    }

    if ( ! geometry.empty() )
    {
        int w = -1, h = -1;
        int x = -1, y = -1;

        int num = std::sscanf( geometry.c_str(),
                               " %d x %d %d %d " ,
                               &w, &h, &x, &y );
        //std::cerr << "geometry = " << geometry
        //          << "  param_num=" << num
        //          << " width=" << w << " height=" << h
        //          << " x=" << x << " y=" << y
        //          << std::endl;
        if ( num == 4 || num == 2 )
        {
            if ( w <= 0 || h <= 0 )
            {
                std::cerr << "Illegal window size [" << geometry
                          << "]" << std::endl;
            }
            else
            {
                M_width = w;
                M_height = h;
                M_pos_x = x;
                M_pos_y = y;
            }
        }
        else if ( std::sscanf( geometry.c_str(),
                               " %d %d " ,
                               &x, &y ) == 2 )
        {
            //std::cerr << "only pos = "
            //          << " x=" << x
            //          << " y=" << y
            //          << std::endl;
            M_pos_x = x;
            M_pos_y = y;
        }
        else
        {
            std::cerr << "Illegal window geometry [" << geometry
                      << "]" << std::endl;
        }
    }

    if ( ! canvas_size.empty() )
    {
        int w = -1, h = -1;
        if ( std::sscanf( canvas_size.c_str(),
                          " %d x %d ",
                          &w, &h ) == 2
             && w > 1
             && h > 1 )
        {
            M_canvas_width = w;
            M_canvas_height = h;
        }
        else
        {
            std::cerr << "Illegal canvas size [" << canvas_size
                      << "]" << std::endl;
        }
    }

    if ( ! field_grass_type.empty() )
    {
        if ( field_grass_type == "mono" )
        {
            M_field_grass_type = GRASS_NORMAL;
        }
        else if ( field_grass_type == "lines" )
        {
            M_field_grass_type = GRASS_LINES;
        }
        else if ( field_grass_type == "checker" )
        {
            M_field_grass_type = GRASS_CHECKER;
        }
        else
        {
            std::cerr << "Unsupported field grass type name ["
                      << field_grass_type << "]"
                      << std::endl;
        }
    }

    if ( ! ui_color_scheme.empty() )
    {
        if ( ui_color_scheme == "light" )
        {
            M_ui_color_scheme = UI_COLOR_SCHEME_LIGHT;
        }
        else if ( ui_color_scheme == "dark" )
        {
            M_ui_color_scheme = UI_COLOR_SCHEME_DARK;
        }
        else if ( ui_color_scheme == "system" )
        {
            M_ui_color_scheme = UI_COLOR_SCHEME_SYSTEM;
        }
        else
        {
            std::cerr << "Unsupported ui color scheme ["
                      << ui_color_scheme << "]"
                      << std::endl;
        }
    }

    if ( ! paint_style.empty() )
    {
        if ( paint_style == "default"
             || paint_style == "soccerwindow2" )
        {
            M_paint_style = PAINT_DEFAULT;
        }
        else if ( paint_style == "rcssmonitor" )
        {
            M_paint_style = PAINT_RCSSMONITOR;
        }
        else
        {
            std::cerr << "Unsupported draw type name ["
                      << paint_style << "]"
                      << std::endl;
        }
    }

    if ( M_ball_size <= 0.001 ) M_ball_size = 0.001;

    if ( M_player_size < 0.0 ) M_player_size = 0.0;

    if ( M_focus_point_size < 0.1 ) M_focus_point_size = 0.1;

    return true;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::updateFieldSize( const int canvas_width,
                          const int canvas_height )
{
    // the items shown when the scale was fit are members (a part of
    // ViewState), not static variables: drawing another frame into an image
    // changes them, and they are set back with the rest of the view
    // (docs/plan/2026-11-28-00_frame-export.md 4.1, S4)
    if ( M_canvas_width != canvas_width
         || M_canvas_height != canvas_height
         || showScoreBoard() != M_sized_with_score_board
         || static_cast< int >( paintStyle() ) != M_sized_paint_style )
    {
        M_canvas_width = canvas_width;
        M_canvas_height = canvas_height;

        M_sized_with_score_board = showScoreBoard();
        M_sized_paint_style = static_cast< int >( paintStyle() );
        // adjust score board size
        updateScoreBoardSize( canvas_width, canvas_height );

        // draw area height
        int field_height = canvas_height - scoreBoardHeight();

        // adjust field scale to window size.
        if ( ! zoomed() )
        {
            double total_pitch_l = ( rcsc::ServerParam::i().pitchLength()
                                     + rcsc::ServerParam::i().pitchMargin() * 2.0
                                     + 1.0 );
            double total_pitch_w = ( rcsc::ServerParam::i().pitchWidth()
                                     + rcsc::ServerParam::i().pitchMargin() * 2.0
                                     + 1.0 );

            M_field_scale = static_cast< double >( canvas_width ) / total_pitch_l;
            // automatically adjust a field scale
            if ( total_pitch_w * fieldScale() > field_height )
            {
                M_field_scale = static_cast< double >( field_height ) / total_pitch_w;
            }
            // check the scale threshold
            if ( fieldScale() < MIN_FIELD_SCALE )
            {
                M_field_scale = MIN_FIELD_SCALE;
            }

            M_field_scale = rint( M_field_scale * 100.0 ) / 100.0;
        }
    }

    updateFieldCenter( canvas_width, canvas_height );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::updateFieldCenter( const int canvas_width,
                            const int canvas_height )
{
    int field_height = canvas_height - scoreBoardHeight();

    M_field_center.x = canvas_width*0.5 - scale( focusPoint().x );
    M_field_center.y
        = scoreBoardHeight()
        + field_height*0.5
        - scale( focusPoint().y );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::updateScoreBoardSize( const int /*canvas_width*/,
                               const int canvas_height )
{
    if ( paintStyle() == Options::PAINT_RCSSMONITOR )
    {
        M_score_board_height = 0;
    }
    else if ( showScoreBoard() )
    {
        M_score_board_height = rcsc::bound( Options::MIN_SCORE_BOARD_HEIGHT,
                                            canvas_height / 40,
                                            Options::MAX_SCORE_BOARD_HEIGHT );
        if ( M_score_board_height < M_score_board_font_height + 4 )
        {
            M_score_board_height = M_score_board_font_height + 4;
        }
        if ( M_score_board_height > M_score_board_font_height + 10 )
        {
            M_score_board_height = M_score_board_font_height + 10;
        }
    }
    else
    {
        M_score_board_height = 0;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setBallSize( const double & size )
{
    if ( size < 0.001 ) return;
    M_ball_size = size;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setPlayerSize( const double & size )
{
    if ( size < 0.0 ) return;
    M_player_size = size;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setFocusPointSize( const double size )
{
    if ( size < 0.1 ) return;
    M_focus_point_size = size;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setBallTraceStart( const int cycle )
{
    if ( 0 <= cycle )
    {
        M_ball_trace_start = cycle;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setBallTraceEnd( const int cycle )
{
    if ( 0 <= cycle )
    {
        M_ball_trace_end = std::max( cycle, ballTraceStart() );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setPlayerTraceStart( const int cycle )
{
    if ( 0 <= cycle )
    {
        M_player_trace_start = cycle;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setPlayerTraceEnd( const int cycle )
{
    if ( 0 <= cycle )
    {
        M_player_trace_end = std::max( cycle, playerTraceStart() );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setAutoTracePeriod( const int period )
{
    M_auto_trace_period = rcsc::bound( 1, period, 100 );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setBallFutureCycle( const int cycle )
{
    M_ball_future_cycle = rcsc::bound( 0, cycle, 100 );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setPlayerFutureCycle( const int cycle )
{
    M_player_future_cycle = rcsc::bound( 0, cycle, 100 );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setPlayerMovableCycle( const int cycle )
{
    M_player_movable_cycle = rcsc::bound( 0, cycle, 30 );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::zoomIn()
{
    M_zoomed = true;
    M_field_scale *= ZOOM_RATIO;
    if ( M_field_scale > MAX_FIELD_SCALE )
    {
        M_field_scale = MAX_FIELD_SCALE;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::zoomOut()
{
    M_zoomed = true;
    M_field_scale /= ZOOM_RATIO;
    if ( M_field_scale < MIN_FIELD_SCALE )
    {
        M_field_scale = MIN_FIELD_SCALE;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::fitToScreen()
{
    if ( M_zoomed
         || focusType() != Options::FOCUS_POINT
         || focusPoint().x != 0.0
         || focusPoint().y != 0.0 )
    {
        M_focus_type = Options::FOCUS_POINT;
        M_focus_point.assign( 0.0, 0.0 );
        M_zoomed = false;

        int temp_width = M_canvas_width;
        M_canvas_width += 1;
        updateFieldSize( temp_width, M_canvas_height );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setFieldScale( const double & scale )
{
    if ( std::fabs( M_field_scale - scale ) > 0.01 )
    {
        M_field_scale = scale;
        if ( M_field_scale > MAX_FIELD_SCALE )
        {
            M_field_scale = MAX_FIELD_SCALE;
        }
        if ( M_field_scale < MIN_FIELD_SCALE )
        {
            M_field_scale = MIN_FIELD_SCALE;
        }
        M_zoomed = true;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setFocusPoint( const int screen_x,
                        const int screen_y )
{
    M_focus_type = Options::FOCUS_POINT;

    M_focus_point.x = fieldX( screen_x );
    M_focus_point.y = fieldY( screen_y );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::updateFocusPoint( const double x,
                           const double y )
{
    M_focus_point.assign( x, y );

    if ( M_reverse_side )
    {
        M_focus_point *= -1.0;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::unselectAgent()
{
    M_agent_select_type = Options::SELECT_UNSELECT;
    setSelectedNumber( rcsc::NEUTRAL, 0 );
    M_focus_type = Options::FOCUS_POINT;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
Options::setAgentSelectType( const Options::AgentSelectType type )
{
    if ( type != Options::SELECT_FIX
         && type == M_agent_select_type )
    {
        unselectAgent();
    }
    else
    {
        M_agent_select_type = type;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
AgentID
Options::selectedAgent() const
{
    if ( M_selected_number > 0 )
    {
        return AgentID( rcsc::LEFT, M_selected_number );
    }
    else if ( M_selected_number < 0 )
    {
        return AgentID( rcsc::RIGHT, - M_selected_number );
    }

    return AgentID();
}
