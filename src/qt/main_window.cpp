// -*-c++-*-

/*!
  \file main_window.cpp
  \brief main application window class Source File.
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

#include <QtGlobal>

#include <QtWidgets>

#include "main_window.h"
#include "ui_icon.h"

#include "color_setting_dialog.h"
#include "connect_dialog.h"
#include "draw_config.h"
#include "export_dialog.h"
#include "export_range_list.h"
#include "detail_dialog.h"
#include "font_setting_dialog.h"
#include "trainer_dialog.h"
#include "player_type_dialog.h"
#include "view_config_dialog.h"
#include "debug_message_window.h"
#include "debug_server.h"
#include "field_canvas.h"
#include "frame_image.h"
#include "formation_editor_window.h"
#include "heatmap_painter.h"
#include "heatmap_settings.h"
#include "heatmap_window.h"
#include "monitor_client.h"
#include "monitor_transport.h"
#include "label_editor_window.h"
#include "launcher_dialog.h"
#include "log_player.h"
#include "log_player_tool_bar.h"
#include "log_player_slider.h"
#include "dir_selector.h"
#include "shortcut_keys_dialog.h"
#include "simple_label_selector.h"
#include "mark_assignment_editor.h"
#include "ui_palette.h"
#include "ui_style.h"

#include "options.h"

#include <rcsc/common/server_param.h>

#include <algorithm>
#include <iterator>
#include <string>
#include <iostream>
#include <sstream>
#include <cmath>
#include <cstring>
#include <set>

#include <csignal> // ::kill()
#include <cstdlib> // system()
#include <sys/types.h> // SIGINT

#ifndef PACKAGE_NAME
#define PACKAGE_NAME "soccerwindow2"
#endif

namespace {

/*-------------------------------------------------------------------*/
/*!
  \brief add the port number of the TCP or WebSocket transport to the
  arguments of rcssserver, because they are disabled by default.
  Nothing is added for UDP, or if the arguments already have it.
  \param args the arguments of rcssserver
*/
void
add_transport_port_arg( QStringList & args )
{
    const std::string & transport = Options::instance().transport();

    QString param;
    if ( transport == "tcp" )
    {
        param = QStringLiteral( "server::tcp_port" );
    }
    else if ( transport == "ws" )
    {
        param = QStringLiteral( "server::ws_port" );
    }
    else
    {
        return;
    }

    for ( const QString & arg : args )
    {
        if ( arg == param
             || arg.startsWith( param + QLatin1Char( '=' ) ) )
        {
            return;
        }
    }

    args << QStringLiteral( "%1=%2" ).arg( param ).arg( Options::instance().port() );
}

/*-------------------------------------------------------------------*/
/*!
  \brief get the name of the UI color scheme saved in ~/.soccerwindow2
*/
QString
ui_color_scheme_name( const Options::UIColorScheme scheme )
{
    switch ( scheme ) {
    case Options::UI_COLOR_SCHEME_LIGHT:
        return QStringLiteral( "light" );
    case Options::UI_COLOR_SCHEME_DARK:
        return QStringLiteral( "dark" );
    case Options::UI_COLOR_SCHEME_SYSTEM:
    default:
        break;
    }
    return QStringLiteral( "system" );
}

/*-------------------------------------------------------------------*/
/*!
  \brief get the UI color scheme from the name saved in ~/.soccerwindow2
  \return the color scheme. UI_COLOR_SCHEME_SYSTEM for an unknown name
*/
Options::UIColorScheme
ui_color_scheme_from_name( const QString & name )
{
    if ( name == QLatin1String( "light" ) )
    {
        return Options::UI_COLOR_SCHEME_LIGHT;
    }
    if ( name == QLatin1String( "dark" ) )
    {
        return Options::UI_COLOR_SCHEME_DARK;
    }
    return Options::UI_COLOR_SCHEME_SYSTEM;
}

}

/*-------------------------------------------------------------------*/
/*!

 */
MainWindow::MainWindow()
    : M_log_player( new LogPlayer( M_main_data, this ) ),
      M_log_player_tool_bar( nullptr ),
      M_detail_dialog( nullptr ),
      M_player_type_dialog( nullptr ),
      M_trainer_dialog( nullptr ),
      M_view_config_dialog( nullptr ),
      M_launcher_dialog( nullptr ),
      M_formation_editor_window( nullptr ),
      M_label_editor_window( nullptr ),
      M_simple_label_selector( nullptr ),
      M_mark_assignment_editor( nullptr ),
      M_debug_message_window( nullptr ),
      M_export_dialog( nullptr ),
      M_export_ranges( new ExportRangeList( this ) ),
      M_heatmap_window( nullptr ),
      M_monitor_client( nullptr ),
      M_debug_server( nullptr ),
      M_last_gamelog_dir( "" ),
      M_last_connected_host( "127.0.0.1" ),
      M_system_palette( QApplication::palette() )
{
    // found by the name (QObject::findChild()) in the tests, with no accessor (S18)
    M_export_ranges->setObjectName( "export_ranges" );

    readSettings();

    createActions();
    readShortcutKeysSettings();

    createMenus();
    createToolBars();
    createStatusBar();
    // central widget
    createFieldCanvas();
    // control dialogs
    createViewConfigDialog();

    connect( M_log_player, SIGNAL( updated() ),
             this, SIGNAL( viewUpdated() ) );

    this->setWindowIcon( UIIcon::appIcon( "soccerwindow2" ) );
    this->setWindowTitle( tr( PACKAGE_NAME ) );

    this->setMinimumSize( 280, 220 );

    // this->setWindowOpacity( 0.5 ); // window transparency
    this->setAcceptDrops( true );
}

/*-------------------------------------------------------------------*/
/*!

 */
MainWindow::~MainWindow()
{
    //std::cerr << "delete MainWindow" << std::endl;

    if ( Options::instance().killServer() )
    {
        killServer();
    }
    saveSettings();
    saveShortcutKeysSettings();
    // the colors and the fonts of the view (not by DrawConfig at the exit:
    // the export from the command line writes nothing. S19)
    DrawConfig::instance().saveSettings();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::init()
{
    // Wrap the current style to emphasize the checked tool buttons.
    QApplication::setStyle( new UIStyle( QApplication::style()->objectName() ) );

    // The command line options have been parsed at this point.
    // This is called before the event loop starts, so the dark palette is never painted.
    applyUIColorScheme();

    this->resize( Options::instance().frameWidth() > 0
                  ? Options::instance().frameWidth()
                  : 640,
                  Options::instance().frameHeight() > 0
                  ? Options::instance().frameHeight()
                  : 480 );

    this->move( Options::instance().framePosX() >= 0
                ? Options::instance().framePosX()
                : this->x(),
                Options::instance().framePosY() >= 0
                ? Options::instance().framePosY()
                : this->y() );

    if ( Options::instance().hideToolBar() )
    {
        M_log_player_tool_bar->hide();
        //M_monitor_tool_bar->hide();
    }

    if ( Options::instance().hideStatusBar() )
    {
        this->statusBar()->hide();
    }

    if ( Options::instance().hideMenuBar() )
    {
        this->menuBar()->hide();
    }

    if ( ! Options::instance().drawDataFile().empty() )
    {
        openDrawData( QString::fromStdString( Options::instance().drawDataFile() ) );
    }

    if ( ! Options::instance().heatmapFile().empty() )
    {
        const Options::HeatmapOptions & heatmap = Options::instance().getHeatmapOptions( Options::HEATMAP_FILE );
        const QString name = QString::fromStdString( heatmap.name_ );
        openHeatmap( QString::fromStdString( Options::instance().heatmapFile() ) );
        const QString chosen = QString::fromStdString( heatmap.name_ );
        if ( ! name.isEmpty()
             && chosen != name )
        {
            QMessageBox::warning( this,
                                  tr( "Warning" ),
                                  tr( "The heatmap [%1] is not in the file. [%2] is drawn." ).arg( name, chosen ),
                                  QMessageBox::Ok, QMessageBox::NoButton );
        }
    }

    if ( ! Options::instance().gameLogFilePath().empty() )
    {
        //openRCG( QString::fromStdString( Options::instance().gameLogFilePath() ) );
        // this as the context: the timer is canceled if the window is
        // destroyed before it (e.g. several windows made one after another
        // in a test)
        QTimer::singleShot( 100, this, [this]() { openRCG( QString::fromStdString( Options::instance().gameLogFilePath() ) ); } );
    }
    else if ( Options::instance().connect() )
    {
        std::string host = Options::instance().host();
        if ( host.empty() )
        {
            host = "127.0.0.1";
        }

        connectMonitorTo( host.c_str() );

        if ( Options::instance().debugServerMode() )
        {
            startDebugServer();
        }
    }

    if ( Options::instance().fullScreen() )
    {
        this->showFullScreen();
    }
    else if ( Options::instance().maximize() )
    {
        this->showMaximized();
    }
    else if ( Options::instance().canvasWidth() > 0
              && Options::instance().canvasHeight() > 0 )
    {
        resizeCanvas( QSize( Options::instance().canvasWidth(),
                             Options::instance().canvasHeight() ) );
    }


    if ( QApplication::setStyle( "plastique" ) )
    {
        const QList< QAction * > actions = M_style_act_group->actions();
        for ( QAction * action : actions )
        {
            if ( action->data().toString().toLower()
                 == QApplication::style()->objectName().toLower() )
            {
                action->setChecked( true );
                break;
            }
        }
    }

    //
    M_label_editor_window = new LabelEditorWindow( M_main_data, this );
    M_label_editor_window->hide();

    connect( M_label_editor_window, SIGNAL( cycleChanged( int ) ),
             M_log_player, SLOT( goToCycle( int ) ) );
    connect( M_label_editor_window, &LabelEditorWindow::featuresLogSelected,
             [this]()
               {
                   M_field_canvas->update();
               });
    //
    M_simple_label_selector = new SimpleLabelSelector( M_main_data, this );
    M_simple_label_selector->hide();
    connect( M_simple_label_selector, SIGNAL( cycleSelected( const rcsc::GameTime & ) ),
             M_log_player, SLOT( goToCycle( const rcsc::GameTime & ) ) );
    //
    M_mark_assignment_editor = new MarkAssignmentEditor( M_main_data, this );
    M_mark_assignment_editor->hide();
    connect( this, SIGNAL( viewUpdated() ),
             M_mark_assignment_editor, SLOT( syncTime() ) );
    connect( M_mark_assignment_editor, &MarkAssignmentEditor::viewUpdateRequested,
             [this]()             
               {
                   M_field_canvas->update();
               } );

    //
    M_formation_editor_window = new FormationEditorWindow( M_main_data, this );
    M_formation_editor_window->hide();

    connect( M_formation_editor_window, SIGNAL( editorUpdated() ),
             this, SIGNAL( viewUpdated() ) );
    connect( M_field_canvas, SIGNAL( feditObjectMoved() ),
             M_formation_editor_window, SLOT( updatePanel() ) );
    connect( M_field_canvas, SIGNAL( feditEdited() ),
             M_formation_editor_window, SLOT( updateUndoActions() ) );
    connect( M_log_player, &LogPlayer::updated,
             [this]()
               {
                   if ( Options::instance().feditBallSyncMove() )
                   {
                       M_formation_editor_window->updatePanel();
                   }
               } );

    //
    M_debug_message_window = new DebugMessageWindow( this,
                                                     M_main_data );
    connect( M_debug_message_window, SIGNAL( configured() ),
             this, SIGNAL( viewUpdated() ) );
    connect( M_debug_message_window, SIGNAL( timeSelected( const rcsc::GameTime & ) ),
             M_log_player, SLOT( goToCycle( const rcsc::GameTime & ) ) );

    M_debug_message_window->hide();

    //

    if ( M_formation_editor_window->openFilesByOption() )
    {
        M_formation_editor_window->show();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::readSettings()
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2",
                        QSettings::IniFormat );
    //QSettings settings( QSettings::IniFormat,
    //                    QSettings::UserScope,
    //                    PACKAGE_NAME );
    //QSettings settings( QSettings::NativeFormat,
    //                    QSettings::UserScope,
    //                    "rctools",
    //                    PACKAGE_NAME );

    settings.beginGroup( "Options" );

    if ( Options::instance().framePosX() < 0
         || Options::instance().framePosY() < 0 )
    {
        Options::instance().setFramePos( settings.value( "framePosX", -1 ).toInt(),
                                         settings.value( "framePosY", -1 ).toInt() );
    }

    if ( Options::instance().frameWidth() < 0
         || Options::instance().frameHeight() < 0 )
    {
        Options::instance().setFrameSize( settings.value( "frameWidth", -1 ).toInt(),
                                          settings.value( "frameHeight", -1 ).toInt() );
    }

    Options::instance().setTeamGraphicScale( settings.value( "team_graphic_scale", 1.0 ).toDouble() );

    // The command line option (--ui-color-scheme) overwrites this value later.
    Options::instance().setUIColorScheme( ui_color_scheme_from_name( settings.value( "ui_color_scheme", "system" ).toString() ) );

    // if ( Options::instance().gameLogFilePath().empty() )
    // {
    //     Options::instance().setGameLogFilePath( settings.value( "gameLogFilePath", "" )
    //                                             .toString()
    //                                             .toStdString() );
    // }

    //if ( Options::instance().debugLogDir().empty() )
    {
        Options::instance().setDebugLogDir( settings.value( "debugLogDir", "" )
                                            .toString()
                                            .toStdString() );
    }

    M_last_gamelog_dir = settings.value( "gameLogDir", "" ).toString();

    if ( Options::instance().offlineTeamCommandLeft().empty() )
    {
        Options::instance().setOfflineTeamCommandLeft( settings.value( "offline_team_command_left", "" )
                                                       .toString()
                                                       .toStdString() );
    }

    if ( Options::instance().offlineTeamCommandRight().empty() )
    {
        Options::instance().setOfflineTeamCommandRight( settings.value( "offline_team_command_right", "" )
                                                        .toString()
                                                        .toStdString() );
    }

    settings.endGroup();

    // The command line options overwrite some of them later. HeatmapWindow writes them.
    HeatmapSettings::read();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::saveSettings()
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2",
                        QSettings::IniFormat );
    //QSettings settings( QSettings::IniFormat,
    //                    QSettings::UserScope,
    //                    PACKAGE_NAME );
    //QSettings settings( QSettings::NativeFormat,
    //                    QSettings::UserScope,
    //                    "rctools",
    //                    PACKAGE_NAME );

    settings.beginGroup( "Options" );

    const Options & o = Options::instance();

    settings.setValue( "framePosX", this->x() );
    settings.setValue( "framePosY", this->y() );
    settings.setValue( "frameWidth", this->width() );
    settings.setValue( "frameHeight", this->height() );

    settings.setValue( "team_graphic_scale", o.teamGraphicScale() );

    //settings.setValue( "gameLogFilePath", QString::fromStdString( o.gameLogFilePath() ) );
    settings.setValue( "gameLogDir", M_last_gamelog_dir );
    settings.setValue( "debugLogDir", QString::fromStdString( o.debugLogDir() ) );

    settings.setValue( "offline_team_command_left", QString::fromStdString( o.offlineTeamCommandLeft() ) );
    settings.setValue( "offline_team_command_right", QString::fromStdString( o.offlineTeamCommandRight() ) );

    settings.endGroup();
}

/*-------------------------------------------------------------------*/
void
MainWindow::readShortcutKeysSettings()
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2",
                        QSettings::IniFormat );
    settings.beginGroup( "Shortcut" );

    for ( const QString & key : settings.childKeys() )
    {
        for ( QAction * act : this->actions() )
        {
            if ( act->objectName() == key )
            {
                act->setShortcut( QKeySequence::fromString( settings.value( key ).toString() ) );
            }
        }
    }

    settings.endGroup();
}


/*-------------------------------------------------------------------*/
void
MainWindow::saveShortcutKeysSettings()
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2",
                        QSettings::IniFormat );
    settings.beginGroup( "Shortcut" );

    for ( const QAction * act : this->actions() )
    {
        if ( act->objectName().isEmpty() )
        {
            std::cerr << "empty object name:" << act->text().toStdString() << std::endl;
            continue;
        }
        settings.setValue( act->objectName(), act->shortcut().toString() );
    }

    settings.endGroup();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActions()
{
    createActionsFile();
    createActionsMonitor();
    createActionsView();
    createActionsViewConfig();
    createActionsLogPlayer();
    createActionsEditor();
    createActionsDebug();
    createActionsHelp();

}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsFile()
{
    M_open_rcg_act = new QAction( UIIcon::fromName( "open_rcg" ),
                                  tr( "Open rcg file..." ), this );
    // The key combinations of the shortcuts are written as
    // QKeySequence( Qt::ControlModifier | Qt::Key_O ) in all the windows.
    // With Qt5, Qt::CTRL | Qt::Key_O is a bitwise operation between different
    // enumeration types, deprecated in C++20, and Qt::ControlModifier |
    // Qt::Key_O cannot be converted to QKeySequence without QKeySequence( ... )
    // (docs/plan/2026-12-18-00_cxx20-migration.md D9).
    M_open_rcg_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_O ) );
    M_open_rcg_act->setObjectName( "open_rcg" );
    M_open_rcg_act->setStatusTip( tr( "Open RoboCup Game Log file" ) );
    connect( M_open_rcg_act, SIGNAL( triggered() ), this, SLOT( openRCG() ) );
    this->addAction( M_open_rcg_act );
    //
    M_save_rcg_act = new QAction( UIIcon::fromName( "save" ),
                                  tr( "Save rcg file as..." ), this );
    M_save_rcg_act->setObjectName( "save_rcg" );
    M_save_rcg_act->setStatusTip( tr( "Save RoboCup Game Log file" ) );
    connect( M_save_rcg_act, SIGNAL( triggered() ), this, SLOT( saveRCG() ) );
    this->addAction( M_save_rcg_act );
    //
    M_open_debug_view_act = new QAction( UIIcon::fromName( "open_rcg" ),
                                         tr( "Open debug view" ), this );
// #ifdef Q_WS_MAC
//     M_open_debug_view_act->setShortcut( Qt::META + Qt::SHIFT + Qt::Key_O );
// #else
//     M_open_debug_view_act->setShortcut( Qt::CTRL + Qt::SHIFT + Qt::Key_O );
// #endif
    M_open_debug_view_act->setObjectName( "open_debug_view" );
    M_open_debug_view_act->setStatusTip( tr( "Open the directory where debug view logs exist" ) );
    connect( M_open_debug_view_act, SIGNAL( triggered() ),
             this, SLOT( openDebugView() ) );
    this->addAction( M_open_debug_view_act );
    //
    M_save_debug_view_act = new QAction( UIIcon::fromName( "save" ),
                                         tr( "Save debug view" ), this );
    M_save_debug_view_act->setObjectName( "save_debug_view" );
    M_save_debug_view_act->setStatusTip( tr( "Save debug view logs to the directory..." ) );
    connect( M_save_debug_view_act, SIGNAL( triggered() ),
             this, SLOT( saveDebugView() ) );
    this->addAction( M_save_debug_view_act );
    //
    M_open_draw_data_act = new QAction( UIIcon::fromName( "open_rcg" ),
                                        tr( "Open draw data" ), this );
    M_open_draw_data_act->setObjectName( "open_draw_data" );
    M_open_draw_data_act->setStatusTip( tr( "Open draw data file" ) );
    connect( M_open_draw_data_act, SIGNAL( triggered() ), this, SLOT( openDrawData() ) );
    this->addAction( M_open_draw_data_act );
    //
    M_open_heatmap_act = new QAction( UIIcon::fromName( "open_rcg" ),
                                      tr( "Open Heatmap..." ), this );
    M_open_heatmap_act->setObjectName( "open_heatmap" );
    M_open_heatmap_act->setStatusTip( tr( "Open a file of heatmaps, drawn on the field." ) );
    connect( M_open_heatmap_act, &QAction::triggered,
             this, [this]() { openHeatmap(); } );
    this->addAction( M_open_heatmap_act );
    //
    M_save_image_act = new QAction( tr( "Save Image of This Frame..." ), this );
    M_save_image_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_I ) );
    M_save_image_act->setObjectName( "save_image" );
    M_save_image_act->setStatusTip( tr( "Save the frame shown to an image file (PNG or JPEG), as large as the view." ) );
    M_save_image_act->setToolTip( M_save_image_act->statusTip() );
    connect( M_save_image_act, &QAction::triggered,
             this, [this]() { saveImage(); } );
    this->addAction( M_save_image_act );
    //
    // a range of frames as images: the dialog, modeless. It replaces the
    // old File > Save Image (docs/plan/2026-11-28-00_frame-export.md 4.2, D3)
    M_export_act = new QAction( tr( "Open the Export Dialog..." ), this );
    M_export_act->setObjectName( "export" );
    M_export_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_E ) );
    M_export_act->setStatusTip( tr( "Choose the ranges of the frames of the game log, and export them as images." ) );
    M_export_act->setToolTip( M_export_act->statusTip() );
    connect( M_export_act, &QAction::triggered,
             this, &MainWindow::showExportDialog );
    this->addAction( M_export_act );

    // the marks of the range to export at the position shown (4.3, D9)
    M_mark_start_act = new QAction( tr( "Start the Range Here" ), this );
    M_mark_start_act->setObjectName( "mark_start" );
    M_mark_start_act->setShortcut( Qt::Key_BracketLeft );
    M_mark_start_act->setStatusTip( tr( "Make the frame shown the start of the range to export (Start of the export dialog)." ) );
    M_mark_start_act->setToolTip( M_mark_start_act->statusTip() );
    connect( M_mark_start_act, &QAction::triggered,
             this, [this]() {
                 const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
                 if ( ! view ) return;
                 const QString pos = ExportRange::positionText( view->time() );
                 M_export_ranges->setStart( pos );
                 this->statusBar()->showMessage( tr( "The start of the range to export: %1" ).arg( pos ), 3000 );
             } );
    this->addAction( M_mark_start_act );

    M_mark_end_act = new QAction( tr( "End the Range Here" ), this );
    M_mark_end_act->setObjectName( "mark_end" );
    M_mark_end_act->setShortcut( Qt::Key_BracketRight );
    M_mark_end_act->setStatusTip( tr( "Make the frame shown the end of the range to export (End of the export dialog)." ) );
    M_mark_end_act->setToolTip( M_mark_end_act->statusTip() );
    connect( M_mark_end_act, &QAction::triggered,
             this, [this]() {
                 const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
                 if ( ! view ) return;
                 // the frame shown, not the last one stopped in its cycle (D17)
                 const QString pos = ExportRange::endText( M_main_data.viewHolder().monitorViewCont(), M_main_data.viewIndex() );
                 M_export_ranges->setEnd( pos );
                 this->statusBar()->showMessage( tr( "The end of the range to export: %1" ).arg( pos ), 3000 );
             } );
    this->addAction( M_mark_end_act );

    M_clear_marks_act = new QAction( tr( "Clear the Range" ), this );
    M_clear_marks_act->setObjectName( "clear_marks" );
    M_clear_marks_act->setStatusTip( tr( "Clear the start and the end of the range to export: the whole log." ) );
    M_clear_marks_act->setToolTip( M_clear_marks_act->statusTip() );
    connect( M_clear_marks_act, &QAction::triggered,
             this, [this]() {
                 M_export_ranges->setStart( QString() );
                 M_export_ranges->setEnd( QString() );
             } );
    this->addAction( M_clear_marks_act );

    updateExportAction();
    //
    M_exit_act = new QAction( tr( "Quit" ), this );
    M_exit_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_Q ) );
    M_exit_act->setObjectName( "quit" );
    M_exit_act->setStatusTip( tr( "Exit the application." ) );
    connect( M_exit_act, SIGNAL( triggered() ), this, SLOT( close() ) );
    this->addAction( M_exit_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsMonitor()
{
    M_kick_off_act = new QAction( tr( "KickOff" ), this );
    M_kick_off_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_K ) );
    M_kick_off_act->setObjectName( "kick_off" );
    M_kick_off_act->setStatusTip( tr( "Start the game" ) );
    M_kick_off_act->setEnabled( false );
    connect( M_kick_off_act, SIGNAL( triggered() ), this, SLOT( kickOff() ) );
    this->addAction( M_kick_off_act );
    //
    M_set_live_mode_act = new QAction( UIIcon::fromName( "logplayer_live_mode" ),
                                       tr( "Live Mode" ), this );
    M_set_live_mode_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_L ) );
    M_set_live_mode_act->setObjectName( "set_live_mode" );
    M_set_live_mode_act->setStatusTip( tr( "set monitor to live mode" ) );
    M_set_live_mode_act->setEnabled( false );
    connect( M_set_live_mode_act, SIGNAL( triggered() ),
             this, SLOT( setLiveMode() ) );
    this->addAction( M_set_live_mode_act );
    //
    M_connect_monitor_act = new QAction( tr( "Connect" ), this );
    M_connect_monitor_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_C ) );
    M_connect_monitor_act->setObjectName( "connect_monitor" );
    M_connect_monitor_act->setStatusTip( tr( "Connect to the rcssserver on localhost" ) );
    M_connect_monitor_act->setEnabled( true );
    connect( M_connect_monitor_act, SIGNAL( triggered() ),
             this, SLOT( connectMonitor() ) );
    this->addAction( M_connect_monitor_act );
    //
    M_connect_monitor_to_act = new QAction( tr( "Connect to ..." ), this );
    M_connect_monitor_to_act->setObjectName( "connect_monitor_to" );
    M_connect_monitor_to_act->setStatusTip( tr( "Connect to the rcssserver on other host" ) );
    M_connect_monitor_to_act->setEnabled( true );
    connect( M_connect_monitor_to_act, SIGNAL( triggered() ),
             this, SLOT( connectMonitorTo() ) );
    this->addAction( M_connect_monitor_to_act );
    //
    M_disconnect_monitor_act = new QAction( tr( "Disconnect" ), this );
    M_disconnect_monitor_act->setObjectName( "disconnect" );
    M_disconnect_monitor_act->setStatusTip( tr( "Disonnect from rcssserver" ) );
    M_disconnect_monitor_act->setEnabled( false );
    connect( M_disconnect_monitor_act, SIGNAL( triggered() ),
             this, SLOT( disconnectMonitor() ) );
    this->addAction( M_disconnect_monitor_act );
    //
    M_kill_server_act = new QAction( tr( "Kill server" ), this );
    M_kill_server_act->setObjectName( "kill_server" );
    M_kill_server_act->setStatusTip( tr( "Kill the rcssserver process" ) );
    M_kill_server_act->setEnabled( false );
    connect( M_kill_server_act, SIGNAL( triggered() ),
             this, SLOT( killServer() ) );
    this->addAction( M_kill_server_act );
    //
    M_restart_server_act = new QAction( tr( "(Re)start server" ), this );
    M_restart_server_act->setObjectName( "restart_server" );
    M_restart_server_act->setStatusTip( tr( "(Re)start rcssserver" ) );
    connect( M_restart_server_act, SIGNAL( triggered() ),
             this, SLOT( restartServer() ) );
    this->addAction( M_restart_server_act );
    //
    M_show_trainer_dialog_act = new QAction( tr( "Trainer Panel" ), this );
    M_show_trainer_dialog_act->setObjectName( "show_trainer_dialog" );
    M_show_trainer_dialog_act->setStatusTip( tr( "Show Trainer Panel " ) );
    //M_show_trainer_dialog_act->setEnabled( false );
    connect( M_show_trainer_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showTrainerDialog() ) );
    this->addAction( M_show_trainer_dialog_act );
    //
    M_show_launcher_dialog_act = new QAction( tr( "Launcher Dialog" ), this );
    M_show_launcher_dialog_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_X ) );
    M_show_launcher_dialog_act->setObjectName( "show_launcher_dialog" );
    M_show_launcher_dialog_act->setStatusTip( tr( "Show launcher dialog" ) );
    connect( M_show_launcher_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showLauncherDialog() ) );
    this->addAction( M_show_launcher_dialog_act );

    //
    M_playmode_change_act_group = new QActionGroup( this );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsView()
{
    M_toggle_menu_bar_act = new QAction( tr( "Menu Bar" ), this );
    M_toggle_menu_bar_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_M ) );
    M_toggle_menu_bar_act->setObjectName( "toggle_menu_bar" );
    M_toggle_menu_bar_act->setStatusTip( tr( "Show/Hide Menu Bar" ) );
    connect( M_toggle_menu_bar_act, SIGNAL( triggered() ),
             this, SLOT( toggleMenuBar() ) );
    this->addAction( M_toggle_menu_bar_act );
    //
    M_toggle_tool_bar_act = new QAction( tr( "Tool Bar" ), this );
    M_toggle_tool_bar_act->setObjectName( "toggle_tool_bar" );
    M_toggle_tool_bar_act->setStatusTip( tr( "Show/Hide Tool Bar" ) );
    connect( M_toggle_tool_bar_act, SIGNAL( triggered() ),
             this, SLOT( toggleToolBar() ) );
    this->addAction( M_toggle_tool_bar_act );
    //
    M_toggle_status_bar_act = new QAction( tr( "Status Bar" ), this );
    M_toggle_status_bar_act->setObjectName( "toggle_status_bar" );
    M_toggle_status_bar_act->setStatusTip( tr( "Show/Hide Status Bar" ) );
    connect( M_toggle_status_bar_act, SIGNAL( triggered() ),
             this, SLOT( toggleStatusBar() ) );
    this->addAction( M_toggle_status_bar_act );
    //
    M_full_screen_act = new QAction( tr( "Full Screen" ), this );
    M_full_screen_act->setShortcut( Qt::Key_F11 );
    M_full_screen_act->setObjectName( "full_screen1" );
    M_full_screen_act->setStatusTip( tr( "Toggle Full Screen" ) );
    connect( M_full_screen_act, SIGNAL( triggered() ),
             this, SLOT( toggleFullScreen() ) );
    this->addAction( M_full_screen_act );
    {
        QAction * act = new QAction( tr( "Full Screen" ), this );
        act->setShortcut( QKeySequence( Qt::AltModifier | Qt::Key_Return ) );
        act->setObjectName( "full_screen2" );
        act->setStatusTip( tr( "Toggle Full Screen" ) );
        connect( act, SIGNAL( triggered() ), this, SLOT( toggleFullScreen() ) );
        this->addAction( act );
    }
    {
        QAction * act = new QAction( tr( "Full Screen" ), this );
        act->setShortcut( QKeySequence( Qt::AltModifier | Qt::Key_Enter ) );
        act->setObjectName( "full_screen3" );
        act->setStatusTip( tr( "Toggle Full Screen" ) );
        connect( act, SIGNAL( triggered() ), this, SLOT( toggleFullScreen() ) );
        this->addAction( act );
    }
    //
    M_show_player_type_dialog_act = new QAction( tr( "Player Type List" ), this );
    M_show_player_type_dialog_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_H ) );
    M_show_player_type_dialog_act->setObjectName( "show_player_type_dialog" );
    M_show_player_type_dialog_act->setStatusTip( tr( "Show player type parameters dialog" ) );
    connect( M_show_player_type_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showPlayerTypeDialog() ) );
    this->addAction( M_show_player_type_dialog_act );
    //
    M_show_detail_dialog_act = new QAction( tr( "Object Detail" ), this );
    M_show_detail_dialog_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_I ) );
    M_show_detail_dialog_act->setObjectName( "show_detail_dialog" );
    M_show_detail_dialog_act->setStatusTip( tr( "Show detail information dialog" ) );
    connect( M_show_detail_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showDetailDialog() ) );
    this->addAction( M_show_detail_dialog_act );

    // qt style menu group
    M_style_act_group = new QActionGroup( this );
    for ( const QString & style_name : QStyleFactory::keys() )
    {
        QAction * subaction = new QAction( M_style_act_group );
        subaction->setText( style_name );
        subaction->setData( style_name );
        subaction->setCheckable( true );
        if ( style_name.toLower() == QApplication::style()->objectName().toLower() )
        {
            subaction->setChecked( true );
        }
        connect( subaction, SIGNAL( triggered( bool ) ),
                 this, SLOT( changeStyle( bool ) ) );
    }

    // ui color scheme menu group
    M_ui_color_scheme_act_group = new QActionGroup( this );
    {
        QAction * act = new QAction( tr( "System" ), M_ui_color_scheme_act_group );
        act->setObjectName( "ui_color_scheme_system" );
        act->setStatusTip( tr( "Use the color scheme of the desktop for the widgets" ) );
        act->setData( static_cast< int >( Options::UI_COLOR_SCHEME_SYSTEM ) );
        act->setCheckable( true );
    }
    {
        QAction * act = new QAction( tr( "Light" ), M_ui_color_scheme_act_group );
        act->setObjectName( "ui_color_scheme_light" );
        act->setStatusTip( tr( "Use the light color scheme for the widgets" ) );
        act->setData( static_cast< int >( Options::UI_COLOR_SCHEME_LIGHT ) );
        act->setCheckable( true );
    }
    {
        QAction * act = new QAction( tr( "Dark" ), M_ui_color_scheme_act_group );
        act->setObjectName( "ui_color_scheme_dark" );
        act->setStatusTip( tr( "Use the dark color scheme for the widgets" ) );
        act->setData( static_cast< int >( Options::UI_COLOR_SCHEME_DARK ) );
        act->setCheckable( true );
    }
    connect( M_ui_color_scheme_act_group, &QActionGroup::triggered,
             this, &MainWindow::changeUIColorScheme );
    //
    M_show_color_setting_dialog_act = new QAction( tr( "Color Settings" ),
                                                   this );
    M_show_color_setting_dialog_act->setObjectName( "show_color_setting_dialog");
    M_show_color_setting_dialog_act->setStatusTip( tr( "Show color setting dialog" ) );
    connect( M_show_color_setting_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showColorSettingDialog() ) );
    this->addAction( M_show_color_setting_dialog_act );
    //
    M_show_font_setting_dialog_act = new QAction( tr( "Font Settings" ), this );
    M_show_font_setting_dialog_act->setObjectName( "show_font_setting_dialog" );
    M_show_font_setting_dialog_act->setStatusTip( tr( "Show font setting dialog" ) );
    connect( M_show_font_setting_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showFontSettingDialog() ) );
    this->addAction( M_show_font_setting_dialog_act );
    //
    M_show_view_config_dialog_act = new QAction( tr( "View Preference" ), this );
    M_show_view_config_dialog_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_V ) );
    M_show_view_config_dialog_act->setObjectName( "show_view_config_dialog" );
    M_show_view_config_dialog_act->setStatusTip( tr( "Show view preference dialog" ) );
    connect( M_show_view_config_dialog_act, SIGNAL( triggered() ),
             this, SLOT( showViewConfigDialog() ) );
    this->addAction( M_show_view_config_dialog_act );
    //
    M_show_heatmap_window_act = new QAction( tr( "Heatmap..." ), this );
    M_show_heatmap_window_act->setObjectName( "show_heatmap_window" );
    M_show_heatmap_window_act->setStatusTip( tr( "Choose the heatmap drawn on the field, and its colors, range and legend" ) );
    connect( M_show_heatmap_window_act, &QAction::triggered,
             this, &MainWindow::showHeatmapWindow );
    this->addAction( M_show_heatmap_window_act );
}


/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsViewConfig()
{
    // z
    M_zoom_in_act = new QAction( tr( "Zoom In" ), this );
    M_zoom_in_act->setShortcut( Qt::Key_Z );
    M_zoom_in_act->setObjectName( "zoom_in" );
    M_zoom_in_act->setStatusTip( tr( "Zoom In" ) );
    this->addAction( M_zoom_in_act );

    // x | Ctrl + z
    M_zoom_out_act = new QAction( tr( "Zoom Out" ), this );
    M_zoom_out_act->setShortcut( Qt::Key_X );
    M_zoom_out_act->setObjectName( "zoom_out" );
    M_zoom_out_act->setStatusTip( tr( "Zoom Out" ) );
    this->addAction( M_zoom_out_act );

    M_fit_to_screen_act = new QAction( tr( "Fit to Screen" ), this );
    M_fit_to_screen_act->setShortcut( Qt::Key_I );
    M_fit_to_screen_act->setObjectName( "fit_to_screen" );
    M_fit_to_screen_act->setStatusTip( tr( "Fit field to the screen" ) );
    this->addAction( M_fit_to_screen_act );

    // e
    M_toggle_enlarge_act = new QAction( tr( "Toggle Enlarge" ), this );
    M_toggle_enlarge_act->setShortcut( Qt::Key_E );
    M_toggle_enlarge_act->setObjectName( "toggle_enlarge" );
    M_toggle_enlarge_act->setStatusTip( tr( "Toggle enlarge mode" ) );
    this->addAction( M_toggle_enlarge_act );

    // Ctrl + r
    M_toggle_reverse_side_act = new QAction( tr( "Reverse Side" ), this );
    M_toggle_reverse_side_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_R ) );
    M_toggle_reverse_side_act->setObjectName( "toggle_reverse_side" );
    M_toggle_reverse_side_act->setStatusTip( tr( "Toggle team side" ) );
    this->addAction( M_toggle_reverse_side_act );

    // Ctrl + Shift + r
    M_toggle_player_reverse_draw_act = new QAction( tr( "Player Reverse Draw" ), this );
    M_toggle_player_reverse_draw_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_R ) );
    M_toggle_player_reverse_draw_act->setObjectName( "toggle_player_reverse_draw" );
    M_toggle_player_reverse_draw_act->setStatusTip( tr( "Toggle player painting order" ) );
    this->addAction( M_toggle_player_reverse_draw_act );

    // n
    M_toggle_show_player_number_act = new QAction( tr( "Show Player Number" ), this );
    M_toggle_show_player_number_act->setShortcut( Qt::Key_N );
    M_toggle_show_player_number_act->setObjectName( "toggle_show_player_number" );
    M_toggle_show_player_number_act->setStatusTip( tr( "Show/Hide players' unuform number" ) );
    this->addAction( M_toggle_show_player_number_act );

    // h
    M_toggle_show_player_type_act = new QAction( tr( "Show Player Type" ), this );
    M_toggle_show_player_type_act->setShortcut( Qt::Key_H );
    M_toggle_show_player_type_act->setObjectName( "toggle_show_player_type" );
    M_toggle_show_player_type_act->setStatusTip( tr( "Show/Hide player type id" ) );
    this->addAction( M_toggle_show_player_type_act );

    // s
    M_toggle_show_stamina_act = new QAction( tr( "Show Stamina" ), this );
    M_toggle_show_stamina_act->setShortcut( Qt::Key_S );
    M_toggle_show_stamina_act->setObjectName( "toggle_show_stamina" );
    M_toggle_show_stamina_act->setStatusTip( tr( "Show/Hide players' stamina" ) );
    this->addAction( M_toggle_show_stamina_act );

    // v
    M_toggle_show_view_area_act = new QAction( tr( "Show View Area" ), this );
    M_toggle_show_view_area_act->setShortcut( Qt::Key_V );
    M_toggle_show_view_area_act->setObjectName( "toggle_show_view_area" );
    M_toggle_show_view_area_act->setStatusTip( tr( "Show/Hide players' view area" ) );
    this->addAction( M_toggle_show_view_area_act );

    // j
    M_toggle_show_focus_point_act = new QAction( tr( "Show Focus Point" ), this );
    M_toggle_show_focus_point_act->setShortcut( Qt::Key_J );
    M_toggle_show_focus_point_act->setObjectName( "toggle_show_focus_point" );
    M_toggle_show_focus_point_act->setStatusTip( tr( "Show/Hide selected players' focus point" ) );
    this->addAction( M_toggle_show_focus_point_act );

    // d
    M_toggle_show_body_shadow_act = new QAction( tr( "Show Body Shadow" ), this );
    M_toggle_show_body_shadow_act->setShortcut( Qt::Key_D );
    M_toggle_show_body_shadow_act->setObjectName( "toggle_show_body_shadow" );
    M_toggle_show_body_shadow_act->setStatusTip( tr( "Show/Hide players' body shadow" ) );
    this->addAction( M_toggle_show_body_shadow_act );

    // c
    M_toggle_show_catchable_area_act = new QAction( tr( "Show Catchable Area" ), this );
    M_toggle_show_catchable_area_act->setShortcut( Qt::Key_C );
    M_toggle_show_catchable_area_act->setObjectName( "toggle_show_catchable_area" );
    M_toggle_show_catchable_area_act->setStatusTip( tr( "Show/Hide goalies' catchable area" ) );
    this->addAction( M_toggle_show_catchable_area_act );

    // t
    M_toggle_show_tackle_area_act = new QAction( tr( "Show Tackle Area" ), this );
    M_toggle_show_tackle_area_act->setShortcut( Qt::Key_T );
    M_toggle_show_tackle_area_act->setObjectName( "toggle_show_tackle_area" );
    M_toggle_show_tackle_area_act->setStatusTip( tr( "Show/Hide players' tackle area" ) );
    this->addAction( M_toggle_show_tackle_area_act );

    // k
    M_toggle_show_kick_accel_area_act = new QAction( tr( "Show Kick Accel Area" ), this );
    M_toggle_show_kick_accel_area_act->setShortcut( Qt::Key_K );
    M_toggle_show_kick_accel_area_act->setObjectName( "toggle_show_kick_accel_area" );
    M_toggle_show_kick_accel_area_act->setStatusTip( tr( "Show/Hide players' kick accel area" ) );
    this->addAction( M_toggle_show_kick_accel_area_act );

    // f
    M_toggle_show_pointto_act = new QAction( tr( "Show Pointto" ), this );
    M_toggle_show_pointto_act->setShortcut( Qt::Key_F );
    M_toggle_show_pointto_act->setObjectName( "toggle_show_pointto" );
    M_toggle_show_pointto_act->setStatusTip( tr( "Show/Hide players' pointto state" ) );
    this->addAction( M_toggle_show_pointto_act );

    // Ctrl + a
    M_toggle_show_attentionto_act = new QAction( tr( "Show Attentionto" ), this );
    M_toggle_show_attentionto_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_A ) );
    M_toggle_show_attentionto_act->setObjectName( "toggle_show_attentionto" );
    M_toggle_show_attentionto_act->setStatusTip( tr( "Show/Hide players' attentionto state" ) );
    this->addAction( M_toggle_show_attentionto_act );

    // Ctrl + t
    M_toggle_show_score_board_act = new QAction( tr( "Show Score Board" ), this );
    M_toggle_show_score_board_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_T ) );
    M_toggle_show_score_board_act->setObjectName( "toggle_show_score_board" );
    M_toggle_show_score_board_act->setStatusTip( tr( "Show/Hide score board" ) );
    this->addAction( M_toggle_show_score_board_act );

    // Shift + t
    M_toggle_show_team_graphic_act = new QAction( tr( "Show Team Graphic" ), this );
    M_toggle_show_team_graphic_act->setShortcut( QKeySequence( Qt::ShiftModifier | Qt::Key_T ) );
    M_toggle_show_team_graphic_act->setObjectName( "toggle_show_team_graphic" );
    M_toggle_show_team_graphic_act->setStatusTip( tr( "Show/Hide team graphic image" ) );
    this->addAction( M_toggle_show_team_graphic_act );

    // Ctrl + b
    M_toggle_show_ball_act = new QAction( tr( "Show Ball" ), this );
    M_toggle_show_ball_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_B ) );
    M_toggle_show_ball_act->setObjectName( "toggle_show_ball" );
    M_toggle_show_ball_act->setStatusTip( tr( "Show/Hide ball" ) );
    this->addAction( M_toggle_show_ball_act );

    // Ctrl + p
    M_toggle_show_players_act = new QAction( tr( "Show Players" ), this );
    M_toggle_show_players_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_P ) );
    M_toggle_show_players_act->setObjectName( "toggle_show_players" );
    M_toggle_show_players_act->setStatusTip( tr( "Show/Hide players" ) );
    this->addAction( M_toggle_show_players_act );

    // Ctrl + f
    M_toggle_show_flags_act = new QAction( tr( "Show Flags" ), this );
    M_toggle_show_flags_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_F ) );
    M_toggle_show_flags_act->setObjectName( "toggle_show_flags" );
    M_toggle_show_flags_act->setStatusTip( tr( "Show/Hide flags" ) );
    this->addAction( M_toggle_show_flags_act );

    // o
    M_toggle_show_offside_line_act = new QAction( tr( "Show Offside Lines" ), this );
    M_toggle_show_offside_line_act->setShortcut( Qt::Key_O );
    M_toggle_show_offside_line_act->setObjectName( "toggle_show_offside_line" );
    M_toggle_show_offside_line_act->setStatusTip( tr( "Show/Hide offside lines" ) );
    this->addAction( M_toggle_show_offside_line_act );

    // number 1-9
    for ( int i = 1; i <= 9; ++i )
    {
        {
            M_select_left_agent_act[i-1] = new QAction( QString( "Select Left %1" ).arg( i ), this );
            M_select_left_agent_act[i-1]->setShortcut( Qt::Key_0 + i );
            M_select_left_agent_act[i-1]->setObjectName( tr( "select_left_player_%1" ).arg( i ) );
            M_select_left_agent_act[i-1]->setStatusTip( tr( "Select left player %1" ).arg( i ) );
            this->addAction(  M_select_left_agent_act[i-1] );
        }
        {
            M_select_right_agent_act[i-1] = new QAction( QString( "Select Right %1" ).arg( i ), this );
            M_select_right_agent_act[i-1]->setShortcut( QKeySequence( Qt::ControlModifier | static_cast< Qt::Key >( Qt::Key_0 + i ) ) );
            M_select_right_agent_act[i-1]->setObjectName( tr( "select_right_player_%1" ).arg( i ) );
            M_select_right_agent_act[i-1]->setStatusTip( tr( "Select right player %1" ).arg( i ) );
            this->addAction( M_select_right_agent_act[i-1] );
        }
    }
    // number 10
    M_select_left_agent_act[9] = new QAction( tr( "Selct Left 10" ), this );
    M_select_left_agent_act[9]->setShortcut( Qt::Key_0 );
    M_select_left_agent_act[9]->setObjectName( "select_left_player_10" );
    M_select_left_agent_act[9]->setStatusTip( tr( "Select left player 10" ) );
    this->addAction( M_select_left_agent_act[9] );

    M_select_right_agent_act[9] = new QAction( tr( "Selct Right 10" ), this );
    M_select_right_agent_act[9]->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_0 ) );
    M_select_right_agent_act[9]->setObjectName( "select_right_player_10" );
    M_select_right_agent_act[9]->setStatusTip( tr( "Select right player 10" ) );
    this->addAction( M_select_right_agent_act[9] );

    // number 11
    M_select_left_agent_act[10] = new QAction( tr( "Selct Left 11" ), this );
    M_select_left_agent_act[10]->setShortcut( Qt::Key_Minus );
    M_select_left_agent_act[10]->setObjectName( "select_left_palyer_11" );
    M_select_left_agent_act[10]->setStatusTip( tr( "Select left player 11" ) );
    this->addAction( M_select_left_agent_act[10] );

    M_select_right_agent_act[10] = new QAction( tr( "Selct Right 11" ), this );
    M_select_right_agent_act[10]->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_Minus ) );
    M_select_right_agent_act[10]->setObjectName( "select_right_player_11" );
    M_select_right_agent_act[10]->setStatusTip( tr( "Select right player 11" ) );
    this->addAction( M_select_right_agent_act[10] );

    // coach
    M_select_left_agent_act[11] = new QAction( tr( "Select Left Coach" ), this );
    M_select_left_agent_act[11]->setShortcut( Qt::Key_Equal );
    M_select_left_agent_act[11]->setObjectName( "select_left_coach" );
    M_select_left_agent_act[11]->setStatusTip( tr( "Select left coach" ) );
    this->addAction( M_select_left_agent_act[11] );

    M_select_right_agent_act[11] = new QAction( tr( "Select Right Coach" ), this );
    M_select_right_agent_act[11]->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_Equal ) );
    M_select_right_agent_act[11]->setObjectName( "select_right_coach" );
    M_select_right_agent_act[11]->setStatusTip( tr( "Select right coach" ) );
    this->addAction( M_select_right_agent_act[11] );

    // b
    M_toggle_focus_ball_act = new QAction( tr( "Focus Ball" ), this );
    M_toggle_focus_ball_act->setShortcut( Qt::Key_B );
    M_toggle_focus_ball_act->setObjectName( "toggle_focus_ball" );
    M_toggle_focus_ball_act->setStatusTip( tr( "Focus to the ball" ) );
    this->addAction( M_toggle_focus_ball_act );

    // p
    M_toggle_focus_player_act = new QAction( tr( "Focus Player" ), this );
    M_toggle_focus_player_act->setShortcut( Qt::Key_P );
    M_toggle_focus_player_act->setObjectName( "toggle_focus_player" );
    M_toggle_focus_player_act->setStatusTip( tr( "Focus to the selected player" ) );
    this->addAction( M_toggle_focus_player_act );

    // a
    M_toggle_select_auto_all_act = new QAction( tr( "Select auto all" ), this );
    M_toggle_select_auto_all_act->setShortcut( Qt::Key_A );
    M_toggle_select_auto_all_act->setObjectName( "toggle_select_auto_all" );
    M_toggle_select_auto_all_act->setStatusTip( tr( "Select the player nearest to the ball in all players" ) );
    this->addAction( M_toggle_select_auto_all_act );

    // l
    M_toggle_select_auto_left_act = new QAction( tr( "Toggle auto left" ), this );
    M_toggle_select_auto_left_act->setShortcut( Qt::Key_L );

    M_toggle_select_auto_left_act->setObjectName( "toggle_select_auto_left" );
    M_toggle_select_auto_left_act->setStatusTip( tr( "Toggle the player selection mode in left team. (auto/unselect)" ) );
    this->addAction( M_toggle_select_auto_left_act );

    // r
    M_toggle_select_auto_right_act = new QAction( tr( "Toggle auto right" ), this );
    M_toggle_select_auto_right_act->setShortcut( Qt::Key_R );
    M_toggle_select_auto_right_act->setObjectName( "toggle_select_auto_right" );
    M_toggle_select_auto_right_act->setStatusTip( tr( "Toggle the agent selection mode in right team. (auto/unselect)" ) );
    this->addAction( M_toggle_select_auto_right_act );

    // u
    M_unselect_act = new QAction( tr( "Unselect" ), this );
    M_unselect_act->setShortcut( Qt::Key_U );
    M_unselect_act->setObjectName( "unselect" );
    M_unselect_act->setStatusTip( tr( "Unselect agent" ) );
    this->addAction( M_unselect_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsLogPlayer()
{
    //
    // visible actions
    //

    //
    M_log_player_go_first_act = new QAction( UIIcon::fromName( "logplayer_go_first" ),
                                             tr( "Go first" ), this );
    M_log_player_go_first_act->setShortcut( Qt::Key_Home );
    M_log_player_go_first_act->setObjectName( "log_player_go_first" );
    M_log_player_go_first_act->setStatusTip( tr( "Jump to the first game time." ) );
    connect( M_log_player_go_first_act, SIGNAL( triggered() ),
             M_log_player, SLOT( goToFirst() ) );
    this->addAction( M_log_player_go_first_act );

    //
    M_log_player_go_prev_score_act = new QAction( UIIcon::fromName( "logplayer_go_prev_score" ),
                                                  tr( "Prev goal" ), this );
    M_log_player_go_prev_score_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_G ) );
    M_log_player_go_prev_score_act->setObjectName( "log_player_go_prev_goal" );
    M_log_player_go_prev_score_act->setStatusTip( tr( "Jump to the previous goal scene." ) );
    connect( M_log_player_go_prev_score_act, SIGNAL( triggered() ),
             M_log_player, SLOT( goToPrevScore() ) );
    this->addAction( M_log_player_go_prev_score_act );

    //
    M_log_player_one_step_back_act = new QAction( UIIcon::fromName( "logplayer_one_step_back" ),
                                                  tr( "Step back" ), this );
    M_log_player_one_step_back_act->setShortcut( Qt::Key_Left );
    M_log_player_one_step_back_act->setObjectName( "log_player_one_step_back" );
    M_log_player_one_step_back_act->setStatusTip( tr( "One step back the game time." ) );
    connect( M_log_player_one_step_back_act, SIGNAL( triggered() ),
             M_log_player, SLOT( stepBack() ) );
    this->addAction( M_log_player_one_step_back_act );

    //
    M_log_player_play_or_stop_act = new QAction( UIIcon::fromName( "logplayer_play_or_stop" ),
                                                 tr( "Play/Stop" ), this );
    M_log_player_play_or_stop_act->setShortcut( Qt::Key_Space );
    M_log_player_play_or_stop_act->setObjectName( "log_player_play_or_stop" );
    M_log_player_play_or_stop_act->setStatusTip( tr( "Play or Stop the replaing." ) );
    connect( M_log_player_play_or_stop_act, SIGNAL( triggered() ),
             M_log_player, SLOT( playOrStop() ) );
    this->addAction( M_log_player_play_or_stop_act );

    //
    M_log_player_one_step_forward_act = new QAction( UIIcon::fromName( "logplayer_one_step_forward" ),
                                                     tr( "Step forward" ), this );
    M_log_player_one_step_forward_act->setShortcut( Qt::Key_Right );
    M_log_player_one_step_forward_act->setObjectName( "log_player_one_step_forward" );
    M_log_player_one_step_forward_act->setStatusTip( tr( "One step forward the game time." ) );
    connect( M_log_player_one_step_forward_act, SIGNAL( triggered() ),
             M_log_player, SLOT( stepForward() ) );
    this->addAction( M_log_player_one_step_forward_act );

    //
    M_log_player_go_next_score_act = new QAction( UIIcon::fromName( "logplayer_go_next_score" ),
                                                  tr( "Next goal" ), this );
    M_log_player_go_next_score_act->setShortcut( Qt::Key_G );
    M_log_player_go_next_score_act->setObjectName( "log_player_go_next_goal" );
    M_log_player_go_next_score_act->setStatusTip( tr( "Jump to the next goal scene." ) );
    connect( M_log_player_go_next_score_act, SIGNAL( triggered() ),
             M_log_player, SLOT( goToNextScore() ) );
    this->addAction( M_log_player_go_next_score_act );

    //
    M_log_player_go_last_act = new QAction( UIIcon::fromName( "logplayer_go_last" ),
                                            tr( "Go last" ), this );
    M_log_player_go_last_act->setShortcut( Qt::Key_End );
    M_log_player_go_last_act->setObjectName( "log_player_go_last" );
    M_log_player_go_last_act->setStatusTip( tr( "Jump to the last game time." ) );
    connect( M_log_player_go_last_act, SIGNAL( triggered() ),
             M_log_player, SLOT( goToLast() ) );
    this->addAction( M_log_player_go_last_act );

    //
    M_log_player_shift_down_act = new QAction( UIIcon::fromName( "logplayer_shift_down" ),
                                               tr( "Decelerate" ), this );
    M_log_player_shift_down_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_Left ) );
    M_log_player_shift_down_act->setObjectName( "log_player_decelerate" );
    M_log_player_shift_down_act->setStatusTip( tr( "Decelerate the replay speed." ) );
    connect( M_log_player_shift_down_act, SIGNAL( triggered() ),
             M_log_player, SLOT( decelerate() ) );
    this->addAction( M_log_player_shift_down_act );

    //
    M_log_player_shift_up_act = new QAction( UIIcon::fromName( "logplayer_shift_up" ),
                                             tr( "Accelerate" ), this );
    M_log_player_shift_up_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_Right ) );
    M_log_player_shift_up_act->setObjectName( "log_player_accelerate" );
    M_log_player_shift_up_act->setStatusTip( tr ( "Accelerate the replay speed." ) );
    connect( M_log_player_shift_up_act, SIGNAL( triggered() ),
             M_log_player, SLOT( accelerate() ) );
    this->addAction( M_log_player_shift_up_act );

    //
    // invisible actions
    //

    //(void)new QShortcut( Qt::Key_Down, this, SLOT( stop() ) );
    M_log_player_stop_act = new QAction( UIIcon::fromName( "logplayer_stop" ),
                                         tr( "Stop" ), this );
    M_log_player_stop_act->setShortcut( Qt::Key_Down );
    M_log_player_stop_act->setObjectName( "log_player_stop" );
    M_log_player_stop_act->setStatusTip( tr( "Stop the log player." ) );
    connect( M_log_player_stop_act, SIGNAL( triggered() ),
             M_log_player, SLOT( stop() ) );
    this->addAction( M_log_player_stop_act );

    //new QShortcut( Qt::CTRL + Qt::Key_Down, this, SLOT( playBack() ) );
    M_log_player_play_back_act = new QAction( UIIcon::fromName( "logplayer_play_back" ),
                                              tr( "Play Backward" ), this );
    M_log_player_play_back_act->setObjectName( "log_player_play_back" );
    M_log_player_play_back_act->setStatusTip( tr( "Play backward the log player." ) );
    M_log_player_play_back_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_Down ) );
    connect( M_log_player_play_back_act, SIGNAL( triggered() ),
             M_log_player, SLOT( playBack() ) );
    this->addAction( M_log_player_play_back_act );

    //(void)new QShortcut( Qt::Key_Up, this, SLOT( playForward() ) );
    M_log_player_play_forward_act = new QAction( UIIcon::fromName( "logplayer_play_forward" ),
                                                 tr( "Play Forward" ), this );
    M_log_player_play_forward_act->setShortcut( Qt::Key_Up );
    M_log_player_play_forward_act->setObjectName( "log_player_play_forward" );
    M_log_player_play_forward_act->setStatusTip( tr( "Play forward the log player." ) );
    connect( M_log_player_play_forward_act, SIGNAL( triggered() ),
             M_log_player, SLOT( playForward() ) );
    this->addAction( M_log_player_play_forward_act );
}

/*-------------------------------------------------------------------*/
void
MainWindow::createActionsEditor()
{
    M_show_formation_editor_window_act = new QAction( tr( "Formation Editor" ), this );
    M_show_formation_editor_window_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::AltModifier | Qt::Key_F ) );
    M_show_formation_editor_window_act->setObjectName( "show_formation_editor_window" );
    M_show_formation_editor_window_act->setStatusTip( tr( "Show formation editor" ) );
    connect( M_show_formation_editor_window_act, SIGNAL( triggered() ),
             this, SLOT( showFormationEditorWindow() ) );
    this->addAction( M_show_formation_editor_window_act );

    //
    M_show_label_editor_window_act = new QAction( tr( "Label Editor" ), this );
    M_show_label_editor_window_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::AltModifier | Qt::Key_L ) );
    M_show_label_editor_window_act->setObjectName( "show_label_editor_window" );
    M_show_label_editor_window_act->setStatusTip( tr( "Show label editor" ) );
    connect( M_show_label_editor_window_act, &QAction::triggered,
             [this]()
               {
                   if ( M_label_editor_window )
                   {
                       M_label_editor_window->setVisible( ! M_label_editor_window->isVisible() );
                   }
               } );
    this->addAction( M_show_label_editor_window_act );

    //
    M_show_simple_label_selector_act = new QAction( tr( "Simple Label Selector" ), this );
    M_show_simple_label_selector_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::AltModifier | Qt::Key_S ) );
    M_show_simple_label_selector_act->setObjectName( "show_simple_label_selector" );
    M_show_simple_label_selector_act->setStatusTip( tr( "Show simple label selector" ) );
    connect( M_show_simple_label_selector_act, &QAction::triggered,
             [this]()
               {
                   if ( M_simple_label_selector )
                   {
                       M_simple_label_selector->setVisible( ! M_simple_label_selector->isVisible() );
                   }
               } );
    this->addAction( M_show_simple_label_selector_act );

    //
    M_show_mark_assignment_editor_act = new QAction( tr( "Mark Assignment" ), this );
    M_show_mark_assignment_editor_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::AltModifier | Qt::Key_M ) );
    M_show_mark_assignment_editor_act->setObjectName( "show_mark_assignment_editor" );
    M_show_mark_assignment_editor_act->setStatusTip( tr( "Show mark assignment editor" ) );
    connect( M_show_mark_assignment_editor_act, &QAction::triggered,
             [this]()
               {
                   if ( M_mark_assignment_editor )
                   {
                       M_mark_assignment_editor->setVisible( ! M_mark_assignment_editor->isVisible() );
                   }
               } );
    this->addAction( M_show_mark_assignment_editor_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsDebug()
{
    M_show_debug_message_window_act = new QAction( tr( "Debug Message" ), this );
    M_show_debug_message_window_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_D ) );
    M_show_debug_message_window_act->setObjectName( "show_debug_message_window" );
    M_show_debug_message_window_act->setStatusTip( tr( "Show debug message window" ) );
    connect( M_show_debug_message_window_act, SIGNAL( triggered() ),
             this, SLOT( showDebugMessageWindow() ) );
    this->addAction( M_show_debug_message_window_act );
    //
    M_toggle_debug_server_act = new QAction( UIIcon::fromName( "debug_server_switch" ),
                                             tr( "Start/Stop the debug server" ),
                                             this );
    M_toggle_debug_server_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_S ) );
    M_toggle_debug_server_act->setObjectName( "toggle_debug_server" );
    M_toggle_debug_server_act->setStatusTip( tr( "Start/Stop the debug server." ) );
    M_toggle_debug_server_act->setEnabled( false );
    M_toggle_debug_server_act->setCheckable( true );
    M_toggle_debug_server_act->setChecked( false );
    connect( M_toggle_debug_server_act, SIGNAL( toggled( bool ) ),
             this, SLOT( toggleDebugServer( bool ) ) );
    this->addAction( M_toggle_debug_server_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createActionsHelp()
{
    M_about_act = new QAction( UIIcon::appIcon( "soccerwindow2" ),
                               tr( "About" ), this );

    M_about_act->setStatusTip( tr( "Show the about dialog." ) );
    connect( M_about_act, SIGNAL( triggered() ), this, SLOT( about() ) );
    //this->addAction( M_about_act );
    //

    //
    M_shortcut_keys_act = new QAction( tr( "Shortcut Keys" ), this );
    M_shortcut_keys_act->setStatusTip( tr( "Print available shortcut keys." ) );
    connect( M_shortcut_keys_act, SIGNAL( triggered() ),
             this, SLOT( showShortcutKeys() ) );
    //this->addAction( M_shortcut_keys_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenus()
{
    createMenuFile();
    createMenuMonitor();
    //createMenuLogPlayer();
    createMenuView();
    createMenuEditor();
    createMenuDebug();
    createMenuHelp();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuFile()
{
    QMenu * menu = menuBar()->addMenu( tr( "&File" ) );

    menu->addAction( M_open_rcg_act );
    menu->addAction( M_save_rcg_act );

    menu->addSeparator();
    menu->addAction( M_open_debug_view_act );
    menu->addAction( M_save_debug_view_act );

    menu->addSeparator();
    menu->addAction( M_open_draw_data_act );
    menu->addAction( M_open_heatmap_act );

    menu->addSeparator();
    menu->addAction( M_save_image_act );
    {
        // the export: its dialog, and the range to export marked here
        // (rcssmonitor's D11)
        QMenu * submenu = menu->addMenu( tr( "Export Images / Video" ) );
        submenu->setObjectName( "export_menu" );
        submenu->setToolTipsVisible( true );
        submenu->addAction( M_export_act );
        submenu->addSeparator();
        submenu->addAction( M_mark_start_act );
        submenu->addAction( M_mark_end_act );
        submenu->addAction( M_clear_marks_act );
    }

    menu->addSeparator();
    menu->addAction( M_exit_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuMonitor()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Monitor" ) );

    menu->addAction( M_kick_off_act );
    menu->addAction( M_set_live_mode_act );

    menu->addSeparator();
    menu->addAction( M_connect_monitor_act );
    menu->addAction( M_connect_monitor_to_act );
    menu->addAction( M_disconnect_monitor_act );

    menu->addSeparator();
    menu->addAction( M_kill_server_act );
    menu->addAction( M_restart_server_act );
    menu->addSeparator();
    menu->addAction( M_show_trainer_dialog_act );

    menu->addSeparator();
    menu->addAction( M_show_launcher_dialog_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuLogPlayer()
{
    //#ifdef Q_WS_MAC
    //QMenu * menu = new QMenu( this );
    QMenu * menu = menuBar()->addMenu( tr( "&LogPlayer" ) );

    menu->addAction( M_log_player_play_or_stop_act );

    menu->addAction( M_log_player_play_back_act );
    menu->addAction( M_log_player_play_forward_act );
    menu->addAction( M_log_player_stop_act );

    menu->addAction( M_log_player_one_step_back_act );
    menu->addAction( M_log_player_one_step_forward_act );

    menu->addAction( M_log_player_go_first_act );
    menu->addAction( M_log_player_go_last_act );

    menu->addAction( M_log_player_go_prev_score_act );
    menu->addAction( M_log_player_go_next_score_act );

    menu->addAction( M_log_player_shift_down_act );
    menu->addAction( M_log_player_shift_up_act );
    //#endif
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuView()
{
    QMenu * menu = menuBar()->addMenu( tr( "&View" ) );
    menu->addAction( M_toggle_menu_bar_act );
    menu->addAction( M_toggle_tool_bar_act );
    menu->addAction( M_toggle_status_bar_act );

    menu->addSeparator();
    menu->addAction( M_full_screen_act );

    menu->addSeparator();
    menu->addAction( M_show_player_type_dialog_act );
    menu->addAction( M_show_detail_dialog_act );

    menu->addSeparator();
    menu->addAction( M_show_heatmap_window_act );

    menu->addSeparator();
    {
        QMenu * submenu = menu->addMenu( tr( "Qt Style" ) );
        const QList< QAction * > actions = M_style_act_group->actions();
        for ( QAction * action : actions )
        {
            submenu->addAction( action );
        }
    }
    {
        QMenu * submenu = menu->addMenu( tr( "UI Color Scheme" ) );
        for ( QAction * action : M_ui_color_scheme_act_group->actions() )
        {
            submenu->addAction( action );
        }
    }
    menu->addAction( M_show_color_setting_dialog_act );
    menu->addAction( M_show_font_setting_dialog_act );
    menu->addAction( M_show_view_config_dialog_act );

}

/*-------------------------------------------------------------------*/
void
MainWindow::createMenuEditor()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Editor" ) );
    menu->addAction( M_show_formation_editor_window_act );
    menu->addAction( M_show_label_editor_window_act );
    menu->addAction( M_show_simple_label_selector_act );
    menu->addAction( M_show_mark_assignment_editor_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuDebug()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Debug" ) );
    menu->addAction( M_show_debug_message_window_act );
    menu->addAction( M_toggle_debug_server_act );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createMenuHelp()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Help" ) );
    menu->addAction( M_about_act );
    menu->addAction( M_shortcut_keys_act );

    //     QAction * act = new QAction( tr( "About Qt" ), this );
    //     act->setStatusTip( tr( "Show about Qt." ) );
    //     connect( act, SIGNAL( triggered() ), qApp, SLOT( aboutQt() ) );
    //     menu->addAction( act );
    menu->addAction( tr( "About Qt" ), qApp, SLOT( aboutQt() ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createToolBars()
{
    //     M_monitor_tool_bar = new QToolBar( tr( "Monitor" ), this );
    //     M_monitor_tool_bar->setIconSize( QSize( 16, 16 ) );
    //     M_monitor_tool_bar->addAction( M_set_live_mode_act );
    //     M_monitor_tool_bar->addAction( M_toggle_drag_move_mode_act );
    //     M_monitor_tool_bar->addAction( M_toggle_debug_server_act );

    //     this->addToolBar( M_monitor_tool_bar );


    //
    // create log player tool bar
    //

    //
    M_log_player_tool_bar = new LogPlayerToolBar( M_main_data, this );

    M_log_player_tool_bar->addAction( M_log_player_go_first_act );
    M_log_player_tool_bar->addAction( M_log_player_go_prev_score_act );
    M_log_player_tool_bar->addAction( M_log_player_one_step_back_act );
    M_log_player_tool_bar->addAction( M_log_player_play_or_stop_act );
    M_log_player_tool_bar->addAction( M_log_player_one_step_forward_act );
    M_log_player_tool_bar->addAction( M_log_player_go_next_score_act );
    M_log_player_tool_bar->addAction( M_log_player_go_last_act );
    M_log_player_tool_bar->addAction( M_log_player_shift_down_act );
    M_log_player_tool_bar->addAction( M_log_player_shift_up_act );

    M_log_player_tool_bar->createCycleSlider();
    M_log_player_tool_bar->createCycleEdit();

    M_log_player_tool_bar->addSeparator();

    M_log_player_tool_bar->addAction( M_set_live_mode_act );
    M_log_player_tool_bar->addAction( M_toggle_debug_server_act );
    {
        QFrame * dummy_frame = new QFrame;
        QHBoxLayout * layout = new QHBoxLayout;
        //layout->addSpacing( 10 );
        layout->addStretch( 1 );
        dummy_frame->setLayout( layout );
        M_log_player_tool_bar->addWidget( dummy_frame );
    }
    {
        QFrame * dummy_frame = new QFrame;
        QVBoxLayout * layout = new QVBoxLayout;
        //layout->addSpacing( 10 );
        layout->addStretch( 1 );
        dummy_frame->setLayout( layout );
        M_log_player_tool_bar->addWidget( dummy_frame );
    }

    connect( M_log_player_tool_bar,  SIGNAL( indexChanged( int ) ),
             M_log_player, SLOT( goToIndex( int ) ) );
    connect( M_log_player_tool_bar,  SIGNAL( cycleChanged( int ) ),
             M_log_player, SLOT( goToCycle( int ) ) );

    connect( this, SIGNAL( viewUpdated() ),
             M_log_player_tool_bar, SLOT( updateSlider() ) );

    // the ranges to export on the slider (D11)
    connect( M_export_ranges, &ExportRangeList::changed,
             this, &MainWindow::updateRangeMarks );


    if ( Options::instance().toolBarArea() == "top" )
    {
        this->addToolBar( Qt::TopToolBarArea, M_log_player_tool_bar );
    }
    else if ( Options::instance().toolBarArea() == "bottom" )
    {
        this->addToolBar( Qt::BottomToolBarArea, M_log_player_tool_bar );
    }
    else if ( Options::instance().toolBarArea() == "left" )
    {
        M_log_player_tool_bar->changeOrientation( Qt::Vertical );
        this->addToolBar( Qt::LeftToolBarArea, M_log_player_tool_bar );
    }
    else if ( Options::instance().toolBarArea() == "right" )
    {
        M_log_player_tool_bar->changeOrientation( Qt::Vertical );
        this->addToolBar( Qt::RightToolBarArea, M_log_player_tool_bar );
    }
    else
    {
        std::cerr << __FILE__ << ": (createToolBars) "
                  << "***WARNING*** Unsupported tool bar position ["
                  << Options::instance().toolBarArea() << ']'
                  << std::endl;
    }

    //this->addToolBar( M_log_player_tool_bar ); // qt4

}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createStatusBar()
{
    this->statusBar()->showMessage( tr( "Ready" ) );

    M_position_label = new QLabel( tr( "(0.0, 0.0)" ) );
    M_position_label->setObjectName( "position" );

    int min_width = M_position_label->fontMetrics().horizontalAdvance(  tr( "(-60.0, -30.0)" ) ) + 16;
    M_position_label->setMinimumWidth( min_width );
    M_position_label->setAlignment( Qt::AlignRight );

    this->statusBar()->addPermanentWidget( M_position_label );

    //QSlider * slider = new QSlider( Qt::Horizontal );
    //this->statusBar()->addWidget( slider );

    //QLineEdit * edit = new QLineEdit( tr( "0" ) );
    //edit->setMaximumSize( 36, 20 );
    //this->statusBar()->addWidget( edit );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createFieldCanvas()
{
    M_field_canvas = new FieldCanvas( M_main_data );
    //M_field_canvas->setParent( this );
    this->setCentralWidget( M_field_canvas );

    M_field_canvas->setFocus();

    connect( this, SIGNAL( viewUpdated() ),
             M_field_canvas, SLOT( update() ) );
    //M_field_canvas, SLOT( repaint() ) );

    connect( M_field_canvas, SIGNAL( mouseMoved( const QPoint & ) ),
             this, SLOT( updatePositionLabel( const QPoint & ) ) );
    connect( this, &MainWindow::viewUpdated,
             this, &MainWindow::updateHeatmapViews );

    connect( M_field_canvas, SIGNAL( dropBall( const QPoint & ) ),
             this, SLOT( dropBall( const QPoint & ) ) );
    connect( M_field_canvas, SIGNAL( freeKickLeft( const QPoint & ) ),
             this, SLOT( freeKickLeft( const QPoint & ) ) );
    connect( M_field_canvas, SIGNAL( freeKickRight( const QPoint & ) ),
             this, SLOT( freeKickRight( const QPoint & ) ) );

    connect( M_field_canvas, SIGNAL( playModeChanged( int, const QPoint & ) ),
             this, SLOT( changePlayMode( int, const QPoint & ) ) );

    M_field_canvas->setNormalMenu( createNormalPopupMenu() );
    M_field_canvas->setSystemMenu( createSystemPopupMenu() );
    M_field_canvas->setMonitorMenu( createMonitorPopupMenu() );
}

/*-------------------------------------------------------------------*/
/*!

 */
QMenu *
MainWindow::createNormalPopupMenu()
{
    QMenu * menu = new QMenu( M_field_canvas );
    menu->addAction( M_open_rcg_act );
    menu->addAction( M_connect_monitor_act );
    // #ifndef Q_WS_WIN
    //         menu->addAction( M_restart_server_act );
    // #endif

    return menu;
}

/*-------------------------------------------------------------------*/
/*!

 */
QMenu *
MainWindow::createSystemPopupMenu()
{
    QMenu * menu = new QMenu( M_field_canvas );
    menu->addAction( M_open_rcg_act );
    menu->addAction( M_connect_monitor_act );
    menu->addSeparator();
    menu->addAction( M_kill_server_act );
    // menu->addAction( M_restart_server_act );

    return menu;
}

/*-------------------------------------------------------------------*/
/*!

 */
QMenu *
MainWindow::createMonitorPopupMenu()
{
    QMenu * menu = new QMenu( M_field_canvas );

    menu->addAction( M_kick_off_act );
    menu->addSeparator();
    menu->addAction( tr( "Drop Ball" ),
                     M_field_canvas, SLOT( dropBall() ) );
    {
        QAction * act = new QAction( tr( "Drop Ball There" ), this );
        act->setObjectName( "drop_ball" );
        act->setStatusTip( tr( "Drop ball at the current ball position." ) );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( dropBallThere() ) );
        menu->addAction( act );
    }
    menu->addAction( tr( "Free Kick Left" ),
                     M_field_canvas, SLOT( freeKickLeft() ) );
    menu->addAction( tr( "Free Kick Right" ),
                     M_field_canvas, SLOT( freeKickRight() ) );
    //
    menu->addSeparator();

    //
    QMenu * playmode_menu = menu->addMenu( tr( "Change Playmode" ) );
    {
        const char * playmode_strings[] = PLAYMODE_STRINGS;

        QSignalMapper * mapper = new QSignalMapper( this );
        for ( int mode = 0; mode < rcsc::PM_MAX; ++mode )
        {
            if ( mode == rcsc::PM_BeforeKickOff
                 || mode == rcsc::PM_PlayOn
                 || mode == rcsc::PM_KickIn_Left
                 || mode == rcsc::PM_KickIn_Right
                 || mode == rcsc::PM_CornerKick_Left
                 || mode == rcsc::PM_CornerKick_Right
                 || mode == rcsc::PM_GoalKick_Left
                 || mode == rcsc::PM_GoalKick_Right
                 || mode == rcsc::PM_Foul_Charge_Left
                 || mode == rcsc::PM_Foul_Charge_Right
                 || mode == rcsc::PM_Foul_Push_Left
                 || mode == rcsc::PM_Foul_Push_Right
                 || mode == rcsc::PM_Back_Pass_Left
                 || mode == rcsc::PM_Back_Pass_Right
                 || mode == rcsc::PM_GoalKick_Right
                 || mode == rcsc::PM_IndFreeKick_Left
                 || mode == rcsc::PM_IndFreeKick_Right )
            {
                QAction * act = new QAction( M_playmode_change_act_group );
                act->setText( QString::fromLatin1( playmode_strings[mode] ) );
                connect( act, SIGNAL( triggered() ), mapper, SLOT( map() ) );
                mapper->setMapping( act, mode );
            }
        }
        connect( mapper, SIGNAL( mappedInt( int ) ),
                 M_field_canvas, SLOT( changePlayMode( int ) ) );
    }

    for( QAction * act : M_playmode_change_act_group->actions() )
    {
        playmode_menu->addAction( act );
    }

    //
    menu->addSeparator();
    //
    {
        QAction * act = new QAction( tr( "Yellow Card" ), this );
        act->setObjectName( "yellow_card" );
        act->setStatusTip( tr( "Call yellow card to the selected player." ) );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( yellowCard() ) );
        menu->addAction( act );
    }
    {
        QAction * act = new QAction( tr( "Red Card" ), this );
        act->setObjectName( "red_card" );
        act->setStatusTip( tr( "Call red card to the selected player." ) );
        connect( act, SIGNAL( triggered() ),
                 this, SLOT( redCard() ) );
        menu->addAction( act );
    }

    return menu;
}

/*-------------------------------------------------------------------*/
/*!

 */
QMenu *
MainWindow::createOfflinePopupMenu()
{
    QMenu * menu = new QMenu( M_field_canvas );

    // menu->addAction( tr( "Evaluate Point" ),
    //                  M_field_canvas, SLOT( evaluatePoint() ) );

    return menu;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::createViewConfigDialog()
{
    if ( M_view_config_dialog )
    {
        return;
    }

    M_view_config_dialog = new ViewConfigDialog( this, M_main_data );

    //M_view_config_dialog->setParent( this, Qt::Dialog );
    M_view_config_dialog->hide();

    connect( M_view_config_dialog, SIGNAL( configured() ),
             this, SIGNAL( viewUpdated() ) );

    connect( M_view_config_dialog, SIGNAL( canvasResized( const QSize & ) ),
             this, SLOT( resizeCanvas( const QSize & ) ) );

    connect( M_field_canvas, SIGNAL( focusChanged( const QPoint & ) ),
             M_view_config_dialog, SLOT( setFocusPoint( const QPoint & ) ) );

    connect( M_view_config_dialog, SIGNAL( configured() ),
             M_field_canvas, SLOT( setRedrawAllFlag()  ) );

    //
    // set action
    //

    connect( M_zoom_in_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( zoomIn() ) );
    connect( M_zoom_out_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( zoomOut() ) );
    connect( M_fit_to_screen_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( fitToScreen() ) );
    connect( M_toggle_enlarge_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleEnlarge() ) );
    connect( M_toggle_reverse_side_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleReverseSide() ) );
    connect( M_toggle_player_reverse_draw_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( togglePlayerReverseDraw() ) );
    connect( M_toggle_show_player_number_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowPlayerNumber() ) );
    connect( M_toggle_show_player_type_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowPlayerType() ) );
    connect( M_toggle_show_stamina_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowStamina() ) );
    connect( M_toggle_show_view_area_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowViewArea() ) );
    connect( M_toggle_show_focus_point_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowFocusPoint() ) );
    connect( M_toggle_show_body_shadow_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowBodyShadow() ) );
    connect( M_toggle_show_catchable_area_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowCatchableArea() ) );
    connect( M_toggle_show_tackle_area_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowTackleArea() ) );
    connect( M_toggle_show_kick_accel_area_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowKickAccelArea() ) );
    connect( M_toggle_show_pointto_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowPointto() ) );
    connect( M_toggle_show_attentionto_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowAttentionto() ) );
    connect( M_toggle_show_score_board_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowScoreBoard() ) );
    connect( M_toggle_show_team_graphic_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowTeamGraphic() ) );
    connect( M_toggle_show_ball_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowBall() ) );
    connect( M_toggle_show_players_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowPlayers() ) );
    connect( M_toggle_show_flags_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowFlags() ) );
    connect( M_toggle_show_offside_line_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleShowOffsideLine() ) );
    for ( int i = 0; i < 12; ++i )
    {
        int num = i;
        connect( M_select_left_agent_act[i], &QAction::triggered,
                 [this, num]() { M_view_config_dialog->selectAgent( num + 1 ); } );
        num = i + 12;
        connect( M_select_right_agent_act[i], &QAction::triggered,
                 [this, num]() { M_view_config_dialog->selectAgent( num + 1 ); } );
    }

    connect( M_toggle_focus_ball_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleFocusBall() ) );
    connect( M_toggle_focus_player_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleFocusPlayer() ) );
    connect( M_toggle_select_auto_all_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleSelectAutoAll() ) );
    connect( M_toggle_select_auto_left_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleSelectAutoLeft() ) );
    connect( M_toggle_select_auto_right_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( toggleSelectAutoRight() ) );
    connect( M_unselect_act, SIGNAL( triggered() ),
             M_view_config_dialog, SLOT( setUnselect() ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::closeEvent( QCloseEvent * event )
{
    if ( M_formation_editor_window
         && ! M_formation_editor_window->saveChanges() )
    {
        event->ignore();
        return;
    }

    if ( M_label_editor_window
         && ! M_label_editor_window->saveChanges() )
    {
        event->ignore();
        return;
    }

    if ( M_mark_assignment_editor
         && ! M_mark_assignment_editor->checkAndWarnUnsavedChanges() )
    {
        event->ignore();
        return;
    }

    event->ignore();

    //QCoreApplication::instance()->quit();
    qApp->quit();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::resizeEvent( QResizeEvent * event )
{
    event->accept();

    if ( M_view_config_dialog
         && M_view_config_dialog->isVisible() )
    {
        M_view_config_dialog->updateFieldScale();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::wheelEvent( QWheelEvent * event )
{
    const int delta = event->angleDelta().y();

    //
    // set window opacity
    //
    if ( event->modifiers() == Qt::ControlModifier )
    {
        if ( delta < 0 )
        {
            this->setWindowOpacity( std::max( 0.1, this->windowOpacity() - 0.05 ) );
        }
        else
        {
            this->setWindowOpacity( std::min( 1.0, this->windowOpacity() + 0.05 ) );
        }

        event->accept();
        return;
    }

    if ( delta < 0 )
    {
        M_log_player->stepForward();
    }
    else
    {
        M_log_player->stepBack();
    }

    event->accept();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::dragEnterEvent( QDragEnterEvent * event )
{
    if ( event->mimeData()->hasFormat( "text/uri-list" ) )
    {
        event->acceptProposedAction();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::dropEvent( QDropEvent * event )
{
    const QMimeData * mimedata = event->mimeData();

    QList< QUrl > urls = mimedata->urls();

    //     std::cerr << "urls size = " << urls.size() << std::endl;

    //     for ( int i = 0; i < urls.size() && i < 32; ++i )
    //     {
    //         std::cerr << "url " << i << ": "
    //                   << urls.at(i).path().toStdString()
    //                   << std::endl;
    //     }

    while ( ! urls.empty()
            && urls.back().isEmpty() )
    {
        urls.pop_back();
    }

    if ( urls.empty() )
    {
        QMessageBox::information( this,
                                  tr( "Information" ),
                                  tr( "Dropped data has no file path." ),
                                  QMessageBox::Ok, QMessageBox::NoButton );
    }
    else if ( urls.size() == 1 )
    {
        openRCG( urls.front().toLocalFile() );
    }
    else if ( urls.size() > 1 )
    {
        QMessageBox::critical( this,
                               tr( "Error" ),
                               tr( "Too many files are dropped." ),
                               QMessageBox::Ok, QMessageBox::NoButton );
    }

    event->acceptProposedAction();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openRCG()
{
#ifdef HAVE_LIBZ
    QString filter( tr( "Game Log files (*.rcg *.rcg.gz);;"
                        "All files (*)" ) );
#else
    QString filter( tr( "Game Log files (*.rcg);;"
                        "All files (*)" ) );
#endif

    //QFileInfo default_path_info( QString::fromStdString( Options::instance().gameLogFilePath() ) );
    QString file_path = QFileDialog::getOpenFileName( this,
                                                      tr( "Choose a game log file to open" ),
                                                      //default_path_info.absolutePath(),
                                                      M_last_gamelog_dir,
                                                      filter );

    if ( file_path.isEmpty() )
    {
        //std::cerr << "MainWindow::opneRCG() empty file path" << std::endl;
        return;
    }

    //std::cerr << "file = [" << file_path.toStdString() << ']' << std::endl;

    openRCG( file_path );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openRCG( const QString & file_path )
{
    if ( ! QFile::exists( file_path ) )
    {
        std::cerr << "File [" << file_path.toStdString()
                  << "] does not exist."
                  << std::endl;
        QMessageBox::critical( this,
                               tr( "Error" ),
                               file_path + tr( " does not exist." ),
                               QMessageBox::Ok, QMessageBox::NoButton );
        return;
    }

    disconnectMonitor();
    M_log_player->stop();

    M_game_log_name.clear();
    // the ranges to export were of the log before
    M_export_ranges->clear();
    if ( ! M_main_data.openRCG( file_path.toStdString() ) )
    {
        QString err_msg = tr( "Failed to read [" );
        err_msg += file_path;
        err_msg += tr( "]" );
        QMessageBox::critical( this,
                               tr( "Error" ),
                               err_msg,
                               QMessageBox::Ok, QMessageBox::NoButton );
        this->setWindowTitle( tr( PACKAGE_NAME ) );
        updateExportAction();
        return;
    }

    if ( M_main_data.viewHolder().monitorViewCont().empty() )
    {
        QString err_msg = tr( "Empty log file [" );
        err_msg += file_path;
        err_msg += tr( "]" );
        QMessageBox::critical( this,
                               tr( "Error" ),
                               err_msg,
                               QMessageBox::Ok, QMessageBox::NoButton );
        this->setWindowTitle( tr( PACKAGE_NAME ) );
        updateExportAction();
        return;
    }

    QFileInfo file_info( file_path );

    Options::instance().setGameLogFilePath( file_info.absoluteFilePath().toStdString() );
    M_last_gamelog_dir = file_info.absolutePath();
    M_game_log_name = file_info.fileName();

    if ( M_player_type_dialog )
    {
        M_player_type_dialog->updateData();
    }

    if ( M_debug_message_window )
    {
        M_debug_message_window->clearAll();
    }

    if ( M_label_editor_window )
    {
        M_label_editor_window->clearAll();
    }

    if ( M_simple_label_selector )
    {
        M_simple_label_selector->clearAll();
    }

    if ( M_mark_assignment_editor )
    {
        M_mark_assignment_editor->clearAll();
    }

    if ( M_view_config_dialog )
    {
        M_view_config_dialog->fitToScreen();
    }

    if ( ! Options::instance().anonymousMode() )
    {
        //this->setWindowTitle( file_info.baseName() + tr( " - "PACKAGE_NAME ) );
        QString name = file_info.fileName();
        if ( name.length() > 128 )
        {
            name.replace( 125, name.length() - 125, tr( "..." ) );
        }
        this->setWindowTitle( name + tr( " - " PACKAGE_NAME ) );
    }

    // M_toggle_debug_server_act->setChecked( false );

    updateExportAction();

    emit viewUpdated();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::saveRCG()
{
    if ( M_main_data.viewHolder().monitorViewCont().empty() )
    {
        QMessageBox::warning( this,
                              tr( "Error" ),
                              tr( "No Monitor View Data!" ) );
        return;
    }

    QString default_file_name;
    {
        const MonitorViewData::ConstPtr view = M_main_data.viewHolder().lastMonitorView();

        if ( view )
        {
            default_file_name
                = QDateTime::currentDateTime().toString( "yyyyMMddhhmm-" );

            QString left_team = QString::fromStdString( view->leftTeam().name() );
            QString left_score = QString::number( view->leftTeam().score() );

            QString right_team = QString::fromStdString( view->rightTeam().name() );
            QString right_score = QString::number( view->rightTeam().score() );

            default_file_name += left_team;
            default_file_name += tr( "_" );
            default_file_name += left_score;
            default_file_name += tr( "-" );
            default_file_name += right_team;
            default_file_name += tr( "_" );
            default_file_name += right_score;

            default_file_name += tr( ".rcg" );
        }
    }

#ifdef HAVE_LIBZ
    QString filter( tr( "Game Log files (*.rcg *.rcg.gz);;"
                        "All files (*)" ) );
#else
    QString filter( tr( "Game Log files (*.rcg);;"
                        "All files (*)" ) );
#endif

    const QFileInfo default_path_info( QString::fromStdString( Options::instance().gameLogFilePath() ) );
    QString default_path = default_path_info.absoluteFilePath();
    if ( ! default_file_name.isEmpty() )
    {
        default_path = default_path_info.absolutePath();
        default_path += QDir::separator(); //tr( "/" );
        default_path += default_file_name;
    }

    QString file_path = QFileDialog::getSaveFileName( this,
                                                      tr( "Save a game log file as" ),
                                                      default_path,
                                                      filter );

    if ( file_path.isEmpty() )
    {
        std::cerr << __FILE__ << ": (saveRCG) empty file path" << std::endl;
        return;
    }

    std::cerr << __FILE__ << ": (saveRCG) "
              << "save game log data to the file = [" << file_path.toStdString()
              << ']' << std::endl;

    // update game log dir
    QFileInfo file_info( file_path );
    Options::instance().setGameLogFilePath( file_info.absoluteFilePath().toStdString() );

    if ( file_info.isDir() )
    {
        std::cerr << __FILE__ << ": (saveRCG) "
                  << "the file path is a directory. file = [" << file_path.toStdString()
                  << ']' << std::endl;
        QMessageBox::critical( this,
                               tr( "Error" ),
                               tr( "The specified file path is a directory." ),
                               QMessageBox::Ok, QMessageBox::NoButton );
        return;
    }

    if ( file_info.exists() )
    {
        std::cerr << __FILE__ << ": (saveRCG) "
                  << "the file already exists. file = [" << file_path.toStdString()
                  << ']' << std::endl;
        QMessageBox::StandardButton ret = QMessageBox::question( this,
                                                                 tr( "Confirm" ),
                                                                 tr( "The specified file already exists. Do you want to overwrite it?" ),
                                                                 QMessageBox::Yes | QMessageBox::No );
        if ( ret != QMessageBox::Yes )
        {
            std::cerr << __FILE__ << ": (saveRCG) canceled by user." << std::endl;
            return;
        }
    }

    const QString extension = file_info.suffix().toLower();
    const QString complete_extension = file_info.completeSuffix().toLower();
    
    // check gzip usability
    bool is_gzip = false;
    if ( file_info.suffix().toLower() == "gz" )
    {
#ifdef HAVE_LIBZ
        if ( file_info.completeSuffix().toLower() != "rcg.gz" )
        {
            file_path = file_info.absolutePath() + QDir::separator() + file_info.completeBaseName() + ".rcg.gz";
            file_info.setFile( file_path );
        }
        is_gzip = true;
#else
        // erase '.gz'
        file_path = file_info.absolutePath() + QDir::separator() + file_info.completeBaseName() + ".rcg";
        file_info.setFile( file_path );
#endif
    }

    // check the extention string
    if ( ! is_gzip )
    {
        if ( file_info.suffix().toLower() != "rcg" )
        {
            file_path = file_info.absolutePath() + QDir::separator() + file_info.completeBaseName() + ".rcg";
            file_info.setFile( file_path );
        }
    }

    M_main_data.saveRCG( file_path.toStdString() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openDebugView()
{
    //std::cerr << __FILE__ << ": (openDebugView)" << std::endl;

    QString default_dir
        = QString::fromStdString( Options::instance().debugLogDir() );
#if 0
    QString dir_path
        = QFileDialog::getExistingDirectory( this,
                                             tr( "Choose a debug view log directory" ),
                                             default_dir );
#endif
    DirSelector selector( this,
                          tr( "Choose a debug view log directory" ),
                          default_dir );

    if ( ! selector.exec() )
    {
        std::cerr << __FILE__ << ": (openDebugView) canceled" << std::endl;
        return;
    }

    QString dir_path = selector.dirPath();

    if ( dir_path.isEmpty() )
    {
        std::cerr << __FILE__ << ": (openDebugView) empty dir path" << std::endl;
        return;
    }

    std::cerr << "open the debug view. dir = [" << dir_path.toStdString() << std::endl;

    M_main_data.openDebugView( dir_path.toStdString() );
    // the heatmaps in the files are drawn, and their names are shown (docs/plan/2026-12-25-00_heatmap.md 4.5)
    emit viewUpdated();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::saveDebugView()
{
    //std::cerr << "MainWindow::saveDebugView()" << std::endl;
#if 0
    QString dir_path
        = QFileDialog::getExistingDirectory( this,
                                             tr( "Choose a directory to save a debug view logs" ) );

#endif
    DirSelector selector( this,
                          tr( "Choose a debug view log directory" ),
                          QDir::currentPath() );

    if ( ! selector.exec() )
    {
        std::cerr << __FILE__ << "(openDebugView) canceled" << std::endl;
        return;
    }

    QString dir_path = selector.dirPath();

    if ( dir_path.isEmpty() )
    {
        std::cerr << __FILE__ << ": (openDebugView() empty dir path" << std::endl;
        return;
    }

    std::cerr << "save debug view. dir = [" << dir_path.toStdString() << std::endl;


    M_main_data.saveDebugView( dir_path.toStdString() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openDrawData()
{
    QString filter( tr( "Draw data file (*.txt *.csv *.tsv);;"
                        "All files (*)" ) );
    QString default_dir = QString::fromStdString( Options::instance().drawDataFile() );

    QString file_path = QFileDialog::getOpenFileName( this,
                                                      tr( "Choose a draw data file" ),
                                                      default_dir,
                                                      filter );
    if ( file_path.isEmpty() )
    {
        return;
    }

    openDrawData( file_path );
}


/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openDrawData( const QString & file_path )
{
    if ( ! QFile::exists( file_path ) )
    {
        std::cerr << "File [" << file_path.toStdString() << "] does not exist." << std::endl;
        QMessageBox::critical( this,
                               tr( "Error" ),
                               file_path + tr( " does not exist." ),
                               QMessageBox::Ok, QMessageBox::NoButton );
        return;
    }

    if ( ! M_main_data.openDrawData( file_path.toStdString() ) )
    {
        QString err_msg = tr( "Failed to read [" );
        err_msg += file_path;
        err_msg += tr( "]" );
        QMessageBox::critical( this,
                               tr( "Error" ),
                               err_msg,
                               QMessageBox::Ok, QMessageBox::NoButton );
        return;
    }

    if ( ! Options::instance().showDrawData() )
    {
        Options::instance().toggleShowDrawData();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openHeatmap()
{
    const std::string & last_file = Options::instance().heatmapFile();
    const QString file_path = QFileDialog::getOpenFileName( this,
                                                            tr( "Choose a file of heatmaps" ),
                                                            ( last_file.empty()
                                                              ? M_last_gamelog_dir
                                                              : QString::fromStdString( last_file ) ),
                                                            tr( "Heatmap files (*.txt *.log *.gz);;"
                                                                "All files (*)" ) );
    if ( ! file_path.isEmpty() )
    {
        openHeatmap( file_path );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::openHeatmap( const QString & file_path )
{
    std::string error;
    if ( ! M_main_data.openHeatmap( file_path.toStdString(), &error ) )
    {
        QMessageBox::critical( this,
                               tr( "Error" ),
                               tr( "Failed to read [%1]: %2" ).arg( file_path, QString::fromStdString( error ) ),
                               QMessageBox::Ok, QMessageBox::NoButton );
        return;
    }

    Options::instance().setHeatmapFile( file_path.toStdString() );
    updateHeatmapViews();
    const std::string & name = Options::instance().getHeatmapOptions( Options::HEATMAP_FILE ).name_;
    this->statusBar()->showMessage( tr( "Heatmap: %1" ).arg( QString::fromStdString( name ) ), 3000 );
    M_field_canvas->update();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::kickOff()
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        M_monitor_client->sendKickOff();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::setLiveMode()
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        M_log_player->setLiveMode();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::connectMonitor()
{
    connectMonitorTo( "127.0.0.1" );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::connectMonitorTo()
{
    if ( M_last_connected_host.isEmpty() )
    {
        M_last_connected_host = "127.0.0.1";
    }

    MonitorTransport::Type transport = MonitorTransport::UDP;
    parse_monitor_transport_type( QString::fromStdString( Options::instance().transport() ),
                                  &transport );

    ConnectDialog dialog( this,
                          M_last_connected_host,
                          transport,
                          Options::instance().port(),
                          QString::fromStdString( Options::instance().wsPath() ) );
    if ( dialog.exec() != QDialog::Accepted
         || dialog.host().isEmpty() )
    {
        return;
    }

    // keep the values during this run for connectMonitor() and startServer().
    // they are not saved in ~/.soccerwindow2.
    // the host name is kept by connectMonitorTo( const char * ) if connected.
    Options::instance().setTransport( monitor_transport_type_name( dialog.transport() ).toStdString() );
    Options::instance().setPort( dialog.port() );
    Options::instance().setWSPath( dialog.wsPath().toStdString() );

    connectMonitorTo( dialog.host().toStdString().c_str() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::connectMonitorTo( const char * hostname )
{
    if ( std::strlen( hostname ) == 0 )
    {
        std::cerr << __FILE__ << ": (connectMonitorTo) "
                  << "Empty host name! Connection failed!" << std::endl;
        return;
    }

    if ( M_monitor_client )
    {
        disconnectMonitor();
    }

    MonitorTransport::Type type = MonitorTransport::UDP;
    if ( ! parse_monitor_transport_type( QString::fromStdString( Options::instance().transport() ),
                                         &type ) )
    {
        showConnectionFailure( tr( "Unsupported transport [%1]." )
                               .arg( QString::fromStdString( Options::instance().transport() ) ) );
        return;
    }

    QString error;
    MonitorTransport * transport = create_monitor_transport( type,
                                                             QString::fromStdString( Options::instance().wsPath() ),
                                                             this,
                                                             &error );
    if ( ! transport )
    {
        showConnectionFailure( error );
        return;
    }

    M_monitor_client = new MonitorClient( this,
                                          M_main_data,
                                          transport,
                                          Options::instance().clientVersion() );

    connect( M_monitor_client, &MonitorClient::received,
             this, &MainWindow::receiveMonitorPacket );
    connect( M_monitor_client, &MonitorClient::disconnectRequested,
             this, &MainWindow::disconnectMonitor );
    connect( M_monitor_client, &MonitorClient::errorMessage,
             this, &MainWindow::showMonitorError );

    if ( ! M_monitor_client->start( QString::fromLocal8Bit( hostname ),
                                    static_cast< quint16 >( Options::instance().port() ),
                                    &error ) )
    {
        delete M_monitor_client;
        M_monitor_client = nullptr;
        showConnectionFailure( error );
        return;
    }

    std::cerr << "Connect to rcssserver on [" << M_monitor_client->peerName().toStdString()
              << "] ..." << std::endl;
    this->statusBar()->showMessage( tr( "Connect to %1 ..." ).arg( M_monitor_client->peerName() ),
                                    5000 );

    M_last_connected_host = hostname;

    // reset all data
    M_main_data.clear();
    M_game_log_name.clear();
    M_export_ranges->clear();

    if ( M_player_type_dialog )
    {
        M_player_type_dialog->hide();
    }

    if ( M_debug_message_window )
    {
        M_debug_message_window->clearAll();
    }

    if ( M_label_editor_window )
    {
        M_label_editor_window->clearAll();
    }

    if ( M_simple_label_selector )
    {
        M_simple_label_selector->clearAll();
    }

    if ( M_mark_assignment_editor )
    {
        M_mark_assignment_editor->clearAll();
    }

    if ( M_view_config_dialog )
    {
        M_view_config_dialog->fitToScreen();
    }

    if ( M_toggle_debug_server_act->isChecked() )
    {
        std::cerr << "Start the debug server." << std::endl;
        stopDebugServer();
        startDebugServer();
    }

    Options::instance().setMonitorClientMode( true );

    M_save_rcg_act->setEnabled( false );

    M_kick_off_act->setEnabled( true );
    M_set_live_mode_act->setEnabled( true );
    M_connect_monitor_act->setEnabled( false );
    M_connect_monitor_to_act->setEnabled( false );
    M_disconnect_monitor_act->setEnabled( true );
    M_kill_server_act->setEnabled( true );

    M_toggle_debug_server_act->setEnabled( true );
    updateExportAction();

    M_log_player->setLiveMode();

    // dispinit is sent by M_monitor_client when the connection is established.

    if ( QApplication::overrideCursor() )
    {
        QApplication::restoreOverrideCursor();
    }

    this->setWindowTitle( tr( PACKAGE_NAME ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::disconnectMonitor()
{
    if ( M_monitor_client )
    {
        // no more notification from the client
        QObject::disconnect( M_monitor_client, nullptr, this, nullptr );

        M_monitor_client->disconnect();

        // this method may be called from the signal of M_monitor_client.
        M_monitor_client->deleteLater();
        M_monitor_client = nullptr;
    }

    if ( M_debug_server )
    {
        delete M_debug_server;
        M_debug_server = nullptr;
    }

    Options::instance().setMonitorClientMode( false );

    M_save_rcg_act->setEnabled( true );

    M_kick_off_act->setEnabled( false );
    M_set_live_mode_act->setEnabled( false );
    M_connect_monitor_act->setEnabled( true );
    M_connect_monitor_to_act->setEnabled( true );
    M_disconnect_monitor_act->setEnabled( false );
    M_kill_server_act->setEnabled( false );

    M_toggle_debug_server_act->setEnabled( false );
    updateExportAction();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showMonitorError( const QString & msg )
{
    // MonitorClient has printed the message to stderr.
    this->statusBar()->showMessage( msg, 5000 );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showConnectionFailure( const QString & reason )
{
    std::cerr << "Connection failed. " << reason.toStdString() << std::endl;
    this->statusBar()->showMessage( tr( "Connection failed. %1" ).arg( reason ), 5000 );

    // the wait cursor may have been set by startServer().
    if ( QApplication::overrideCursor() )
    {
        QApplication::restoreOverrideCursor();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::killServer()
{
    disconnectMonitor();

    Options::instance().setKillServer( false );

    if ( Options::instance().serverPID() != 0 )
    {
        Options::instance().setServerPID( 0 );
        ::kill( pid_t( Options::instance().serverPID() ), SIGINT );
    }
    else
    {
        //std::system( "killall -INT rcssserver" );
        std::cerr << "MainWindow::killServer()" << std::endl;
        const QString command( "killall" );
        const QStringList args( { "-SIGINT", "rcssserver" } );
        QProcess::execute( command, args );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::startServer()
{
    Options::instance().setServerPID( 0 );
    Options::instance().setKillServer( true );

    QString server_command;
    if ( M_server_command.isEmpty() )
    {
        server_command = QString::fromStdString( Options::instance().serverPath() );
    }
    else
    {
        server_command = M_server_command;
        M_server_command.resize( 0 );
    }

    if ( server_command.isEmpty() )
    {
        M_server_args.clear();
        return;
    }

    QStringList args = M_server_args;
    add_transport_port_arg( args );

    QProcess::startDetached( server_command, args );
    M_server_args.clear();

    if ( ! QApplication::overrideCursor() )
    {
        QApplication::setOverrideCursor( QCursor( Qt::WaitCursor ) );
    }

    QTimer::singleShot( 1000,
                        this, SLOT( connectMonitor() ) );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::restartServer()
{
    restartServer( Options::instance().serverPath().c_str(), QStringList() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::restartServer( const QString & command,
                           const QStringList & args )
{
    static bool s_last_auto_start = false;

    M_server_command = command;
    M_server_args = args;

    const bool auto_start = args.contains( "server::team_l_start" );

    if ( M_monitor_client )
    {
        killServer();

        if ( ! QApplication::overrideCursor() )
        {
            QApplication::setOverrideCursor( QCursor( Qt::WaitCursor ) );
        }

        int timer_msec = 1000;
        if ( s_last_auto_start )
        {
            timer_msec = 3000;
        }

        QTimer::singleShot( timer_msec,
                            this, SLOT( startServer() ) );
    }
    else
    {
        startServer();
    }

    s_last_auto_start = auto_start;
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showLauncherDialog()
{
    if ( M_launcher_dialog )
    {
        M_launcher_dialog->setVisible( ! M_launcher_dialog->isVisible() );
    }
    else
    {
        M_launcher_dialog = new LauncherDialog( this );
        M_launcher_dialog->show();

        QSize size = M_launcher_dialog->size();
        M_launcher_dialog->setMinimumSize( size );
        M_launcher_dialog->setMaximumSize( 1024, size.height() );

        connect( M_launcher_dialog, SIGNAL( launchServer( const QString &, const QStringList& ) ),
                 this, SLOT( restartServer( const QString &, const QStringList & ) ) );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleMenuBar()
{
    this->menuBar()->setVisible( ! this->menuBar()->isVisible() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleToolBar()
{
    M_log_player_tool_bar->setVisible( ! M_log_player_tool_bar->isVisible() );
    //M_monitor_tool_bar->setVisible( ! M_monitor_tool_bar->isVisible() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleStatusBar()
{
    this->statusBar()->setVisible( ! this->statusBar()->isVisible() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleFullScreen()
{
    if ( this->isFullScreen() )
    {
        this->showNormal();
    }
    else
    {
        this->showFullScreen();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showPlayerTypeDialog()
{
    if ( M_player_type_dialog )
    {
        M_player_type_dialog->setVisible( ! M_player_type_dialog->isVisible() );
    }
    else
    {
        M_player_type_dialog = new PlayerTypeDialog( this, M_main_data );
        M_player_type_dialog->show();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showTrainerDialog()
{
    if ( M_trainer_dialog )
    {
        M_trainer_dialog->setVisible( ! M_trainer_dialog->isVisible() );
    }
    else
    {
        M_trainer_dialog
            = new TrainerDialog( this,
                                 M_main_data,
                                 M_main_data.getTrainerData() );
        connect( M_trainer_dialog, SIGNAL( executed() ),
                 this, SLOT( moveObjects() ) );

        M_trainer_dialog->show();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showDetailDialog()
{
    if ( M_detail_dialog )
    {
        M_detail_dialog->setVisible( ! M_detail_dialog->isVisible() );
    }
    else
    {
        M_detail_dialog = new DetailDialog( this, M_main_data );
        connect( this,  SIGNAL( viewUpdated() ),
                 M_detail_dialog, SLOT( updateLabels() ) );

        M_detail_dialog->show();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::changeStyle( bool checked )
{
    if ( ! checked )
    {
        return;
    }

    QAction * action = qobject_cast< QAction * >( sender() );

    // UIStyle emphasizes the checked tool buttons on the selected style.
    QApplication::setStyle( new UIStyle( action->data().toString() ) );

    // setStyle() may reset the palette.
    applyUIColorScheme();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::changeUIColorScheme( QAction * action )
{
    if ( ! action )
    {
        return;
    }

    const Options::UIColorScheme scheme = static_cast< Options::UIColorScheme >( action->data().toInt() );
    Options::instance().setUIColorScheme( scheme );
    applyUIColorScheme();

    // Save the selection immediately.
    // The value given by the command line option is not saved.
    QSettings settings( QDir::homePath() + "/.soccerwindow2",
                        QSettings::IniFormat );
    settings.beginGroup( "Options" );
    settings.setValue( "ui_color_scheme", ui_color_scheme_name( scheme ) );
    settings.endGroup();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::applyUIColorScheme()
{
    const Options::UIColorScheme scheme = Options::instance().uiColorScheme();

    switch ( scheme ) {
    case Options::UI_COLOR_SCHEME_LIGHT:
        QApplication::setPalette( UIPalette::light() );
        break;
    case Options::UI_COLOR_SCHEME_DARK:
        QApplication::setPalette( UIPalette::dark() );
        break;
    case Options::UI_COLOR_SCHEME_SYSTEM:
    default:
        // the palette of the desktop (Qt6 follows its dark color scheme)
        QApplication::setPalette( M_system_palette );
        break;
    }

    for ( QAction * act : M_ui_color_scheme_act_group->actions() )
    {
        if ( act->data().toInt() == static_cast< int >( scheme ) )
        {
            act->setChecked( true );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showColorSettingDialog()
{
    ColorSettingDialog dlg( this );

    connect( &dlg, SIGNAL( colorChanged() ),
             M_field_canvas, SLOT( redrawAll() ) );

    dlg.exec();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showFontSettingDialog()
{
    FontSettingDialog dlg( this );

    connect( &dlg, SIGNAL( fontChanged() ),
             M_field_canvas, SLOT( redrawAll() ) );

    dlg.exec();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showViewConfigDialog()
{
    M_view_config_dialog->setVisible( ! M_view_config_dialog->isVisible() );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showHeatmapWindow()
{
    if ( ! M_heatmap_window )
    {
        M_heatmap_window = new HeatmapWindow( M_main_data, this );
        M_heatmap_window->setObjectName( "heatmap_window" );
        connect( M_heatmap_window, &HeatmapWindow::openRequested,
                 this, [this]() { openHeatmap(); } );
        connect( M_heatmap_window, &HeatmapWindow::configured,
                 M_field_canvas, QOverload<>::of( &QWidget::update ) );
    }
    M_heatmap_window->show();
    M_heatmap_window->raise();
    M_heatmap_window->activateWindow();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showFormationEditorWindow()
{
    if ( M_formation_editor_window )
    {
        M_formation_editor_window->setVisible( ! M_formation_editor_window->isVisible() );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showDebugMessageWindow()
{
    if ( M_debug_message_window )
    {
        M_debug_message_window
            ->setVisible( ! M_debug_message_window->isVisible() );
    }
    //     else
    //     {
    //         M_debug_message_window = new DebugMessageWindow( this,
    //                                                          M_main_data );
    //         connect( M_debug_message_window, SIGNAL( configured() ),
    //                  this, SIGNAL( viewUpdated() ) );

    //         M_debug_message_window->show();
    //     }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::toggleDebugServer( bool on )
{
    if ( on )
    {
        startDebugServer();
    }
    else
    {
        stopDebugServer();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::startDebugServer()
{
    if ( M_debug_server )
    {
        // the server instance has already existed.
        return;
    }

    int port = static_cast< int >( Options::instance().debugServerPort() );

    M_debug_server = new DebugServer( this, M_main_data, port );

    if ( ! M_debug_server->isConnected() )
    {
        std::cerr << __FILE__ << ": (startDebugServer) "
                  << "failed to create Debug Server" << std::endl;
        M_toggle_debug_server_act->setChecked( false );

        delete M_debug_server;
        M_debug_server = nullptr;
        return;
    }

    M_toggle_debug_server_act->setChecked( true );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::stopDebugServer()
{
    if ( M_debug_server )
    {
        //std::cerr << "Stop Debug Server" << std::endl;
        delete M_debug_server;
        M_debug_server = nullptr;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
QImage
MainWindow::renderImage() const
{
    if ( ! M_main_data.getCurrentViewData() )
    {
        return QImage();
    }

    // as large as the view, with the device pixel ratio of the screen
    const qreal dpr = M_field_canvas->devicePixelRatioF();
    const QSize pixels( static_cast< int >( std::lround( M_field_canvas->width() * dpr ) ),
                        static_cast< int >( std::lround( M_field_canvas->height() * dpr ) ) );
    return M_field_canvas->renderFrame( M_main_data.viewIndex(), pixels, dpr );
}

/*-------------------------------------------------------------------*/
/*!

 */
QString
MainWindow::defaultImageName() const
{
    // the game log's name, or the program's for the frames from a server and
    // in the anonymous mode (the name of a game log usually has the team names)
    const QString name = ( Options::instance().anonymousMode()
                           ? QString()
                           : M_game_log_name );
    const MonitorViewData::ConstPtr view = M_main_data.getCurrentViewData();
    return FrameImage::defaultName( name, view ? &view->time() : nullptr );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::saveImage()
{
    // the directory saved last, kept while soccerwindow2 is running
    static QString s_last_dir;

    // the frame shown now: the log may go on playing behind the file dialog
    const QImage image = renderImage();
    if ( image.isNull() )
    {
        this->statusBar()->showMessage( tr( "There is no frame to save." ), 5000 );
        return;
    }

    if ( s_last_dir.isEmpty() )
    {
        s_last_dir = ( M_last_gamelog_dir.isEmpty()
                       ? QDir::homePath()
                       : M_last_gamelog_dir );
    }

    const QString path = QFileDialog::getSaveFileName( this,
                                                       tr( "Save Image of This Frame" ),
                                                       QDir( s_last_dir ).filePath( defaultImageName() ),
                                                       tr( "PNG (*.png);;JPEG (*.jpg *.jpeg);;All files (*)" ) );
    if ( path.isEmpty() )
    {
        return;
    }
    s_last_dir = QFileInfo( path ).absolutePath();

    QString error;
    if ( FrameImage::write( image, path, &error ) )
    {
        this->statusBar()->showMessage( tr( "Saved the image to %1" ).arg( QDir::toNativeSeparators( path ) ),
                                        5000 );
    }
    else
    {
        QMessageBox::warning( this, tr( "Save Image of This Frame" ), error );
    }
}

/*-------------------------------------------------------------------*/
/*!
  The frames are exported offline (S3): while connected to a server, the
  action and the dialog's export are disabled; the frames kept after
  disconnecting can be exported.
 */
void
MainWindow::updateExportAction()
{
    const bool connected = ( M_monitor_client != nullptr );
    const bool enabled = ( ! connected
                           && ! M_main_data.viewHolder().monitorViewCont().empty() );
    M_export_act->setEnabled( enabled );
    M_mark_start_act->setEnabled( enabled );
    M_mark_end_act->setEnabled( enabled );
    M_clear_marks_act->setEnabled( enabled );
    if ( M_export_dialog )
    {
        M_export_dialog->setExportAllowed( ! connected );
    }
    updateRangeMarks();
}

/*-------------------------------------------------------------------*/
/*!

 */
LogPlayerSlider *
MainWindow::logPlayerSlider() const
{
    return ( M_log_player_tool_bar
             ? M_log_player_tool_bar->cycleSlider()
             : nullptr );
}

/*-------------------------------------------------------------------*/
/*!
  The bands of the ranges to export (the current one darker) and the
  ticks of the goals, on the slider. None while connected: the frames
  change, and nothing is exported (S3).
 */
void
MainWindow::updateRangeMarks()
{
    LogPlayerSlider * slider = logPlayerSlider();
    if ( ! slider )
    {
        return;
    }

    std::vector< LogPlayerSlider::Band > bands;
    std::vector< std::size_t > goals;
    const MonitorViewData::Cont & frames = M_main_data.viewHolder().monitorViewCont();
    if ( M_monitor_client == nullptr
         && ! frames.empty() )
    {
        // the whole log is not a band: only the ranges marked
        for ( int i = 0; i < M_export_ranges->size(); ++i )
        {
            const ExportRangeSpec & spec = M_export_ranges->ranges()[i];
            if ( spec.start.trimmed().isEmpty() && spec.end.trimmed().isEmpty() ) continue;
            const ExportRange r = ExportRangeList::resolve( spec, frames, nullptr );
            if ( r.isValid() )
            {
                bands.push_back( LogPlayerSlider::Band{ r.first, r.last, i == M_export_ranges->current() } );
            }
        }
        for ( const ExportGoal & goal : ExportRange::goals( frames, M_main_data.viewHolder().scoreChangeIndices() ) )
        {
            goals.push_back( goal.index );
        }
    }
    slider->setBands( bands );
    slider->setGoals( goals );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showExportDialog()
{
    if ( ! M_export_dialog )
    {
        M_export_dialog = new ExportDialog( M_main_data, *M_field_canvas, *M_export_ranges, this );
        M_export_dialog->setObjectName( "export_dialog" );
        // the frame shown stays while exporting
        connect( M_export_dialog, &ExportDialog::stopRequested,
                 M_log_player, &LogPlayer::stop );
        connect( M_export_dialog, &ExportDialog::exportFinished,
                 this, [this]( bool ok, const QString & message ) {
                     this->statusBar()->showMessage( ok ? tr( "Exported %1." ).arg( message ) : message, 10000 );
                 } );
        // the summary follows the log (its frames and the step)
        connect( this, &MainWindow::viewUpdated,
                 M_export_dialog, &ExportDialog::updateSummary );
    }
    M_export_dialog->setExportAllowed( M_monitor_client == nullptr );
    M_export_dialog->updateSummary();
    M_export_dialog->show();
    M_export_dialog->raise();
    M_export_dialog->activateWindow();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::about()
{
    QString msg( tr( PACKAGE_NAME ) );
    msg += tr( "-" );
    msg += tr( VERSION );
    msg += tr( "\n\n" );
    msg += tr( "soccerwindow2 is a viewer applicaton for\n"
               "the RoboCup Soccer Simulator.\n"
               "  http://github.com/rcsoccersim/\n"
               "\n"
               "soccerwindow2 Development Site:\n"
               "  http://github.com/helios-base/soccerwindow2/\n"
               "Author:\n"
               "  Hidehisa Akiyama" );

    QMessageBox::about( this,
                        tr( "About soccerwindow2" ),
                        msg );

    // from Qt 4.1 documents
    /*
      about() looks for a suitable icon in four locations:

      1. It prefers parent->icon() if that exists.
      2. If not, it tries the top-level widget containing parent.
      3. If that fails, it tries the active window.
      4. As a last resort it uses the Information icon.

      The about box has a single button labelled "OK".
    */
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::showShortcutKeys()
{
    ShortcutKeysDialog dialog( this->actions(), this );
    dialog.exec();
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::resizeCanvas( const QSize & size )
{
    if ( size.width() < this->minimumWidth()
         || size.height() < this->minimumHeight() )
    {
        std::cerr << "Too small canvas size ("
                  << size.width() << " "
                  << size.height() << ")"
                  << std::endl;
        return;
    }

    if ( centralWidget() )
    {
        if ( this->isMaximized()
             || this->isFullScreen() )
        {
            this->showNormal();
        }

        QRect rect = this->geometry();

        int width_diff = rect.width() - centralWidget()->width();
        int height_diff = rect.height() - centralWidget()->height();

        rect.setWidth( size.width() + width_diff );
        rect.setHeight( size.height() + height_diff );

        this->setGeometry( rect );

        //std::cerr << "centralWidget width = " << centralWidget()->width()
        //          << " height = " << centralWidget()->height()
        //          << std::endl;
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::receiveMonitorPacket()
{
    if ( M_log_player->isLiveMode() )
    {
        M_log_player->showLive();
    }
    else
    {
        //std::cerr << "receive monitor packet  no live" << std::endl;
        M_log_player_tool_bar->updateSlider();
    }


    if ( Options::instance().autoQuitMode() )
    {
        if ( M_main_data.viewHolder().lastPlayMode() == rcsc::PM_TimeOver )
        {
            static QDateTime s_game_end_time;

            if ( ! s_game_end_time.isValid() )
            {
                s_game_end_time = QDateTime::currentDateTime();
            }
            else
            {
                if ( s_game_end_time.secsTo( QDateTime::currentDateTime() )
                     >= Options::instance().waitSeconds() )
                {
                    std::cerr << "Elapsed " << Options::instance().waitSeconds()
                              << " seconds after the end of game.\n"
                              << "Exit..."
                              << std::endl;
                    qApp->quit();
                }
            }
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::updateHeatmapViews()
{
    const bool is_value_shown = M_mouse_point
        && std::any_of( std::begin( Options::HEATMAP_SOURCES ), std::end( Options::HEATMAP_SOURCES ),
                        []( const Options::HeatmapSource source )
                          {
                              const Options::HeatmapOptions & opt = Options::instance().getHeatmapOptions( source );
                              return opt.is_shown_ && ! opt.name_.empty();
                          } );
    if ( ! is_value_shown
         && ! M_heatmap_window )
    {
        return;
    }

    // the focus, the scale and the agent with which the field is going to be drawn
    M_main_data.updateViewState( M_field_canvas->width(), M_field_canvas->height() );

    if ( is_value_shown )
    {
        updatePositionLabel( *M_mouse_point );
    }
    if ( M_heatmap_window )
    {
        M_heatmap_window->updateState();
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::updatePositionLabel( const QPoint & point )
{
    M_mouse_point = point;

    if ( M_position_label
         && statusBar()
         && statusBar()->isVisible() )
    {
        double x = Options::instance().fieldX( point.x() );
        double y = Options::instance().fieldY( point.y() );

        char buf[128];
        snprintf( buf, 128, "(%.2f, %.2f)", x, y );

        // the values of the heatmaps of all the sources, and the point
        QStringList texts;
        for ( const Options::HeatmapSource source : Options::HEATMAP_SOURCES )
        {
            if ( const std::optional< MainData::CurrentHeatmap > heatmap = M_main_data.getCurrentHeatmap( source ) )
            {
                texts << HeatmapPainter::get_status_text( *heatmap, rcsc::Vector2D( x, y ) );
            }
        }
        texts << QString::fromLatin1( buf );
        texts.removeAll( QString() );
        M_position_label->setText( texts.join( QStringLiteral( "  " ) ) );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::dropBallThere()
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        MonitorViewData::ConstPtr view = M_main_data.viewHolder().lastMonitorView();
        if ( view )
        {
            std::cerr << "drop ball at current position "
                      << std::endl;
            M_monitor_client->sendDropBall( view->ball().x(),
                                            view->ball().y() );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::dropBall( const QPoint & point )
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        double x = Options::instance().fieldX( point.x() );
        double y = Options::instance().fieldY( point.y() );

        if ( Options::instance().reverseSide() )
        {
            x = -x;
            y = -y;
        }
        std::cerr << "drop ball to ("
                  << x << ", " << y << ")"
                  << std::endl;
        M_monitor_client->sendDropBall( x, y );
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::freeKickLeft( const QPoint & point )
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        double x = Options::instance().fieldX( point.x() );
        double y = Options::instance().fieldY( point.y() );

        if ( Options::instance().reverseSide() )
        {
            x = -x;
            y = -y;
            M_monitor_client->sendFreeKickRight( x, y );
        }
        else
        {
            //std::cerr << "free kick left at ("
            //          << x << ", " << y << ")"
            //          << std::endl;
            M_monitor_client->sendFreeKickLeft( x, y );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::freeKickRight( const QPoint & point )
{
    if ( M_monitor_client
         && M_monitor_client->isConnected() )
    {
        double x = Options::instance().fieldX( point.x() );
        double y = Options::instance().fieldY( point.y() );

        if ( Options::instance().reverseSide() )
        {
            x = -x;
            y = -y;
            M_monitor_client->sendFreeKickLeft( x, y );
        }
        else
        {
            //std::cerr << "free kick right at ("
            //          << x << ", " << y << ")"
            //          << std::endl;
            M_monitor_client->sendFreeKickRight( x, y );
        }
    }
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::moveObjects()
{
    if ( ! M_monitor_client
         || ! M_monitor_client->isConnected() )
    {
        return;
    }

    const TrainerData & data = M_main_data.getTrainerData();

    // ball
    if ( data.ballPos().isValid() )
    {
        if ( rcsc::ServerParam::i().coachMode()
             || rcsc::ServerParam::i().coachWithRefereeMode() )
        {
            if ( data.ballVel().isValid() )
            {
                M_monitor_client->sendTrainerMoveBall( data.ballPos().x,
                                                       data.ballPos().y,
                                                       data.ballVel().x,
                                                       data.ballVel().y );
            }
            else
            {
                M_monitor_client->sendTrainerMoveBall( data.ballPos().x,
                                                       data.ballPos().y );
            }

            M_monitor_client->sendChangeMode( data.playmode() );
        }
        else
        {
            if ( data.playmode() == rcsc::PM_FreeKick_Left )
            {
                M_monitor_client->sendFreeKickLeft( data.ballPos().x,
                                                    data.ballPos().y );
            }
            else if ( data.playmode() == rcsc::PM_FreeKick_Right )
            {
                M_monitor_client->sendFreeKickRight( data.ballPos().x,
                                                     data.ballPos().y );
            }
            else
            {
                M_monitor_client->sendDropBall( data.ballPos().x,
                                                data.ballPos().y );
            }
        }
    }

    // left
    for ( int unum = 1; unum <= 11; ++unum )
    {
        rcsc::Vector2D pos = data.playerMovePos( rcsc::LEFT, unum );
        rcsc::AngleDeg body = data.playerBody( rcsc::LEFT, unum );
        if ( pos.isValid() )
        {
            M_monitor_client->sendMove( rcsc::LEFT, unum,
                                        pos.x, pos.y,
                                        body.degree() );
        }
    }

    // right
    for ( int unum = 1; unum <= 11; ++unum )
    {
        rcsc::Vector2D pos = data.playerMovePos( rcsc::RIGHT, unum );
        rcsc::AngleDeg body = data.playerBody( rcsc::RIGHT, unum );
        if ( pos.isValid() )
        {
            M_monitor_client->sendMove( rcsc::RIGHT, unum,
                                        pos.x, pos.y,
                                        body.degree() );
        }
    }

}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::yellowCard()
{
    if ( ! M_monitor_client
         || ! M_monitor_client->isConnected() )
    {
        return;
    }

    int unum = Options::instance().selectedNumber();
    if ( unum == 0 )
    {
        return;
    }

    rcsc::SideID side = rcsc::LEFT;
    if ( unum < 0 )
    {
        unum = -unum;
        side = rcsc::RIGHT;
    }

    M_monitor_client->sendCard( side, unum, rcsc::YELLOW );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::redCard()
{
    if ( ! M_monitor_client
         || ! M_monitor_client->isConnected() )
    {
        return;
    }

    int unum = Options::instance().selectedNumber();
    if ( unum == 0 )
    {
        return;
    }

    rcsc::SideID side = rcsc::LEFT;
    if ( unum < 0 )
    {
        unum = -unum;
        side = rcsc::RIGHT;
    }

    M_monitor_client->sendCard( side, unum, rcsc::RED );
}

/*-------------------------------------------------------------------*/
/*!

 */
void
MainWindow::changePlayMode( int mode,
                            const QPoint & point )
{
    if ( ! M_monitor_client
         || ! M_monitor_client->isConnected() )
    {
        return;
    }

    if ( ! rcsc::ServerParam::i().coachMode()
         && ! rcsc::ServerParam::i().coachWithRefereeMode() )
    {
        QMessageBox::warning( this,
                              tr( "PlayMode Change" ),
                              tr( "Server is not running with coach mode." ) );
        return;
    }

    rcsc::PlayMode pmode = static_cast< rcsc::PlayMode >( mode );

    double x = Options::instance().fieldX( point.x() );
    double y = Options::instance().fieldY( point.y() );

    x = std::min( x, + rcsc::ServerParam::i().pitchHalfLength() );
    x = std::max( x, - rcsc::ServerParam::i().pitchHalfLength() );
    y = std::min( y, + rcsc::ServerParam::i().pitchHalfWidth() );
    y = std::max( y, - rcsc::ServerParam::i().pitchHalfWidth() );

    switch ( pmode ) {
    case rcsc::PM_BeforeKickOff:
        M_monitor_client->sendTrainerMoveBall( 0.0, 0.0, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_PlayOn:
        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_KickIn_Left:
    case rcsc::PM_KickIn_Right:
        y = ( y > 0.0
              ? + rcsc::ServerParam::i().pitchHalfWidth()
              : - rcsc::ServerParam::i().pitchHalfWidth() );

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_CornerKick_Left:
        x = + rcsc::ServerParam::i().pitchHalfLength()
            - rcsc::ServerParam::i().cornerKickMargin();
        y = ( y > 0.0
              ? ( + rcsc::ServerParam::i().pitchHalfWidth()
                  - rcsc::ServerParam::i().cornerKickMargin() )
              : ( - rcsc::ServerParam::i().pitchHalfWidth()
                  + rcsc::ServerParam::i().cornerKickMargin() ) );

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_CornerKick_Right:
        x = - rcsc::ServerParam::i().pitchHalfLength()
            + rcsc::ServerParam::i().cornerKickMargin();
        y = ( y > 0.0
              ? ( + rcsc::ServerParam::i().pitchHalfWidth()
                  - rcsc::ServerParam::i().cornerKickMargin() )
              : ( - rcsc::ServerParam::i().pitchHalfWidth()
                  + rcsc::ServerParam::i().cornerKickMargin() ) );

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_GoalKick_Left:
        x = - rcsc::ServerParam::i().pitchHalfLength()
            + rcsc::ServerParam::i().goalAreaLength();
        y = ( y > 0.0
              ? + rcsc::ServerParam::i().goalAreaHalfWidth()
              : - rcsc::ServerParam::i().goalAreaHalfWidth() );

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_GoalKick_Right:
        x = + rcsc::ServerParam::i().pitchHalfLength()
            - rcsc::ServerParam::i().goalAreaLength();
        y = ( y > 0.0
              ? + rcsc::ServerParam::i().goalAreaHalfWidth()
              : - rcsc::ServerParam::i().goalAreaHalfWidth() );

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_Foul_Charge_Left:
        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_Foul_Charge_Right:
        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_Foul_Push_Left:
        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_Foul_Push_Right:
        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_Back_Pass_Right:
        if ( x < ( + rcsc::ServerParam::i().pitchHalfLength()
                   - rcsc::ServerParam::i().penaltyAreaLength() ) )
        {
            x = + rcsc::ServerParam::i().pitchHalfLength()
                - rcsc::ServerParam::i().penaltyAreaLength();
        }

        if ( std::fabs( y ) > rcsc::ServerParam::i().penaltyAreaHalfWidth() )
        {
            y = ( y > 0.0
                  ? + rcsc::ServerParam::i().penaltyAreaHalfWidth()
                  : - rcsc::ServerParam::i().penaltyAreaHalfWidth() );
        }

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_IndFreeKick_Left:
        if ( x >= ( + rcsc::ServerParam::i().pitchHalfLength()
                    - rcsc::ServerParam::i().goalAreaLength() )
             && std::fabs( y ) <= rcsc::ServerParam::i().goalAreaHalfWidth() )
        {
            x = + rcsc::ServerParam::i().pitchHalfLength()
                - rcsc::ServerParam::i().goalAreaLength();
        }

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_Back_Pass_Left:
        if ( x > ( - rcsc::ServerParam::i().pitchHalfLength()
                   + rcsc::ServerParam::i().penaltyAreaLength() ) )
        {
            x = - rcsc::ServerParam::i().pitchHalfLength()
                + rcsc::ServerParam::i().penaltyAreaLength();
        }

        if ( std::fabs( y ) > rcsc::ServerParam::i().penaltyAreaHalfWidth() )
        {
            y = ( y > 0.0
                  ? + rcsc::ServerParam::i().penaltyAreaHalfWidth()
                  : - rcsc::ServerParam::i().penaltyAreaHalfWidth() );
        }

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    case rcsc::PM_IndFreeKick_Right:
        if ( x <= ( - rcsc::ServerParam::i().pitchHalfLength()
                    + rcsc::ServerParam::i().goalAreaLength() )
             && std::fabs( y ) <= rcsc::ServerParam::i().goalAreaHalfWidth() )
        {
            x = - rcsc::ServerParam::i().pitchHalfLength()
                + rcsc::ServerParam::i().goalAreaLength();
        }

        M_monitor_client->sendTrainerMoveBall( x, y, 0.0, 0.0 );
        M_monitor_client->sendChangeMode( pmode );
        break;
    default:
        QMessageBox::warning( this,
                              tr( "PlayMode Change" ),
                              tr( "Unsupported playmode " ) );
        break;
    }
}
