// -*-c++-*-

/*!
  \file options.h
  \brief global option holder class Header File.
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

#ifndef SOCCERWINDOW2_OPTIONS_H
#define SOCCERWINDOW2_OPTIONS_H

#include "point.h"
#include "agent_id.h"

#include <rcsc/types.h>
#include <rcsc/geom/vector_2d.h>

#include <algorithm>
#include <array>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

/*!
  \class Options
  \brief global option holder.
*/
class Options {
public:

    enum GrassType {
        GRASS_LINES,
        GRASS_CHECKER,
        GRASS_NORMAL,
    };

    enum PaintStyle {
        PAINT_DEFAULT,
        PAINT_RCSSMONITOR,
    };

    enum AgentSelectType {
        SELECT_FIX = 0 ,
        SELECT_AUTO_LEFT = 1,
        SELECT_AUTO_RIGHT = -1,
        SELECT_AUTO_ALL = 2,
        SELECT_COACH_LEFT = 3,
        SELECT_COACH_RIGHT = -3,
        SELECT_UNSELECT = 4,
    };

    enum FocusType {
        FOCUS_BALL,
        FOCUS_PLAYER,
        FOCUS_POINT, // include center
    };

    enum MouseMeasureMode {
        MEASURE_NO_MODE,
        MEASURE_BALL_MOVE,
        MEASURE_PLAYER_MOVE,
    };

    //! the colors of the values of the heatmaps, from the minimum to the maximum
    enum HeatmapColors {
        HEATMAP_THERMO, //!< black, blue, light blue, green, yellow and red
        HEATMAP_INFERNO, //!< black, purple, orange and light yellow: always getting lighter
        HEATMAP_RED, //!< light yellow, orange and dark red: always getting darker
        HEATMAP_BLUE_RED, //!< blue for the negative values, white at 0, and red for the positive values
    };

    //! what a heatmap is read from. That of each source is chosen and drawn by
    //! itself (docs/plan/2026-12-25-00_heatmap.md D11)
    enum HeatmapSource {
        HEATMAP_FILE, //!< the file of heatmaps (heatmapFile())
        HEATMAP_DEBUG_LOG, //!< the debug log of the agent selected (selectedAgent())
        HEATMAP_DEBUG_CLIENT, //!< the debug client of the agent selected (docs/plan/2026-12-25-00_heatmap.md 4.5)
    };

    //! all the sources, in the order in which their heatmaps are drawn, from the bottom
    static constexpr HeatmapSource HEATMAP_SOURCES[] = { HEATMAP_FILE, HEATMAP_DEBUG_LOG, HEATMAP_DEBUG_CLIENT };

    //! the values that have the first and the last colors of a heatmap
    //! (docs/plan/2026-12-25-00_heatmap.md S8)
    enum HeatmapRange {
        HEATMAP_RANGE_ALL, //!< the minimum and the maximum of all the frames. Not for HEATMAP_DEBUG_LOG (D14).
        HEATMAP_RANGE_FRAME, //!< the minimum and the maximum in the header of the heatmap of the frame shown (S37)
        HEATMAP_RANGE_FIXED, //!< HeatmapOptions::fixed_min_ and fixed_max_
    };

    //! color scheme of the widgets
    enum UIColorScheme {
        UI_COLOR_SCHEME_LIGHT, //!< the light palette
        UI_COLOR_SCHEME_SYSTEM, //!< the palette of the desktop (default)
        UI_COLOR_SCHEME_DARK, //!< the dark palette
    };


    static const double MIN_FIELD_SCALE;
    static const double MAX_FIELD_SCALE;

    static const double ZOOM_RATIO;

    static const int MIN_SCORE_BOARD_HEIGHT;
    static const int MAX_SCORE_BOARD_HEIGHT;

    static const int DEFAULT_TIMER_INTERVAL; //<! default logplayer timer step (ms).

    static const int CURSOR_TIMEOUT;

    /*!
      \struct ExportOptions
      \brief the options of the export on the command line, as given
      (docs/plan/2026-11-28-00_frame-export.md 4.5): texts, which ExportBatch
      checks and reads (the model uses no Qt). --export-range may be given
      again for more ranges (S13), and ParamMap of librcsc appends its values
      (docs/plan/2026-12-23-00_export-range-param-map.md S1).
      --export-image-prefix and --export-image-format are also the first
      values of the export dialog when a window is shown (D15).
    */
    struct ExportOptions {
        std::string video; //!< --export-video FILE
        std::string images; //!< --export-images DIR
        std::vector< std::string > ranges; //!< --export-range, all of them in the order given
        bool join = false; //!< --export-join
        std::string fps; //!< --export-fps
        std::string speed; //!< --export-speed
        std::string size; //!< --export-size
        std::string scale; //!< --export-scale
        std::string image_format; //!< --export-image-format
        std::string image_prefix; //!< --export-image-prefix
        std::string crf; //!< --export-crf
        std::string preset; //!< --export-preset
        std::string ffmpeg; //!< --ffmpeg
        std::vector< std::string > given; //!< the names of the options of the export given (without "--"), in the order

        //! whether this option was given
        bool isGiven( const std::string & name ) const
          {
              return std::find( given.begin(), given.end(), name ) != given.end();
          }
    };

    /*!
      \struct HeatmapOptions
      \brief which heatmap of a source is drawn, and how
      (docs/plan/2026-12-25-00_heatmap.md D11). The name, the colors and the
      opacity of HEATMAP_FILE have the options of the command line.
    */
    struct HeatmapOptions {
        bool is_shown_ = true;
        std::string name_; //!< the name of the heatmap to be drawn
        HeatmapColors colors_ = HEATMAP_INFERNO;
        double opacity_ = 0.8; //!< from 0 (transparent) to 1 (opaque)
        //! the part of the range of the values, from its minimum, that is faded into the ground:
        //! from 0 (not faded) to 1 (all of the range). Not used for HEATMAP_BLUE_RED.
        double fade_ = 0.25;
        bool is_smooth_ = false; //!< the colors between the centers of the cells are interpolated
        HeatmapRange range_ = HEATMAP_RANGE_ALL; //!< HEATMAP_RANGE_FRAME for HEATMAP_DEBUG_LOG and HEATMAP_DEBUG_CLIENT
        double fixed_min_ = 0.0; //!< the range of HEATMAP_RANGE_FIXED
        double fixed_max_ = 1.0;
        bool keeps_last_ = false; //!< the last heatmap before the frame is drawn in the frames that have none. Not for HEATMAP_DEBUG_LOG (D12).
        bool has_legend_ = true;
        bool has_border_ = true; //!< that of the grid that covers only a part of the pitch
        bool has_values_ = false; //!< the values are written in the cells (D6)
        bool has_numbers_ = false; //!< the numbers of the cells are written in them (D6)
        int decimals_ = 3; //!< the number of the decimal places of the values written (0 to 9)

        /*!
          \brief set the colors by their name in the settings and on the command line.
          \param name "thermo", "inferno", "red" or "blue-red"
          \return false if the name is unknown. the current value is kept.
        */
        bool setColors( const std::string & name );
        //! the name of the colors that setColors() reads
        std::string colorsName() const;
    };

private:

    //
    // monitor client options
    //
    bool M_connect;
    std::string M_host;
    int M_port;
    std::string M_transport; //!< "udp", "tcp" or "ws"
    std::string M_ws_path; //!< request path of the WebSocket transport
    int M_client_version;
    int M_wait_seconds;
    bool M_auto_quit_mode;
    bool M_kill_server;
    int M_server_pid;
    std::string M_server_path; //!< rcssserver command line path
    bool M_time_shift_replay;

    //
    // logplayer options
    //
    std::string M_game_log_filepath;
    bool M_auto_loop_mode;
    int M_timer_interval; //!< logplayer's timer interval. default 100[ms]

    //
    // window options
    //
    int M_pos_x;
    int M_pos_y;
    int M_width;
    int M_height;

    bool M_maximize;
    bool M_full_screen;

    std::string M_tool_bar_area;
    bool M_hide_menu_bar;
    bool M_hide_tool_bar;
    bool M_hide_status_bar;
    UIColorScheme M_ui_color_scheme;

    //
    // screen state
    //

    int M_canvas_width;
    int M_canvas_height;
    PointF M_field_center; //!< the screen point of field center
    double M_field_scale; //!< field scale rate
    int M_score_board_font_height;
    int M_score_board_height; //!< screen height of score board
    bool M_zoomed; //!< true if canvas scale is changed.
    //! showScoreBoard() when the field size was updated last (updateFieldSize())
    bool M_sized_with_score_board;
    //! paintStyle() when the field size was updated last (updateFieldSize())
    int M_sized_paint_style;

    FocusType M_focus_type;
    rcsc::Vector2D M_focus_point; //!< real coordinates

    int M_selected_number; //!< selected player's uniform number(if right side team, negative value is set)
    AgentSelectType M_agent_select_type; //!< player/coach selection type

    double M_team_graphic_scale; //!< scale for team graphic

    //
    // view options
    //

    bool M_anonymous_mode;
    GrassType M_field_grass_type;
    PaintStyle M_paint_style;
    bool M_keepaway_mode;

    bool M_anti_aliasing;
    bool M_gradient;
    bool M_cursor_hide;

    bool M_reverse_side;
    bool M_player_reverse_draw;

    bool M_show_score_board;
    bool M_show_team_graphic;
    bool M_show_flags; // no cmd line option
    bool M_show_draw_data; // no cmd line option
    std::array< HeatmapOptions, std::size( HEATMAP_SOURCES ) > M_heatmap_options; //!< of each HeatmapSource
    bool M_show_grid_coord; // no cmd line option
    int M_grid_step; // no cmd line option

    bool M_show_ball; // no cmd line option
    bool M_show_players; // no cmd line option
    bool M_show_player_number;
    bool M_show_player_type;
    bool M_show_view_area;
    bool M_show_focus_point;
    bool M_show_illegal_defense_state;
    bool M_show_pointto;
    bool M_show_attentionto;
    bool M_show_stamina;
    bool M_show_stamina_capacity;
    bool M_show_body_shadow; // no cmd line option
    bool M_show_catchable_area; // no cmd line option
    bool M_show_tackle_area; // no cmd line option
    bool M_show_kick_accel_area; // no cmd line option
    bool M_show_offside_line; // no cmd line option
    bool M_show_card;

    // object size

    bool M_enlarge_mode;
    double M_ball_size;
    double M_player_size;
    double M_focus_point_size;

    // computational geometry

    bool M_show_voronoi_diagram; // no cmd line option
    bool M_show_delaunay_triangulation; // no cmd line option
    rcsc::SideID M_voronoi_target; // no cmd line option

    // objects

    bool M_ball_auto_trace; // no cmd line option
    int M_ball_trace_start; // no cmd line option
    int M_ball_trace_end; // no cmd line option

    bool M_player_auto_trace; // no cmd line option
    int M_player_trace_start; // no cmd line option
    int M_player_trace_end; // no cmd line option

    int M_auto_trace_start; // no cmd line option
    int M_auto_trace_period; // no cmd line option

    bool M_line_trace; // no cmd line option

    int M_ball_future_cycle; // no cmd line option
    int M_player_future_cycle; // no cmd line option

    int M_player_movable_cycle; // no cmd line option

    //
    // debug server options
    //
    bool M_debug_server_mode;
    int M_debug_server_port;
    std::string M_debug_log_dir; //!< default dir to search debug log

    //
    // debug view options
    //
    bool M_show_debug_view;
    bool M_show_debug_view_ball;
    bool M_show_debug_view_self;
    bool M_show_debug_view_teammates;
    bool M_show_debug_view_opponents;
    bool M_show_debug_view_comment;
    bool M_show_debug_view_shape;
    bool M_show_debug_view_target;
    bool M_show_debug_view_message;
    bool M_show_debug_log_objects;

    // mark assignment editor options
    bool M_show_mark_assignment_view; // no cmd line option

    //
    // offline team command
    //
    std::string M_offline_team_command_left;
    std::string M_offline_team_command_right;

    //
    // the export on the command line
    //
    ExportOptions M_export_options;

    //
    // files
    //
    std::string M_intercept_decision_file;
    std::string M_intercept_evaluate_file;

    std::string M_draw_data_file;
    std::string M_heatmap_file;

    // flag variable. if true, soccerwindow2 is a monitor client mode
    bool M_monitor_client_mode; // no cmd line option


    //
    // mouse measure
    //
    MouseMeasureMode M_mouse_measure_mode; // no cmd line option
    double M_mouse_measure_first_length; // no cmd line option

    //
    // formation editor
    //

    // flag variable. if true, soccerwindow2 works a formation editor.
    bool M_fedit_mode;  // no cmd line option

    //
    // formation editor: file path
    //
    std::string M_fedit_conf_file;
    std::string M_fedit_data_file;
    std::string M_fedit_background_file;

    //
    // formation editor: mode options
    //
    bool M_fedit_ball_sync_move; // no cmd line option
    bool M_fedit_player_auto_move; // no cmd line option
    bool M_fedit_data_auto_select; // no cmd line option
    bool M_fedit_pair_mode; // no cmd line option
    bool M_fedit_snap_mode; // no cmd line option
    double M_fedit_grid_size; // no cmd line option
    //
    // formation editor: view options
    //
    double M_fedit_opacity;
    bool M_fedit_show_background_data; // no cmd line option
    bool M_fedit_show_index; // no cmd line option
    bool M_fedit_show_triangulation; // no cmd line option
    bool M_fedit_show_circumcircle; // no cmd line option
    bool M_fedit_show_shoot_lines; // no cmd line option
    bool M_fedit_show_free_kick_circle; // no cmd line option
    bool M_fedit_show_goalie_movable_area; // no cmd line option

    //! private access for singleton
    Options();

public:
    Options( const Options & ) = delete;
    Options & operator=( const Options & ) = delete;

    ~Options();

    static
    Options & instance();

    /*!
      \brief analyze command line options
    */
    bool parseCmdLine( int argc,
                       char ** argv );

    void setGameLogFilePath( const std::string & filepath ) { M_game_log_filepath = filepath; }
    void setKillServer( bool on ) { M_kill_server = on; }
    void setServerPID( const int pid ) { M_server_pid = pid; }
    void setMonitorClientMode( bool on ) { M_monitor_client_mode = on; }
    void setDebugLogDir( const std::string & dir ) { M_debug_log_dir = dir; }

    //
    // monitor client options
    //

    bool connect() const { return M_connect; }
    const std::string & host() const { return M_host; }
    int port() const { return M_port; }
    void setPort( const int port ) { M_port = port; }

    //! the transport to connect to rcssserver: "udp", "tcp" or "ws"
    const std::string & transport() const { return M_transport; }
    /*!
      \brief set the transport.
      \param name "udp", "tcp", "ws" or "websocket". case insensitive.
      \return false if the name is unknown. the current value is kept.
     */
    bool setTransport( const std::string & name );

    const std::string & wsPath() const { return M_ws_path; }
    void setWSPath( const std::string & path ) { M_ws_path = path; }

    int clientVersion() const { return M_client_version; }
    int waitSeconds() const { return M_wait_seconds; }
    bool autoQuitMode() const { return M_auto_quit_mode; }
    bool killServer() const { return M_kill_server; }
    int serverPID() const { return M_server_pid; }
    const std::string & serverPath() const { return M_server_path; }

    bool monitorClientMode() const { return M_monitor_client_mode; }

    //
    // debug server options
    //

    bool debugServerMode() const { return M_debug_server_mode; }
    int debugServerPort() const { return M_debug_server_port; }
    const std::string & debugLogDir() const { return M_debug_log_dir; }

    //
    // logplayer options
    //

    const std::string & gameLogFilePath() const { return M_game_log_filepath; }
    bool timeShiftReplay() const { return M_time_shift_replay; }
    bool autoLoopMode() const { return M_auto_loop_mode; }
    int timerInterval() const { return M_timer_interval; }

    //
    // window options
    //

    void setFramePos( const int pos_x,
                      const int pos_y )
      {
          M_pos_x = pos_x;
          M_pos_y = pos_y;
      }

    void setFrameSize( const int width,
                       const int height )
      {
          M_width = width;
          M_height = height;
      }

    int framePosX() const { return M_pos_x; }
    int framePosY() const { return M_pos_y; }
    int frameWidth() const { return M_width; }
    int frameHeight() const { return M_height; }

    bool maximize() const { return M_maximize; }
    bool fullScreen() const { return M_full_screen; }

    const std::string & toolBarArea() const { return M_tool_bar_area; }

    bool hideMenuBar() const { return M_hide_menu_bar;}
    bool hideToolBar() const { return M_hide_tool_bar; }
    bool hideStatusBar() const { return M_hide_status_bar; }

    void setUIColorScheme( UIColorScheme value ) { M_ui_color_scheme = value; }
    UIColorScheme uiColorScheme() const { return M_ui_color_scheme; }

    //
    // screen state
    //

    int canvasWidth() const { return M_canvas_width; }
    int canvasHeight() const { return M_canvas_height; }

    void setScoreBoardFontHeight( const int pixel ) { M_score_board_font_height = pixel; }

    int scoreBoardHeight() const { return M_score_board_height; }

    /*!
      \brief the state of the view that changes when a frame is drawn
      (MainData::updateViewState()): kept and set back around drawing another
      frame, e.g. into an image (FrameScope. docs/plan/2026-11-28-00_frame-export.md
      4.1, S4). The zoom and the type of the focus are not changed by drawing.
    */
    struct ViewState {
        double field_scale;
        PointF field_center;
        int canvas_width;
        int canvas_height;
        int score_board_height;
        bool sized_with_score_board;
        int sized_paint_style;
        rcsc::Vector2D focus_point;
        int selected_number;
    };
    ViewState viewState() const
      {
          return ViewState{ M_field_scale, M_field_center,
                            M_canvas_width, M_canvas_height,
                            M_score_board_height,
                            M_sized_with_score_board, M_sized_paint_style,
                            M_focus_point, M_selected_number };
      }
    //! set the state back, e.g. after drawing a frame into an image (FrameScope)
    void setViewState( const ViewState & s )
      {
          M_field_scale = s.field_scale;
          M_field_center = s.field_center;
          M_canvas_width = s.canvas_width;
          M_canvas_height = s.canvas_height;
          M_score_board_height = s.score_board_height;
          M_sized_with_score_board = s.sized_with_score_board;
          M_sized_paint_style = s.sized_paint_style;
          M_focus_point = s.focus_point;
          M_selected_number = s.selected_number;
      }

    void zoomIn();
    void zoomOut();
    void fitToScreen();
    bool zoomed() const { return M_zoomed; }

    void setFieldScale( const double & scale );
    double fieldScale() const { return M_field_scale; }

    const PointF & fieldCenter() const { return M_field_center; }

    void setFocusPoint( const int screen_x,
                        const int screen_y );
    void updateFocusPoint( const double x,
                           const double y );
    const rcsc::Vector2D & focusPoint() const { return M_focus_point; }

    void unselectAgent();
    void setAgentSelectType( const AgentSelectType type );
    AgentSelectType agentSelectType() const { return M_agent_select_type; }
    bool isPlayerAutoSelect() const
      {
          return ( M_agent_select_type == SELECT_AUTO_LEFT
                   || M_agent_select_type == SELECT_AUTO_RIGHT );
      }
    void setSelectedNumber( rcsc::SideID side,
                            int unum )
      {
          M_selected_number = ( side == rcsc::LEFT ? unum : -unum );
      }
    int selectedNumber() const { return M_selected_number; }
    AgentID selectedAgent() const;
    bool isSelectedAgent( rcsc::SideID side,
                          int unum ) const
      {
          return ( M_selected_number == ( side == rcsc::LEFT ? unum : -unum ) );
      }

    double teamGraphicScale() const { return M_team_graphic_scale; }
    void setTeamGraphicScale( const double value )
      {
          M_team_graphic_scale = value;
          if ( value < 0.1 ) M_team_graphic_scale = 0.1;
          if ( value > 16.0 ) M_team_graphic_scale = 16.0;
      }

    //
    // view options
    //

    void toggleAnonymousMode() { M_anonymous_mode = ! M_anonymous_mode; }
    bool anonymousMode() const { return M_anonymous_mode; }

    void setFieldGrassType( GrassType value ) { M_field_grass_type = value; }
    GrassType fieldGrassType() const { return M_field_grass_type; }

    void setPaintStyle( PaintStyle value ) { M_paint_style = value; }
    PaintStyle paintStyle() const { return M_paint_style; }

    void toggleKeepawayMode() { M_keepaway_mode = ! M_keepaway_mode; }
    bool keepawayMode() const { return M_keepaway_mode; }

    void toggleAntiAliasing() { M_anti_aliasing = ! M_anti_aliasing; }
    bool antiAliasing() const { return M_anti_aliasing; }

    void toggleGradient() { M_gradient = ! M_gradient; }
    bool gradient() const { return M_gradient; }

    void toggleCursorHide() { M_cursor_hide = ! M_cursor_hide; }
    bool cursorHide() const { return M_cursor_hide; }

    void toggleReverseSide() { M_reverse_side = ! M_reverse_side; }
    bool reverseSide() const { return M_reverse_side; }
    double reverseValue() const { return ( M_reverse_side ? -1.0 : 1.0 ); }

    void togglePlayerReverseDraw() { M_player_reverse_draw = ! M_player_reverse_draw; }
    bool playerReverseDraw() const { return M_player_reverse_draw; }


    void toggleShowScoreBoard() { M_show_score_board = ! M_show_score_board; }
    bool showScoreBoard() const { return M_show_score_board; }

    void toggleShowTeamGraphic() { M_show_team_graphic = ! M_show_team_graphic; }
    bool showTeamGraphic() const { return M_show_team_graphic; }

    void toggleShowFlags() { M_show_flags = ! M_show_flags; }
    bool showFlags() const { return M_show_flags; }

    void toggleShowGridCoord() { M_show_grid_coord = ! M_show_grid_coord; }
    bool showGridCoord() const { return M_show_grid_coord; }

    void setGridStep( const int step ) { M_grid_step = step; }
    int gridStep() const { return M_grid_step; }

    void toggleShowBall() { M_show_ball = ! M_show_ball; }
    bool showBall() const { return M_show_ball; }

    void toggleShowPlayers() { M_show_players = ! M_show_players; }
    bool showPlayers() const { return M_show_players; }

    void toggleShowPlayerNumber() { M_show_player_number = ! M_show_player_number; }
    bool showPlayerNumber() const { return M_show_player_number; }

    void toggleShowPlayerType() { M_show_player_type = ! M_show_player_type; }
    bool showPlayerType() const { return M_show_player_type; }

    void toggleShowViewArea() { M_show_view_area = ! M_show_view_area; }
    bool showViewArea() const { return M_show_view_area; }

    void toggleShowFocusPoint() { M_show_focus_point = ! M_show_focus_point; }
    bool showFocusPoint() const { return M_show_focus_point; }

    void toggleShowIllegalDefenseState() { M_show_illegal_defense_state = ! M_show_illegal_defense_state; }
    bool showIllegalDefenseState() const { return M_show_illegal_defense_state; }

    void toggleShowPointto() { M_show_pointto = ! M_show_pointto; }
    bool showPointto() const { return M_show_pointto; }

    void toggleShowAttentionto() { M_show_attentionto = ! M_show_attentionto; }
    bool showAttentionto() const { return M_show_attentionto; }

    void toggleShowStamina() { M_show_stamina = ! M_show_stamina; }
    bool showStamina() const { return M_show_stamina; }

    void toggleShowStaminaCapacity() { M_show_stamina_capacity = ! M_show_stamina_capacity; }
    bool showStaminaCapacity() const { return M_show_stamina_capacity; }

    void toggleShowCard() { M_show_card = ! M_show_card; }
    bool showCard() const { return M_show_card; }

    void toggleShowBodyShadow() { M_show_body_shadow = ! M_show_body_shadow; }
    bool showBodyShadow() const { return M_show_body_shadow; }

    void toggleShowCatchableArea() { M_show_catchable_area = ! M_show_catchable_area; }
    bool showCatchableArea() const { return M_show_catchable_area; }

    void toggleShowTackleArea() { M_show_tackle_area = ! M_show_tackle_area; }
    bool showTackleArea() const { return M_show_tackle_area; }

    void toggleShowKickAccelArea() { M_show_kick_accel_area = ! M_show_kick_accel_area; }
    bool showKickAccelArea() const { return M_show_kick_accel_area; }

    void toggleShowOffsideLine() { M_show_offside_line = ! M_show_offside_line; }
    bool showOffsideLine() const { return M_show_offside_line; }

    void toggleShowDrawData() { M_show_draw_data = ! M_show_draw_data; }
    bool showDrawData() const { return M_show_draw_data; }

    //! the options of the heatmaps of a source, independent of those of the others
    HeatmapOptions & getHeatmapOptions( const HeatmapSource source ) { return M_heatmap_options[ source ]; }
    const HeatmapOptions & getHeatmapOptions( const HeatmapSource source ) const { return M_heatmap_options[ source ]; }

    //

    void toggleEnlargeMode() { M_enlarge_mode = ! M_enlarge_mode; }
    bool enlargeMode() const { return M_enlarge_mode; }

    void setBallSize( const double & size );
    const double & ballSize() const { return M_ball_size; }

    void setPlayerSize( const double & size );
    const double & playerSize() const { return M_player_size; }

    void setFocusPointSize( const double size );
    double focusPointSize() const { return M_focus_point_size; }

    void setFocusType( const FocusType type ) { M_focus_type = type; }
    FocusType focusType() const { return M_focus_type; }

    void toggleShowVoronoiDiagram() { M_show_voronoi_diagram = ! M_show_voronoi_diagram; }
    bool showVoronoiDiagram() const { return M_show_voronoi_diagram; }

    void toggleShowDelaunayTriangulation() { M_show_delaunay_triangulation = ! M_show_delaunay_triangulation; }
    bool showDelaunayTriangulation() const { return M_show_delaunay_triangulation; }

    void setVoronoiTarget( const rcsc::SideID side ) { M_voronoi_target = side; }
    rcsc::SideID voronoiTarget() const { return M_voronoi_target; }

    void toggleBallAutoTrace() { M_ball_auto_trace = ! M_ball_auto_trace; }
    bool ballAutoTrace() const { return M_ball_auto_trace; }

    void setBallTraceStart( const int cycle );
    int ballTraceStart() const { return M_ball_trace_start; }

    void setBallTraceEnd( const int cycle );
    int ballTraceEnd() const { return M_ball_trace_end; }

    bool showBallTrace() const
      {
          return ( ballAutoTrace()
                   || ( M_ball_trace_start < M_ball_trace_end ) );
      }

    void togglePlayerAutoTrace() { M_player_auto_trace = ! M_player_auto_trace; }
    bool playerAutoTrace() const { return M_player_auto_trace; }

    void setPlayerTraceStart( const int cycle );
    int playerTraceStart() const { return M_player_trace_start; }

    void setPlayerTraceEnd( const int cycle );
    int playerTraceEnd() const { return M_player_trace_end; }

    bool showPlayerTrace() const
      {
          return ( playerAutoTrace()
                   || ( M_player_trace_start < M_player_trace_end ) );
      }

    void setAutoTraceStart( const int start ) { M_auto_trace_start = start; }
    int autoTraceStart() const { return M_auto_trace_start; }

    void setAutoTracePeriod( const int period );
    int autoTracePeriod() const { return M_auto_trace_period; }

    void toggleLineTrace() { M_line_trace = ! M_line_trace; }
    bool lineTrace() const { return M_line_trace; }

    void setBallFutureCycle( const int cycle );
    int ballFutureCycle() const { return M_ball_future_cycle; }

    void setPlayerFutureCycle( const int cycle );
    int playerFutureCycle() const { return M_player_future_cycle; }

    void setPlayerMovableCycle( const int cycle );
    int playerMovableCycle() const { return M_player_movable_cycle; }

    //
    // debug view options
    //

    void toggleShowDebugView() { M_show_debug_view = ! M_show_debug_view; }
    bool showDebugView() const { return M_show_debug_view; }

    void toggleShowDebugViewBall() { M_show_debug_view_ball = ! M_show_debug_view_ball; }
    bool showDebugViewBall() const { return M_show_debug_view_ball; }

    void toggleShowDebugViewSelf() { M_show_debug_view_self = ! M_show_debug_view_self; }
    bool showDebugViewSelf() const { return M_show_debug_view_self; }

    void toggleShowDebugViewTeammates() { M_show_debug_view_teammates = ! M_show_debug_view_teammates; }
    bool showDebugViewTeammates() const { return M_show_debug_view_teammates; }

    void toggleShowDebugViewOpponents() { M_show_debug_view_opponents = ! M_show_debug_view_opponents; }
    bool showDebugViewOpponents() const { return M_show_debug_view_opponents; }

    void toggleShowDebugViewComment() { M_show_debug_view_comment = ! M_show_debug_view_comment; }
    bool showDebugViewComment() const { return M_show_debug_view_comment; }

    void toggleShowDebugViewShape() { M_show_debug_view_shape = ! M_show_debug_view_shape; }
    bool showDebugViewShape() const { return M_show_debug_view_shape; }

    void toggleShowDebugViewTarget() { M_show_debug_view_target = ! M_show_debug_view_target; }
    bool showDebugViewTarget() const { return M_show_debug_view_target; }

    void toggleShowDebugViewMessage() { M_show_debug_view_message = ! M_show_debug_view_message; }
    bool showDebugViewMessage() const { return M_show_debug_view_message; }

    void toggleShowDebugLogObjects() { M_show_debug_log_objects = ! M_show_debug_log_objects; }
    bool showDebugLogObjects() const { return M_show_debug_log_objects; }

    // mark assignment editor options
    void setMarkAssignmentView( const bool onoff ) { M_show_mark_assignment_view = onoff; }
    bool showMarkAssignmentView() const { return M_show_mark_assignment_view; }

    //
    // offline team command
    //
    const std::string & offlineTeamCommandLeft() const { return M_offline_team_command_left; }
    const std::string & offlineTeamCommandRight() const { return M_offline_team_command_right; }
    void setOfflineTeamCommandLeft( const std::string & str ) { M_offline_team_command_left = str; }
    void setOfflineTeamCommandRight( const std::string & str ) { M_offline_team_command_right = str; }

    //
    // the export on the command line
    //

    const ExportOptions & exportOptions() const { return M_export_options; }

    //
    // files
    //

    const std::string & interceptDecisionFile() const { return M_intercept_decision_file; }
    const std::string & interceptEvaluateFile() const { return M_intercept_evaluate_file; }
    const std::string & drawDataFile() const { return M_draw_data_file; }
    void setHeatmapFile( const std::string & path ) { M_heatmap_file = path; }
    const std::string & heatmapFile() const { return M_heatmap_file; }

    //
    // mouse measure
    //

    MouseMeasureMode mouseMeasureMode() const { return M_mouse_measure_mode; }
    void setMouseMeasureMode( const MouseMeasureMode mode ) { M_mouse_measure_mode = mode; }

    double mouseMeasureFirstLength() const { return M_mouse_measure_first_length; }
    void setMouseMeasureFirstLength( const double len ) { M_mouse_measure_first_length = len; }

    //
    // formation editor
    //
    const std::string & feditConfFile() const { return M_fedit_conf_file; }
    const std::string & feditDataFile() const { return M_fedit_data_file; }
    const std::string & feditBackgroundFile() const { return M_fedit_background_file; }

    bool feditMode() const { return M_fedit_mode; }
    void setFeditMode( const bool onoff ) { M_fedit_mode = onoff; }

    bool feditBallSyncMove() const { return M_fedit_ball_sync_move; }
    void setFeditBallSyncMove( const bool onoff ) { M_fedit_ball_sync_move = onoff; }
    bool feditPlayerAutoMove() const { return M_fedit_player_auto_move; }
    void setFeditPlayerAutoMove( const bool onoff ) { M_fedit_player_auto_move = onoff; }
    bool feditDataAutoSelect() const { return M_fedit_data_auto_select; }
    void setFeditDataAutoSelect( const bool onoff ) { M_fedit_data_auto_select = onoff; }
    bool feditPairMode() const { return M_fedit_pair_mode; }
    void setFeditPairMode( const bool onoff ) { M_fedit_pair_mode = onoff; }
    bool feditSnapMode() const { return M_fedit_snap_mode; }
    void setFeditSnapMode( const bool onoff ) { M_fedit_snap_mode = onoff; }
    double feditGridSize() const { return M_fedit_grid_size; }
    void setFeditGridSize( const double value ) { M_fedit_grid_size = value; }

    double feditOpacity() const { return M_fedit_opacity; }
    void setFeditOpacity( const double val ) { M_fedit_opacity = val; }

    bool feditShowBackgroundData() const { return M_fedit_show_background_data; }
    void setFeditShowBackgroundData( const bool onoff ) { M_fedit_show_background_data = onoff; }
    bool feditShowIndex() const { return M_fedit_show_index; }
    void setFeditShowIndex( const bool onoff ) { M_fedit_show_index = onoff; }
    bool feditShowTriangulation() const { return M_fedit_show_triangulation; }
    void setFeditShowTriangulation( const bool onoff ) { M_fedit_show_triangulation = onoff; }
    bool feditShowCircumcircle() const { return M_fedit_show_circumcircle; }
    void setFeditShowCircumcircle( const bool onoff ) { M_fedit_show_circumcircle = onoff; }
    bool feditShowShootLines() const { return M_fedit_show_shoot_lines; }
    void setFeditShowShootLines( const bool onoff ) { M_fedit_show_shoot_lines = onoff; }
    bool feditShowFreeKickCircle() const { return M_fedit_show_free_kick_circle; }
    void setFeditShowFreeKickCircle( const bool onoff ) { M_fedit_show_free_kick_circle = onoff; }
    bool feditShowGoalieMovableArea() const { return M_fedit_show_goalie_movable_area; }
    void setFeditShowGoalieMovableArea( const bool onoff ) { M_fedit_show_goalie_movable_area = onoff; }

    /*!
      \brief update parameters with canvas size
      \param canvas_width pixel of canvas width
      \param canvas_height pixel of canvas height
    */
    void updateFieldSize( const int canvas_width,
                          const int canvas_height );

private:

    void updateFieldCenter( const int canvas_width,
                            const int canvas_height );

    /*
      \brief update scoreboard size
      \param canvas_width canvas window width
      \param canvas_height canvas window height
    */
    void updateScoreBoardSize( const int canvas_width,
                               const int canvas_height );

public:


    /*!
      \brief scale input length to screen length.
      \param len real length
      \return screen pixel length
    */
    double scale( const double len ) const
      {
          return len * fieldScale();
      }

    /*!
      \brief convert 'x' to the screen coordinate X.
      \param abs_x real point
      \return screen point
    */
    double absScreenX( const double abs_x ) const
      {
          return fieldCenter().x + scale( abs_x );
      }

    /*!
      \brief convert 'x' to the screen coordinate X with reverse mode.
      \param x real point (may be reversed)
      \return screen point
    */
    double screenX( const double x ) const
      {
          return ( M_reverse_side
                   ? fieldCenter().x + scale( -x )
                   : fieldCenter().x + scale( x ) );
      }

    /*!
      \brief convert 'y' to the screen coordinate X.
      \param abs_y real point
      \return screen point
    */
    double absScreenY( const double abs_y ) const
      {
          return fieldCenter().y + scale( abs_y );
      }

    /*!
      \brief convert 'y' to the screen coordinate X.
      \param y real point (may be reversed)
      \return screen point
    */
    double screenY( const double y ) const
      {
          return ( M_reverse_side
                   ? fieldCenter().y + scale( -y )
                   : fieldCenter().y + scale( y ) );
      }

    /*!
      \brief convert 'x' of screen to field coordinate x
      \param x screen point value
      \return field real point value
     */
    double fieldX( const double x ) const
      {
          return ( x - fieldCenter().x ) / fieldScale();
      }

    /*!
      \brief convert 'y' of screen to field coordinate y
      \param y screen point value
      \return field real point value
     */
    double fieldY( const double y ) const
      {
          return ( y - fieldCenter().y ) / fieldScale();
      }

    /*!
      \brief convert screen point to the field real coordinate
      \param point screen point value
      \return field real point value
     */
    rcsc::Vector2D fieldPos( const Point & point ) const
      {
          return rcsc::Vector2D( fieldX( point.x ),
                                 fieldY( point.y ) );
      }

};

#endif
