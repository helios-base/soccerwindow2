// -*-c++-*-

/*!
  \file formation_editor_window.cpp
  \brief formation editor window class Source File.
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

#include "formation_editor_window.h"
#include "ui_icon.h"

#include "options.h"
#include "main_data.h"
#include "formation_edit_data.h"
#include "formation_data_view.h"
#include "formation_memo_dialog.h"
#include "formation_revision_view.h"

#include <rcsc/formation/formation_dt.h>

#include <array>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

// using namespace rcsc;

const QString FormationEditorWindow::ROLE_CENTER( "C" );
const QString FormationEditorWindow::ROLE_LEFT( "L" );
const QString FormationEditorWindow::ROLE_RIGHT( "R" );

/*-------------------------------------------------------------------*/
FormationEditorWindow::FormationEditorWindow( MainData & main_data,
                                              QWidget * parent )
    : QMainWindow( parent ),
      M_main_data( main_data )
{
    this->setWindowIcon( UIIcon::appIcon( "fedit2" ) );
    this->setWindowTitle( tr( "Formation Editor" ) );
    this->setMinimumWidth( 600 );

    this->setWindowFlags( this->windowFlags() | Qt::Dialog );

    M_tool_bar = new QToolBar( tr( "Edit tools" ), this );
    this->addToolBar( Qt::TopToolBarArea, M_tool_bar );

    createWidgets();
    createActions();
    createMenus();

    addToolBarActions();
    this->statusBar()->showMessage( tr( "Ready" ) );

    // this->setGeometry( parent->x() + ( parent->width() - this->width() ) / 2,
    //                    parent->y() + ( parent->height() - this->height() ) / 2,
    //                    this->width(),
    //                    this->height() );
    readSettings();
}

/*-------------------------------------------------------------------*/
FormationEditorWindow::~FormationEditorWindow()
{
    // std::cerr << "delete FormationEditorWindow" << std::endl;
    saveSettings();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::readSettings()
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2",
                        QSettings::IniFormat );
    settings.beginGroup( "FormationEditor" );

    M_toggle_ball_sync_move_act->setChecked( settings.value( "ball_sync_move", Options::instance().feditBallSyncMove() ).toBool() );
    M_toggle_player_auto_move_act->setChecked( settings.value( "player_auto_move", Options::instance().feditPlayerAutoMove() ).toBool() );
    M_toggle_data_auto_select_act->setChecked( settings.value( "data_auto_select", Options::instance().feditDataAutoSelect() ).toBool() );
    M_toggle_pair_mode_act->setChecked( settings.value( "pair_mode", Options::instance().feditPairMode() ).toBool() );
    M_toggle_snap_mode_act->setChecked( settings.value( "snap_mode", Options::instance().feditSnapMode() ).toBool() );

    M_grid_size_spin_box->setValue( settings.value( "grid_size", 0.5 ).toDouble() );

    M_last_filepath = settings.value( "last_filepath", "" ).toString();

    // the revision history dock (S14)
    M_revision_dock->setVisible( settings.value( "show_revision_history", false ).toBool() );

    settings.endGroup();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::saveSettings()
{
    QSettings settings( QDir::homePath() + "/.soccerwindow2",
                        QSettings::IniFormat );

    settings.beginGroup( "FormationEditor" );

    settings.setValue( "ball_sync_move", M_toggle_ball_sync_move_act->isChecked() );
    settings.setValue( "player_auto_move", M_toggle_player_auto_move_act->isChecked() );
    settings.setValue( "data_auto_select", M_toggle_data_auto_select_act->isChecked() );
    settings.setValue( "pair_mode", M_toggle_pair_mode_act->isChecked() );
    settings.setValue( "snap_mode", M_toggle_snap_mode_act->isChecked() );

    settings.setValue( "grid_size", M_grid_size_spin_box->value() );

    settings.setValue( "last_filepath", M_last_filepath );

    // not isVisible(): the window may be hidden already
    settings.setValue( "show_revision_history", ! M_revision_dock->isHidden() );

    settings.endGroup();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createActions()
{
    createActionsFile();
    createActionsEdit();
    createActionsView();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createActionsFile()
{
    //
    M_new_file_act = new QAction( UIIcon::fromName( "new" ),
                                  tr( "New formation" ),
                                  this );
    M_new_file_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_N ) );
    M_new_file_act->setToolTip( tr( "Create a new formation." ) );
    M_new_file_act->setStatusTip( tr( "Create new formation data. (" )
                                  + M_new_file_act->shortcut().toString()
                                  + tr( ")" ) );
    connect( M_new_file_act, SIGNAL( triggered() ), this, SLOT( newFile() ) );
    //
    M_clear_act = new QAction( tr( "Clear All" ),
                               this );
    M_clear_act->setToolTip( tr( "Clear all formation model and data." ) );
    M_clear_act->setStatusTip( tr( "Clear all formation model and data." ) );
    connect( M_clear_act, SIGNAL( triggered() ), this, SLOT( clearAll() ) );
    //
    M_open_conf_act = new QAction( UIIcon::fromName( "open" ),
                                   tr( "Open formation" ),
                                   this );
    M_open_conf_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_O ) );
    M_open_conf_act->setStatusTip( tr( "Open the formation file." ) );
    connect( M_open_conf_act, SIGNAL( triggered() ), this, SLOT( openConf() ) );
    //
    M_open_background_conf_act = new QAction( UIIcon::fromName( "open" ),
                                              tr( "Open background formation" ),
                                              this );
    M_open_background_conf_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::ShiftModifier | Qt::Key_O ) );
    M_open_background_conf_act->setStatusTip( tr( "Open background formation file." ) );

    connect( M_open_background_conf_act, SIGNAL( triggered() ), this, SLOT( openBackgroundConf() ) );
    //
    M_close_background_conf_act = new QAction( tr( "Close background formation" ), this );
    M_close_background_conf_act->setObjectName( QStringLiteral( "formation_editor_close_background" ) );
    M_close_background_conf_act->setStatusTip( tr( "Remove the background formation." ) );
    M_close_background_conf_act->setEnabled( false );
    connect( M_close_background_conf_act, SIGNAL( triggered() ), this, SLOT( closeBackgroundConf() ) );
    //
    M_open_data_act = new QAction( UIIcon::fromName( "open" ),
                                   tr( "Open training data" ),
                                   this );
    M_open_data_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::AltModifier | Qt::Key_O ) );
    M_open_data_act->setToolTip( tr( "Open the training data file." ) );
    M_open_data_act->setStatusTip( tr( "Open the training data file." ) );
    connect( M_open_data_act, SIGNAL( triggered() ), this, SLOT( openData() ) );
    //
    M_save_act = new QAction( UIIcon::fromName( "save" ),
                              tr( "Save formation" ),
                              this );
    M_save_act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_S ) );
    M_save_act->setToolTip( tr( "Save the current model." ) );
    M_save_act->setStatusTip( tr( "Save the current model." ) );
    M_save_act->setObjectName( "formation_editor_save" );
    connect( M_save_act, SIGNAL( triggered() ), this, SLOT( saveConf() ) );
    //
    M_save_as_act = new QAction( tr( "Save formation as..." ),
                                 this );
    M_save_as_act->setStatusTip( tr( "Save the current model to a new file." ) );
    M_save_as_act->setObjectName( "formation_editor_save_as" );
    connect( M_save_as_act, SIGNAL( triggered() ), this, SLOT( saveConfAs() ) );
    //
    M_save_data_as_act = new QAction( tr( "Save training data as..." ),
                                      this );
    M_save_data_as_act->setStatusTip( tr( "Save the training data to a new file." ) );
    connect( M_save_data_as_act, SIGNAL( triggered() ), this, SLOT( saveDataAs() ) );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createActionsEdit()
{
    // undo and redo (docs/plan/2026-11-28-01_formation-editor-undo.md S10).
    // The text has the name of the operation (updateUndoActions()).
    // The keys work also in the main window, where the field is operated,
    // while this window is shown (S15). A line edit or a spin box with the
    // focus takes them for its own undo.
    M_undo_act = new QAction( tr( "Undo" ), this );
    M_undo_act->setObjectName( "formation_editor_undo" );
    M_undo_act->setShortcuts( QKeySequence::Undo );
    M_undo_act->setShortcutContext( Qt::ApplicationShortcut );
    M_undo_act->setStatusTip( tr( "Undo the last edit." ) );
    M_undo_act->setEnabled( false );
    connect( M_undo_act, SIGNAL( triggered() ), this, SLOT( undo() ) );
    this->addAction( M_undo_act );
    //
    M_redo_act = new QAction( tr( "Redo" ), this );
    M_redo_act->setObjectName( "formation_editor_redo" );
    M_redo_act->setShortcuts( QKeySequence::Redo );
    M_redo_act->setShortcutContext( Qt::ApplicationShortcut );
    M_redo_act->setStatusTip( tr( "Redo the last undone edit." ) );
    M_redo_act->setEnabled( false );
    connect( M_redo_act, SIGNAL( triggered() ), this, SLOT( redo() ) );
    this->addAction( M_redo_act );

    //
    M_toggle_ball_sync_move_act = new QAction( UIIcon::fromName( "sync_ball" ),
                                               tr( "Ball Sync Move" ),
                                               this );
    M_toggle_ball_sync_move_act->setToolTip( tr( "Toggle ball auto move." ) );
    M_toggle_ball_sync_move_act->setStatusTip( tr( "Toggle ball auto move mode, synchronized with the field." ) );
    connect( M_toggle_ball_sync_move_act, &QAction::toggled,
             []( bool onoff )
               {
                   Options::instance().setFeditBallSyncMove( onoff );
               } );
    M_toggle_ball_sync_move_act->setCheckable( true );
    M_toggle_ball_sync_move_act->setChecked( Options::instance().feditBallSyncMove() );
    this->addAction( M_toggle_ball_sync_move_act );
    //
    M_toggle_player_auto_move_act = new QAction( UIIcon::fromName( "chase" ),
                                                 tr( "Player Auto Move" ),
                                                 this );
    M_toggle_player_auto_move_act->setToolTip( tr( "Toggle player auto move mode." ) );
    M_toggle_player_auto_move_act->setStatusTip( tr( "Toggle player auto move mode." ) );
    // connect( M_toggle_player_auto_move_act, SIGNAL( toggled( bool ) ),
    //          this, SLOT( setPlayerAutoMove( bool ) ) );
    connect( M_toggle_player_auto_move_act, &QAction::toggled,
             []( bool onoff )
               {
                   Options::instance().setFeditPlayerAutoMove( onoff );
               } );
    M_toggle_player_auto_move_act->setCheckable( true );
    M_toggle_player_auto_move_act->setChecked( Options::instance().feditPlayerAutoMove() );
    this->addAction( M_toggle_player_auto_move_act );

    //
    M_toggle_data_auto_select_act = new QAction(  UIIcon::fromName( "data_auto_select" ),
                                                  tr( "Data Auto Select" ),
                                                 this );
    M_toggle_data_auto_select_act->setToolTip( tr( "Toggle auto data selection." ) );
    M_toggle_data_auto_select_act->setStatusTip( tr( "Toggle auto data selection." ) );
    // connect( M_toggle_data_auto_select_act, SIGNAL( toggled( bool ) ),
    //          this, SLOT( setDataAutoSelect( bool ) ) );
    connect( M_toggle_data_auto_select_act, &QAction::toggled,
             []( bool onoff )
               {
                   Options::instance().setFeditDataAutoSelect( onoff );
               } );
    M_toggle_data_auto_select_act->setCheckable( true );
    M_toggle_data_auto_select_act->setChecked( Options::instance().feditDataAutoSelect() );
    this->addAction( M_toggle_data_auto_select_act );

    //
    M_toggle_pair_mode_act = new QAction( UIIcon::fromName( "symmetry" ),
                                          tr( "Pair Mode" ),
                                          this );
    M_toggle_pair_mode_act->setToolTip( tr( "Toggle pair mode." ) );
    M_toggle_pair_mode_act->setStatusTip( tr( "Toggle pair mode." ) );
    // connect( M_toggle_pair_mode_act, SIGNAL( toggled( bool ) ),
    //          this, SLOT( setPairMode( bool ) ) );
    connect( M_toggle_pair_mode_act, &QAction::toggled,
             []( bool onoff )
               {
                   Options::instance().setFeditPairMode( onoff );
               } );
    M_toggle_pair_mode_act->setCheckable( true );
    M_toggle_pair_mode_act->setChecked( Options::instance().feditPairMode() );
    this->addAction( M_toggle_pair_mode_act );
    //
    M_toggle_snap_mode_act = new QAction( tr( "Snap" ),
                                          this );
    M_toggle_snap_mode_act->setToolTip( tr( "Toggle snap mode." ) );
    M_toggle_snap_mode_act->setStatusTip( tr( "Toggle snap mode." ) );
    connect( M_toggle_snap_mode_act, &QAction::toggled,
             []( bool onoff )
               {
                   Options::instance().setFeditSnapMode( onoff );
               } );
    M_toggle_snap_mode_act->setCheckable( true );
    M_toggle_snap_mode_act->setChecked( Options::instance().feditSnapMode() );
    this->addAction( M_toggle_snap_mode_act );

    //
    M_add_data_act = new QAction( UIIcon::fromName( "record" ),
                                  tr( "Add Data" ),
                                  this );
    M_add_data_act->setObjectName( "formation_editor_add_data" );
    M_add_data_act->setToolTip( tr( "Add a new data." ) );
    M_add_data_act->setStatusTip( tr( "Add the current field state as a new data." ) );
    connect( M_add_data_act, SIGNAL( triggered() ), this, SLOT( addData() ) );
    this->addAction( M_add_data_act );

    //
    M_insert_data_act = new QAction( UIIcon::fromName( "insert" ),
                                     tr( "Insert Data" ),
                                     this );
    M_insert_data_act->setToolTip( tr( "Insert a new data." ) );
    M_insert_data_act->setStatusTip( tr( "Insert the field state as a new data before the current index data." ) );
    connect( M_insert_data_act, SIGNAL( triggered() ), this, SLOT( insertData() ) );
    this->addAction( M_insert_data_act );

    //
    M_replace_data_act = new QAction( UIIcon::fromName( "replace" ),
                                      tr( "Replace Data" ),
                                      this );
    M_replace_data_act->setToolTip( tr( "Replace the current index data." ) );
    M_replace_data_act->setStatusTip( tr( "Replace the current index data by the field state." ) );
    connect( M_replace_data_act, SIGNAL( triggered() ), this, SLOT( replaceCurrentData() ) );
    this->addAction( M_replace_data_act );

    //
    M_delete_data_act = new QAction( UIIcon::fromName( "delete" ),
                                     tr( "Delete Data" ),
                                     this );
    M_delete_data_act->setObjectName( "formation_editor_delete_data" );
    //M_delete_data_act->setShortcut( Qt::Key_Delete );
    M_delete_data_act->setToolTip( tr( "Delete the current index data." ) );
    M_delete_data_act->setStatusTip( tr( "Delete the current index data." ) );
    connect( M_delete_data_act, SIGNAL( triggered() ), this, SLOT( deleteCurrentData() ) );
    this->addAction( M_delete_data_act );

    //
    M_reverse_y_act = new QAction( UIIcon::fromName( "reverse" ),
                                   tr( "ReverseY" ),
                                   this );
    M_reverse_y_act->setObjectName( "formation_editor_reverse_y" );
    M_reverse_y_act->setToolTip( tr( "Reverse Y positions." ) );
    M_reverse_y_act->setStatusTip( tr( "Reverse Y positions." ) );
    connect( M_reverse_y_act, SIGNAL( triggered() ), this, SLOT( reverseY() ) );
    this->addAction( M_reverse_y_act );

    //
    M_fit_model_act = new QAction( UIIcon::fromName( "train" ),
                                   tr( "Fit Model" ),
                                   this );
    M_fit_model_act->setToolTip( tr( "Fit a formation model." ) );
    M_fit_model_act->setStatusTip( tr( "Fit a formation model to the current training data." ) );
    connect( M_fit_model_act, SIGNAL( triggered() ), this, SLOT( fitModel() ) );
    this->addAction( M_fit_model_act );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createActionsView()
{
    //
    M_show_tool_bar_act = new QAction( tr( "Tool Bar" ), this );
    M_show_tool_bar_act->setStatusTip( tr( "Show/Hide tool bar." ) );
    M_show_tool_bar_act->setCheckable( true );
    M_show_tool_bar_act->setChecked( true );
    connect( M_show_tool_bar_act, SIGNAL( toggled( bool ) ),
             M_tool_bar, SLOT( setVisible( bool ) ) );
    this->addAction( M_show_tool_bar_act );
    //
    M_show_revision_history_act = M_revision_dock->toggleViewAction();
    M_show_revision_history_act->setObjectName( QStringLiteral( "formation_editor_show_revision_history" ) );
    M_show_revision_history_act->setStatusTip( tr( "Show/Hide the revision history of the formation file." ) );
    //
    // M_show_data_list_act = new QAction( tr( "Data List" ), this );
    // M_show_data_list_act->setStatusTip( tr( "Show/Hide data list." ) );
    // M_show_data_list_act->setCheckable( true );
    // M_show_data_list_act->setChecked( false );
    // connect( M_show_data_list_act, SIGNAL( toggled( bool ) ),
    //          M_data_list_dialog, SLOT( setVisible( bool ) ) );
    // this->addAction( M_show_data_list_act );

    //
    M_show_background_data_act = new QAction( tr( "Background Data" ),
                                              this );
    M_show_background_data_act->setStatusTip( tr( "Show/Hide background data." ) );
    connect( M_show_background_data_act, SIGNAL( toggled( bool ) ),
             this, SLOT( showBackgroundData( bool ) ) );
    M_show_background_data_act->setCheckable( true );
    M_show_background_data_act->setChecked( true );
    this->addAction( M_show_background_data_act );

    //
    M_show_index_act = new QAction( tr( "Show Index" ),
                                    this );
    M_show_index_act->setStatusTip( tr( "Toggle index painting." ) );
    connect( M_show_index_act, SIGNAL( toggled( bool ) ),
             this, SLOT( showIndex( bool ) ) );
    M_show_index_act->setCheckable( true );
    M_show_index_act->setChecked( true );
    this->addAction( M_show_index_act );

    //
    M_show_free_kick_circle_act = new QAction( tr( "Show Free Kick Circle" ),
                                                      this );
    M_show_free_kick_circle_act->setStatusTip( tr( "Show/Hide free kick circle." ) );
    connect( M_show_free_kick_circle_act, SIGNAL( toggled( bool ) ),
             this, SLOT( showFreeKickCircle( bool ) ) );
    M_show_free_kick_circle_act->setCheckable( true );
    M_show_free_kick_circle_act->setChecked( false );
    this->addAction( M_show_free_kick_circle_act );

    //
    //QAction * M_show_triangulation_act;
    M_show_triangulation_act = new QAction( tr( "Show Triangulation" ),
                                                   this );
    M_show_triangulation_act->setStatusTip( tr( "Show/Hide triangulation." ) );
    connect( M_show_triangulation_act, SIGNAL( toggled( bool ) ),
             this, SLOT( showTriangulation( bool ) ) );
    M_show_triangulation_act->setCheckable( true );
    M_show_triangulation_act->setChecked( true );
    this->addAction( M_show_triangulation_act );

    //
    M_show_circumcircle_act = new QAction( tr( "Show Circumcircle" ),
                                                  this );
    M_show_circumcircle_act->setStatusTip( tr( "Show/Hide circumcircles." ) );
    connect( M_show_circumcircle_act, SIGNAL( toggled( bool ) ),
             this, SLOT( showCircumcircle( bool ) ) );
    M_show_circumcircle_act->setCheckable( true );
    M_show_circumcircle_act->setChecked( false );
    this->addAction( M_show_circumcircle_act );

    //
    M_show_shoot_lines_act = new QAction( tr( "Show Shoot Lines" ), this );
    M_show_shoot_lines_act->setStatusTip( tr( "Show/Hide shoot lines." ) );
    connect( M_show_shoot_lines_act, SIGNAL( toggled( bool ) ),
             this, SLOT( showShootLines( bool ) ) );
    M_show_shoot_lines_act->setCheckable( true );
    M_show_shoot_lines_act->setChecked( false );
    this->addAction( M_show_shoot_lines_act );

    //
    M_show_goalie_movable_area_act = new QAction( tr( "Show Goalie Movable Area" ), this );
    M_show_goalie_movable_area_act->setStatusTip( tr( "Show/Hide goalie reachable area." ) );
    connect( M_show_goalie_movable_area_act, SIGNAL( toggled( bool ) ),
             this, SLOT( showGoalieMovableArea( bool ) ) );
    M_show_goalie_movable_area_act->setCheckable( true );
    M_show_goalie_movable_area_act->setChecked( false );
    this->addAction( M_show_goalie_movable_area_act );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createMenus()
{
    createMenuFile();
    createMenuEdit();
    createMenuView();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createMenuFile()
{
    QMenu * menu = menuBar()->addMenu( tr( "&File" ) );

    menu->addAction( M_new_file_act );
    menu->addAction( M_clear_act );

    menu->addSeparator();

    menu->addAction( M_open_conf_act );
    menu->addAction( M_open_data_act );
    menu->addAction( M_open_background_conf_act );
    menu->addAction( M_close_background_conf_act );

    menu->addSeparator();

    menu->addAction( M_save_act );
    menu->addAction( M_save_as_act );

    menu->addSeparator();

    menu->addAction( M_save_data_as_act );

    menu->addSeparator();

    {
        QAction * act = menu->addAction( tr( "Close" ) );
        act->setShortcut( QKeySequence( Qt::ControlModifier | Qt::Key_W ) );
        connect( act, SIGNAL( triggered() ), this, SLOT( close() ) );
    }

}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createMenuEdit()
{
    QMenu * menu = menuBar()->addMenu( tr( "&Edit" ) );

    // connect( menu, SIGNAL( aboutToShow() ),
    //          this, SLOT( editMenuAboutToShow() ) );

    menu->addAction( M_undo_act );
    menu->addAction( M_redo_act );

    menu->addSeparator();

    menu->addAction( M_toggle_ball_sync_move_act );
    menu->addAction( M_toggle_player_auto_move_act );
    menu->addAction( M_toggle_data_auto_select_act );
    menu->addSeparator();

    menu->addAction( M_toggle_pair_mode_act );
    menu->addAction( M_toggle_snap_mode_act );
    menu->addAction( M_reverse_y_act );
    menu->addSeparator();

    {
        //QMenu * submenu = menu->addMenu( tr( "Data" ) );
        menu->addAction( M_add_data_act );
        menu->addAction( M_insert_data_act );
        menu->addAction( M_replace_data_act );
        menu->addAction( M_delete_data_act );
        menu->addAction( M_fit_model_act );
        //menu->addMenu( submenu );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createMenuView()
{
    QMenu * menu = menuBar()->addMenu( tr( "&View" ) );

    menu->addAction( M_show_tool_bar_act );
    menu->addAction( M_show_revision_history_act );
    menu->addSeparator();

    menu->addAction( M_show_index_act );
    menu->addAction( M_show_background_data_act );
    menu->addAction( M_show_triangulation_act );
    menu->addAction( M_show_circumcircle_act );
    menu->addAction( M_show_free_kick_circle_act );
    menu->addAction( M_show_shoot_lines_act );
    menu->addAction( M_show_goalie_movable_area_act );

    //menu->addSeparator();

    //menu->addAction( M_show_data_list_act );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::createWidgets()
{
    QFrame * top_frame = new QFrame( this );
    this->setCentralWidget( top_frame );

    QHBoxLayout * top_box = new QHBoxLayout();
    top_box->setContentsMargins( 2, 2, 2, 2 );
    top_box->setSpacing( 2 );
    //top_box->setSizeConstraint( QLayout::SetFixedSize );

    top_frame->setLayout( top_box );

    top_box->addWidget( createInputPanel(), 0, Qt::AlignTop );

    top_box->addWidget( createTreeView(), 1 );

    M_input_panel->setEnabled( false );
    M_tree_view->setEnabled( false );

    // the revision history on the right, hidden at first (S14, D15)
    M_revision_view = new FormationRevisionView();
    connect( M_revision_view, SIGNAL( revisionsRemoved( const QStringList & ) ),
             this, SLOT( handleRevisionsRemoved( const QStringList & ) ) );
    connect( M_revision_view, SIGNAL( compareRequested( const QString & ) ),
             this, SLOT( compareRevision( const QString & ) ) );
    connect( M_revision_view, SIGNAL( restoreRequested( const QString & ) ),
             this, SLOT( restoreRevision( const QString & ) ) );
    connect( M_revision_view, SIGNAL( backupsImported() ),
             this, SLOT( handleBackupsImported() ) );

    M_revision_dock = new QDockWidget( tr( "Revision History" ), this );
    M_revision_dock->setObjectName( QStringLiteral( "formation_revision_dock" ) );
    M_revision_dock->setWidget( M_revision_view );
    this->addDockWidget( Qt::RightDockWidgetArea, M_revision_dock );
    M_revision_dock->hide();

    // the background formation and the revision compared, at the right of
    // the status bar (D18, D20)
    M_background_label = new QLabel();
    M_background_label->setObjectName( QStringLiteral( "formation_editor_background" ) );
    M_background_label->setTextFormat( Qt::PlainText );
    M_background_label->hide();
    this->statusBar()->addPermanentWidget( M_background_label );

    M_compared_label = new QLabel();
    M_compared_label->setObjectName( QStringLiteral( "formation_editor_compared" ) );
    M_compared_label->setTextFormat( Qt::PlainText );
    M_compared_label->hide();
    this->statusBar()->addPermanentWidget( M_compared_label );
}

/*-------------------------------------------------------------------*/
QWidget *
FormationEditorWindow::createInputPanel()
{
    M_input_panel = new QFrame();

    QVBoxLayout * top_vbox = new QVBoxLayout();
    top_vbox->setContentsMargins( 2, 2, 2, 2 );
    top_vbox->setSpacing( 2 );
    top_vbox->setSizeConstraint( QLayout::SetFixedSize );

    M_input_panel->setLayout( top_vbox );

    // method name
    {
        QHBoxLayout * layout = new QHBoxLayout();
        top_vbox->addLayout( layout );

        //layout->addStretch( 1 );
        {
            QLabel * label = new QLabel( tr( "Method Name " ) );
            label->setAlignment( Qt::AlignCenter );
            layout->addWidget( label, 1, Qt::AlignLeft | Qt::AlignVCenter );
        }
        //layout->addSpacing( 4 );
        {
            M_method_name = new QLineEdit( tr( "---" ) );
            M_method_name->setMinimumWidth( this->fontMetrics().horizontalAdvance( "DelaunayTriangulationXXXX" ) + 4 );
            M_method_name->setReadOnly( true ); // no editable
            M_method_name->setEnabled( false ); // no editable
            layout->addWidget( M_method_name, 1, Qt::AlignCenter );
        }
        layout->addStretch( 1 );
    }

    // ball
    {
        QHBoxLayout * layout = new QHBoxLayout();
        top_vbox->addLayout( layout );

        //layout->addStretch( 1 );
        {
            QLabel * label = new QLabel( tr( "Ball" ) );
            label->setMaximumSize( 40, this->fontMetrics().height() + 12 );
            layout->addWidget( label, 0, Qt::AlignCenter );
        }
        //layout->addStretch( 1 );
        {
            QLabel * label = new QLabel( tr( " X:" ) );
            label->setMaximumSize( 24, this->fontMetrics().height() + 12 );
            layout->addWidget( label, 0, Qt::AlignLeft | Qt::AlignVCenter );
        }
        {
            M_ball_x = new QLineEdit( tr( "0" ) );
            M_ball_x->setMinimumSize( 48, 24 );
            M_ball_x->setMaximumSize( 64, 24 );
            M_ball_x->setValidator( new QDoubleValidator( -57.5, 57.5, 2, M_ball_x ) );
            connect( M_ball_x, SIGNAL( editingFinished() ),
                     this, SLOT( validateBallCoordinate() ) );
            layout->addWidget( M_ball_x, 0, Qt::AlignLeft | Qt::AlignVCenter );
        }
        //layout->addStretch( 1 );
        {
            QLabel * label = new QLabel( tr( " Y:" ) );
            label->setMaximumSize( 24, this->fontMetrics().height() + 12 );
            layout->addWidget( label, 0, Qt::AlignLeft | Qt::AlignVCenter );
        }
        {
            M_ball_y = new QLineEdit( tr( "0" ) );
            M_ball_y->setMinimumSize( 48, 24 );
            M_ball_y->setMaximumSize( 64, 24 );
            M_ball_y->setValidator( new QDoubleValidator( -39.0, 39.0, 2, M_ball_y ) );
            connect( M_ball_y, SIGNAL( editingFinished() ),
                     this, SLOT( validateBallCoordinate() ) );
            layout->addWidget( M_ball_y, 0, Qt::AlignLeft | Qt::AlignVCenter );
        }
        layout->addStretch( 1 );
    }

    {
        const int unum_width = this->fontMetrics().horizontalAdvance( tr( "Unum" ) ) + 4;
        const int pair_width = this->fontMetrics().horizontalAdvance( tr( "0000" ) ) + 4;
        const int role_width = this->fontMetrics().horizontalAdvance( tr( "CenterForwardXXXX" ) ) + 4;
        const int coord_width = this->fontMetrics().horizontalAdvance( tr( "-00.0000" ) ) + 4;
        // const int marker_width = this->fontMetrics().horizontalAdvance( tr( "SPM" ) ) + 4;
        // const int smarker_width = this->fontMetrics().horizontalAdvance( tr( "SPM" ) ) + 4;
        QGridLayout * layout = new QGridLayout();
        top_vbox->addLayout( layout );

        layout->setContentsMargins( 1, 1, 1, 1 );
        layout->setSpacing( 0 );
        layout->setColumnMinimumWidth( 0, unum_width );
        layout->setColumnMinimumWidth( 1, pair_width );
        // layout->setColumnMinimumWidth( 5, marker_width );
        // layout->setColumnMinimumWidth( 6, smarker_width );

        // header
        int row = 0;
        int col = 0;
        layout->addWidget( new QLabel( tr( "Unum" ) ), 0, col, Qt::AlignCenter ); ++col;
        {
            QLabel * l = new QLabel( tr( "Pair" ) );
            l->setToolTip( tr( "Paired Number" ) );
            layout->addWidget( l, 0, col, Qt::AlignCenter ); ++col;
        }
        layout->addWidget( new QLabel( tr( "Type" ) ), 0, col, Qt::AlignCenter ); ++col;
        layout->addWidget( new QLabel( tr( "Side" ) ), 0, col, Qt::AlignCenter ); ++col;
        layout->addWidget( new QLabel( tr( "Role Name" ) ), 0, col, Qt::AlignCenter ); ++col;
        layout->addWidget( new QLabel( tr( "X" ) ), 0, col, Qt::AlignCenter ); ++col;
        layout->addWidget( new QLabel( tr( "Y" ) ), 0, col, Qt::AlignCenter ); ++col;

        row = 1;
        for ( int i = 0; i < 11; ++i, ++row )
        {
            col = 0;
            QLabel * label = new QLabel( tr( "%1" ).arg( i + 1 ) );
            label->setAlignment( Qt::AlignCenter );
            label->setMinimumSize( unum_width, 24 );
            label->setMaximumSize( unum_width + 8, 24 );
            layout->addWidget( label, row, col, Qt::AlignCenter );
            ++col;

            M_paired_number[i] = new QLineEdit( tr( "0" ) );
            M_paired_number[i]->setMinimumSize( pair_width, 24 );
            M_paired_number[i]->setMaximumSize( pair_width, 24 );
            M_paired_number[i]->setValidator( new QIntValidator( -1, 11, M_paired_number[i] ) );
            layout->addWidget( M_paired_number[i], row, col, Qt::AlignCenter );
            ++col;

            M_role_type[i] = new QComboBox();
            M_role_type[i]->addItem( tr( "G" ) );
            M_role_type[i]->addItem( tr( "DF" ) );
            M_role_type[i]->addItem( tr( "MF" ) );
            M_role_type[i]->addItem( tr( "FW" ) );
            layout->addWidget( M_role_type[i], row, col, Qt::AlignCenter );
            ++col;

            M_role_side[i] = new QComboBox();
            M_role_side[i]->addItem( ROLE_CENTER );
            M_role_side[i]->addItem( ROLE_LEFT );
            M_role_side[i]->addItem( ROLE_RIGHT );
            layout->addWidget( M_role_side[i], row, col, Qt::AlignCenter );
            ++col;

            M_role_name[i] = new QLineEdit( tr( "Role" ) );
            M_role_name[i]->setMaximumSize( role_width, 24 );
            layout->addWidget( M_role_name[i], row, col, Qt::AlignCenter );
            ++col;

            M_player_x[i] = new QLineEdit( tr( "0.0" ) );
            M_player_x[i]->setMaximumSize( coord_width, 24 );
            M_player_x[i]->setValidator( new QDoubleValidator( -57.5, 57.5, 2, M_player_x[i] ) );
            layout->addWidget( M_player_x[i], row, col, Qt::AlignCenter );
            ++col;

            M_player_y[i] = new QLineEdit( tr( "0.0" ) );
            M_player_y[i]->setMaximumSize( coord_width, 24 );
            M_player_y[i]->setValidator( new QDoubleValidator( -39.0, 39.0, 2, M_player_y[i] ) );
            layout->addWidget( M_player_y[i], row, col, Qt::AlignCenter );
            ++col;
        }
    }

    {
        QHBoxLayout * layout = new QHBoxLayout();
        top_vbox->addLayout( layout );

        {
            QPushButton * btn = new QPushButton( tr( "Apply" ) );
            btn->setObjectName( "formation_editor_apply" );
            //btn->setAutoDefault( false );
            connect( btn, SIGNAL( clicked() ),
                     this, SLOT( applyToField() ) );
            layout->addWidget( btn, 0, Qt::AlignLeft );
        }
        layout->addStretch( 1 );
        {
            QPushButton * btn = new QPushButton( tr( "Reset" ) );
            btn->setAutoDefault( false );
            btn->setDefault( false );
            connect( btn, SIGNAL( clicked() ),
                     this, SLOT( resetPanelChanges() ) );
            layout->addWidget( btn, 0, Qt::AlignRight );
        }
        {
            QPushButton * btn = new QPushButton( tr( "Close" ) );
            btn->setAutoDefault( false );
            btn->setDefault( false );
            connect( btn, SIGNAL( clicked() ),
                     this, SLOT( close() ) );
            layout->addWidget( btn, 0, Qt::AlignRight );
        }
    }

    return M_input_panel;
}

/*-------------------------------------------------------------------*/
QWidget *
FormationEditorWindow::createTreeView()
{
    //M_data_list_dialog = new QDialog( this );
    //M_data_list_dialog->setModal( false );
    //M_data_list_dialog->setWindowTitle( tr( "Data List" ) );

    //M_tree_view = new FormationDataView( M_data_list_dialog );
    M_tree_view = new FormationDataView( M_main_data, this );
    M_tree_view->setObjectName( "formation_editor_data_view" );

    connect( M_tree_view, SIGNAL( dataSelected( int ) ),
             this, SLOT( selectData( int ) ) );
    connect( M_tree_view, SIGNAL( indexChangeRequested( int, int ) ),
             this, SLOT( changeDataIndex( int, int ) ) );
    connect( M_tree_view, SIGNAL( deleteRequested( int ) ),
             this, SLOT( deleteData( int ) ) );
    connect( M_tree_view, SIGNAL( ballReplaced( int, double, double ) ),
             this, SLOT( replaceBall( int, double, double ) ) );
    connect( M_tree_view, SIGNAL( playerReplaced( int, int, double, double ) ),
             this, SLOT( replacePlayer( int, int, double, double ) ) );

    // M_data_list_dialog->setFixedWidth( M_tree_view->sizeHint().width() );
    // return M_data_list_dialog;
    return M_tree_view;
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::addToolBarActions()
{
    M_tool_bar->addAction( M_save_act );
    M_tool_bar->addSeparator();

    M_tool_bar->addAction( M_toggle_ball_sync_move_act );
    M_tool_bar->addAction( M_toggle_player_auto_move_act );
    M_tool_bar->addAction( M_toggle_data_auto_select_act );
    M_tool_bar->addSeparator();

    M_tool_bar->addAction( M_toggle_pair_mode_act );

    M_tool_bar->addAction( M_toggle_snap_mode_act );

    M_grid_size_spin_box = new QDoubleSpinBox();
    M_grid_size_spin_box->setValue( 0.5 );
    // the same range as setGridSize() (S16)
    M_grid_size_spin_box->setRange( 0.1, 2.0 );
    M_grid_size_spin_box->setDecimals( 1 );
    M_grid_size_spin_box->setSingleStep( 0.1 );
    connect( M_grid_size_spin_box, SIGNAL( valueChanged( double ) ),
             this, SLOT( setGridSize( double ) ) );

    M_tool_bar->addWidget( M_grid_size_spin_box );

    M_tool_bar->addAction( M_reverse_y_act );
    M_tool_bar->addSeparator();

    //

    //M_tool_bar->addAction( M_fit_model_act );
    //M_tool_bar->addSeparator();

    M_tool_bar->addAction( M_insert_data_act );
    M_tool_bar->addAction( M_add_data_act );
    M_tool_bar->addAction( M_replace_data_act );

    //
    {
        QFrame * dummy_frame = new QFrame();
        QHBoxLayout * layout = new QHBoxLayout();
        layout->addStretch( 1 );
        dummy_frame->setLayout( layout );
        M_tool_bar->addWidget( dummy_frame );
    }

    M_tool_bar->addAction( M_delete_data_act );

    //
    M_index_spin_box = new QSpinBox();
    M_index_spin_box->setObjectName( "formation_editor_index" );
    //M_index_spin_box->setPrefix( tr( "Index: " ) );
    M_index_spin_box->setRange( 0, 0 );
    M_index_spin_box->setWrapping( true );
    M_index_spin_box->setMaximumSize( 80, 24 );
    M_index_spin_box->setEnabled( false );
    connect( M_index_spin_box, SIGNAL( valueChanged( int ) ),
             this, SLOT( slotIndexChanged( int ) ) );
    M_tool_bar->addWidget( M_index_spin_box );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showWarningMessage( const std::string & err )
{
    QMessageBox::warning( this,
                          tr( "Warning" ),
                          QString::fromStdString( err ),
                          QMessageBox::Ok,
                          QMessageBox::NoButton );
}

/*-------------------------------------------------------------------*/
/*!
  enable or disable Undo and Redo, and show the names of the operations in
  their texts (docs/plan/2026-11-28-01_formation-editor-undo.md S10).
  The texts are updated even if the window is hidden (S12). They are
  disabled while the window is hidden, because their keys work in all the
  windows (S15).
*/
void
FormationEditorWindow::updateUndoActions()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    const bool shown = this->isVisible();

    const bool can_undo = ( ptr && ptr->canUndo() );
    M_undo_act->setEnabled( shown && can_undo );
    M_undo_act->setText( can_undo
                         ? tr( "Undo %1" ).arg( QString::fromStdString( ptr->undoName() ) )
                         : tr( "Undo" ) );

    const bool can_redo = ( ptr && ptr->canRedo() );
    M_redo_act->setEnabled( shown && can_redo );
    M_redo_act->setText( can_redo
                         ? tr( "Redo %1" ).arg( QString::fromStdString( ptr->redoName() ) )
                         : tr( "Redo" ) );
}

/*-------------------------------------------------------------------*/
/*!
  update the views after an edit, undo or redo
  (docs/plan/2026-11-28-01_formation-editor-undo.md S12): the data list, the
  range and the value of the index, the panel, Undo and Redo.
  The signals of the index and the list are blocked while they are updated:
  setRange() and the rows removed from the list would select another data,
  and the selection would overwrite the state on the field by the data
  (Player Auto Move).
*/
void
FormationEditorWindow::updateViewsAfterEdit()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();

    if ( ptr
         && ptr->formationData() )
    {
        const QSignalBlocker index_blocker( M_index_spin_box );
        const QSignalBlocker view_blocker( M_tree_view );

        M_tree_view->updateData();

        const int data_count = ptr->formationData()->dataCont().size();
        M_index_spin_box->setRange( 0, data_count );

        const int index = ptr->currentIndex();
        if ( 0 <= index
             && index < data_count )
        {
            M_index_spin_box->setValue( index + 1 );
            M_tree_view->selectData( index );
        }
        else
        {
            M_index_spin_box->setValue( 0 );
            M_tree_view->unselectData();
        }
    }

    updatePanel();
    updateUndoActions();

    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::checkConsistency()
{
   for ( int num = 1; num <= 11; ++num )
    {
        bool ok = false;
        const int paired_number = M_paired_number[num-1]->text().toInt( &ok );
        if ( ! ok ) return false;
        if ( paired_number == num )
        {
            std::cerr << "(FormationEditorWindow) ERROR: number(" << num << ") == paired_number(" << paired_number << ")" << std::endl;
            return false;
        }

        if ( 1 <= paired_number
             && paired_number <= 11 )
        {
            const int n = M_paired_number[paired_number-1]->text().toInt( &ok );
            if ( ! ok ) return false;
            if ( n != num )
            {
                std::cerr << "(FormationEditorWindow) ERROR: number(" << num << ") != paired(" << n << ")" << std::endl;
                return false;
            }

            if ( M_role_side[num-1]->currentText() == ROLE_CENTER )
            {
                std::cerr << "(FormationEditorWindow) ERROR: Center type has a paired number(" << paired_number << ")" << std::endl;
                return false;
            }

            if ( M_role_side[num-1]->currentText() == M_role_side[paired_number-1]->currentText() )
            {
                std::cerr << "(FormationEditorWindow) ERROR: paired players(" << num << "," << paired_number << ") have same side" << std::endl;
                return false;
            }
        }

        if ( M_role_name[num-1]->text().isEmpty() )
        {
            std::cerr << "(FormationEditorWindow) ERROR: empty role name" << std::endl;
            return false;
        }
    }

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::saveChanges()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return true;
    }

    if ( ! ptr->isModified() )
    {
        return true;
    }

    QMessageBox::StandardButton result
        = QMessageBox::question( this,
                                 tr( "Save Notify" ),
                                 tr( "Data is changed.\nSave?" ),
                                 QMessageBox::Yes | QMessageBox::Cancel | QMessageBox::No,
                                 QMessageBox::Yes );
    if ( result == QMessageBox::Cancel )
    {
        return false;
    }

    if ( result == QMessageBox::Yes )
    {
        if ( ptr->isModified() )
        {
            std::cerr << "(FormationEditorWindow::saveChanges)" << std::endl;
            // not saved (e.g. the file dialog of Save As was cancelled):
            // the same as Cancel, so that the changes are not lost (S16)
            if ( ! saveConf() )
            {
                return false;
            }
        }
    }

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::openConfFile( const QString & filepath )
{
    std::cerr << "(FormationEditorWindow::openConfFile) " << filepath.toStdString()
              << std::endl;

    if ( filepath.isEmpty() )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "Empty file path." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    QFileInfo fileinfo( filepath );

    if ( ! fileinfo.exists()
         || ! fileinfo.isReadable() )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "No such file or not readable.\n" ) + filepath,
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    std::shared_ptr< FormationEditData > new_data = std::make_shared< FormationEditData >();

    if ( ! new_data->openConf( filepath.toStdString() ) )
    {
        QMessageBox::warning( this,
                              tr( "Error" ),
                              tr( "Failed to open the file. \n" ) + filepath,
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    if ( ! new_data->formation()
         || ! new_data->formationData() )
    {
        QMessageBox::warning( this,
                              tr( "Error" ),
                              tr( "Failed to create a formation. \n" ) + filepath,
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    M_last_filepath = fileinfo.absoluteFilePath();

    M_main_data.setFormationEditData( new_data );

    // the revision of the contents opened (docs/plan/2026-11-30-00_formation-revision-history.md S7)
    QString status = tr( "Opened %1" ).arg( filepath );
    if ( const std::optional< FormationContents > contents = new_data->savedContents() )
    {
        const FormationRevisionTracker::OpenResult result = M_revision_tracker.open( filepath, *contents );
        if ( result.recorded_ )
        {
            status += tr( ". The contents changed outside the editor were recorded in the history" );
        }
        else if ( ! result.error_.isEmpty() )
        {
            status += tr( ". Could not record the contents in the history: %1" ).arg( result.error_ );
        }
    }
    else
    {
        M_revision_tracker.reset();
    }
    forgetLayers();
    updateRevisionView();

    this->statusBar()->showMessage( status, 5000 );
    M_title_file = fileinfo.fileName();
    updateWindowTitle();

    M_tree_view->clear();

    M_index_spin_box->setEnabled( true );
    M_input_panel->setEnabled( true );
    M_tree_view->setEnabled( true );

    updateViewsAfterEdit();

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::openBackgroundConfFile( const QString & filepath )
{
    std::cerr << "(FormationEditorWindow::openBackgroundConfFile) " << filepath.toStdString()
              << std::endl;

    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "Tried to open a background formation.\nBut no foreground data yet." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    if ( ! ptr->formation() )
    {
        QMessageBox::warning( this,
                              tr( "Error" ),
                              tr( "Tried to open a background formation.\nNo formation for foreground data." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    if ( filepath.isEmpty() )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "Empty file path." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    QFileInfo fileinfo( filepath );

    if ( ! fileinfo.exists()
         || ! fileinfo.isReadable() )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "No such file or not readable.\n" ) + filepath,
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }


    if ( ! ptr->openBackgroundConf( filepath.toStdString() ) )
    {
        QMessageBox::warning( this,
                              tr( "Error" ),
                              tr( "Failed to open a " ) + filepath,
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    // the revision compared is kept over it (D20)
    M_background_file = QFileInfo( filepath ).absoluteFilePath();
    updateLayerDisplay();

    emit editorUpdated();

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::openDataFile( const QString & filepath )
{
   std::cerr << "(FormationEditorWindow::openDataFile) " << filepath.toStdString()
              << std::endl;

    if ( filepath.isEmpty() )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "Empty file path." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();

    if ( ! ptr )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "No formation." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    QFileInfo fileinfo( filepath );

    if ( ! fileinfo.exists()
         || ! fileinfo.isReadable() )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "No such file or not readable.\n" ) + filepath,
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;
    }

    if ( ! ptr->openData( filepath.toStdString() ) )
    {
        QMessageBox::warning( this,
                              tr( "Error" ),
                              tr( "Failed to read the file.\n" ) + filepath,
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return false;

    }

    this->statusBar()->showMessage( tr( "Opened %1" ).arg( filepath ), 2000 );

    // one step "Open Training Data" (S2)
    updateViewsAfterEdit();

    return true;
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::openFilesByOption()
{
    bool result = false;

    if ( ! Options::instance().feditConfFile().empty()
         && openConfFile( QString::fromStdString( Options::instance().feditConfFile() ) ) )
    {
        result = true;
    }

    if ( ! Options::instance().feditDataFile().empty() )
    {
        openDataFile( QString::fromStdString( Options::instance().feditDataFile() ) );
    }

    if ( ! Options::instance().feditBackgroundFile().empty() )
    {
        openBackgroundConfFile( QString::fromStdString( Options::instance().feditBackgroundFile() ) );
    }

    return result;
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showEvent( QShowEvent * event )
{
    QMainWindow::showEvent( event );

    updatePanel();
    M_tree_view->updateData();
    updateUndoActions();

    this->centralWidget()->adjustSize();
    //this->setFixedSize( this->sizeHint() );

    Options::instance().setFeditMode( true );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::hideEvent( QHideEvent * event )
{
    QMainWindow::hideEvent( event );

    // their keys would work in the other windows (S15)
    updateUndoActions();

    Options::instance().setFeditMode( false );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::closeEvent( QCloseEvent * event )
{
    if ( ! saveChanges() )
    {
        event->ignore();
        return;
    }

    Options::instance().setFeditMode( false );
    emit editorUpdated();

    event->accept();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::updatePanel()
{
    if ( ! this->isVisible() )
    {
        return;
    }

    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    rcsc::Formation::ConstPtr f = ptr->formation();
    if ( ! f )
    {
        std::cerr << "(FormationEditorWindow::updatePanel) no formation." << std::endl;
        return;
    }

    updateDataIndex();

    M_method_name->setText( QString::fromStdString( f->methodName() ) );

    // ball
    const rcsc::FormationData::Data & state = ptr->currentState();

    M_ball_x->setText( QString::number( state.ball_.x, 'f', 2 ) );
    M_ball_y->setText( QString::number( state.ball_.y, 'f', 2 ) );

    // player
    Q_ASSERT( state.players_.size() == 11 );
    for ( size_t i = 0; i < 11; ++i )
    {
        int unum = i + 1;
        M_paired_number[i]->setText( QString::number( f->pairedNumber( unum ) ) );

        const rcsc::RoleType role_type = f->roleType( unum );
        M_role_type[i]->setCurrentIndex( static_cast< int >( role_type.type() ) );
        M_role_side[i]->setCurrentIndex( role_type.side() == rcsc::RoleType::Left ? 1
                                         : role_type.side() == rcsc::RoleType::Right ? 2
                                         : 0 );
        M_role_name[i]->setText( QString::fromStdString( f->roleName( unum ) ) );

        M_player_x[i]->setText( QString::number( state.players_[i].x, 'f', 2 ) );
        M_player_y[i]->setText( QString::number( state.players_[i].y, 'f', 2 ) );
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::newFile()
{
    if ( ! saveChanges() )
    {
        // data is changed, but save operation is cancelled.
        return;
    }

    QStringList names;
    // names.push_back( QString::fromStdString( FormationCDT::name() ) );
    names.push_back( QString::fromStdString( rcsc::FormationDT::NAME ) );
    // names.push_back( QString::fromStdString( FormationKNN::name() ) );
    //     names.push_back( QString::fromAscii( FormationBPN::name().c_str() ) );
    //     names.push_back( QString::fromAscii( FormationRBF::name().c_str() ) );
    //     names.push_back( QString::fromAscii( FormationNGNet::name().c_str() ) );

    bool ok = false;
    QString name = QInputDialog::getItem( this,
                                          tr( "Create New Formation" ),
                                          tr( "Choose a model name:" ),
                                          names,
                                          0,
                                          false, // no editable
                                          &ok );
    if ( ! ok )
    {
        return;
    }

    if ( M_main_data.formationEditData() )
    {
        M_main_data.clearFormationEditData();
    }

    M_title_file = tr( "New Formation" );
    updateWindowTitle();

    // create new data

    std::shared_ptr< FormationEditData > new_data = std::make_shared< FormationEditData >();
    new_data->newFormation( name.toStdString() );

    if ( ! new_data->formation()
         || ! new_data->formationData() )
    {
        QMessageBox::critical( this,
                               tr( "Error" ),
                               tr( "Could not create a new formation." ),
                               QMessageBox::Ok,
                               QMessageBox::NoButton );
        std::cerr << "(FormationEditorWindow::newFile) ERROR Failed to initialize formation data"
                  << std::endl;
        return;
    }

    M_main_data.setFormationEditData( new_data );
    M_revision_tracker.reset();
    forgetLayers();
    updateRevisionView();

    this->statusBar()->showMessage( tr( "New Formation" ), 2000 );
    M_title_file = tr( "New Formation" );
    updateWindowTitle();

    M_tree_view->clear();

    M_index_spin_box->setEnabled( true );
    M_input_panel->setEnabled( true );
    M_tree_view->setEnabled( true );

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::clearAll()
{
    if ( ! saveChanges() )
    {
        // data is changed, but save operation is cancelled.
        return;
    }

    M_main_data.clearFormationEditData();
    M_revision_tracker.reset();
    forgetLayers();
    updateRevisionView();

    M_index_spin_box->setRange( 0, 0 );
    M_index_spin_box->setValue( 0 );
    M_tree_view->unselectData();
    M_tree_view->clear();

    M_index_spin_box->setEnabled( false );
    M_input_panel->setEnabled( false );
    M_tree_view->setEnabled( false );

    // no file (S16)
    M_title_file.clear();
    updateWindowTitle();

    updateUndoActions();

    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::openConf()
{
    if ( ! saveChanges() )
    {
        // data changed, but save operation is canceled.
        return;
    }

    QString filter( tr( "Formation file (*.conf);;"
                        "All files (*)" ) );
    QString filepath = QFileDialog::getOpenFileName( this,
                                                     tr( "Open Formation" ),
                                                     M_last_filepath,
                                                     filter );
    if ( filepath.isEmpty() )
    {
        return;
    }

    openConfFile( filepath );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::openBackgroundConf()
{
    QString filter( tr( "Background formation file (*.conf);;"
                        "All files (*)" ) );
    QString filepath = QFileDialog::getOpenFileName( this,
                                                     tr( "Open Background Formation" ),
                                                     tr( "" ),
                                                     filter );
    if ( filepath.isEmpty() )
    {
        return;
    }

    openBackgroundConfFile( filepath );
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::saveConf()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formation() )
    {
        return false;
    }

    if ( ptr->filePath().empty() )
    {
        return saveConfAs();
    }

    QString memo;
    switch ( saveConfTo( QString::fromStdString( ptr->filePath() ), QString(), &memo ) ) {
    case SaveResult::Saved:
        return true;
    case SaveResult::Cancelled:
        return false;
    case SaveResult::Failed:
        break;
    }

    // the file could not be written: Save As, as before (docs/todo.md),
    // with the memo written
    return saveConfAsWithMemo( memo );
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::saveConfAs()
{
    return saveConfAsWithMemo( QString() );
}

/*-------------------------------------------------------------------*/
bool
FormationEditorWindow::saveConfAsWithMemo( const QString & memo_prefill )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formation() )
    {
        return false;
    }

    QString filter( tr( "Formation file (*.conf);;"
                        "All files (*)" ) );
    QString filepath = QFileDialog::getSaveFileName( this,
                                                     tr( "Save Formation" ),
                                                     QString::fromStdString( ptr->filePath() ),
                                                     filter );
    if ( filepath.isEmpty() )
    {
        return false;
    }

    if ( filepath.length() <= 5
         || filepath.right( 5 ) != tr( ".conf" ) )
    {
        filepath += tr( ".conf" );
    }

    switch ( saveConfTo( filepath, memo_prefill, nullptr ) ) {
    case SaveResult::Saved:
        M_title_file = QFileInfo( filepath ).fileName();
        updateWindowTitle();
        return true;
    case SaveResult::Cancelled:
        return false;
    case SaveResult::Failed:
        break;
    }

    QMessageBox::critical( this,
                           tr( "Error" ),
                           tr( "Failed to save the file " ) + filepath,
                           QMessageBox::Ok,
                           QMessageBox::NoButton );
    return false;
}

/*-------------------------------------------------------------------*/
FormationEditorWindow::SaveResult
FormationEditorWindow::saveConfTo( const QString & filepath,
                                   const QString & memo_prefill,
                                   QString * memo_out )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    const std::optional< FormationContents > contents = ( ptr ? ptr->contents() : std::nullopt );
    if ( ! contents )
    {
        return SaveResult::Failed;
    }

    // (1) what the save records: kept in the tracker. nothing is written
    // (docs/plan/2026-11-30-00_formation-revision-history.md S8-S11)
    const FormationRevisionTracker::SavePreview preview
        = M_revision_tracker.decideRevisions( filepath, *contents, ptr->savedContents() );

    // (2) the memo, if a revision is recorded
    QString memo = memo_prefill;
    bool continues = false;
    if ( preview.needs_recording_ )
    {
        FormationMemoDialog dialog( this );
        dialog.setFileName( preview.file_name_ );
        if ( preview.changed_outside_ )
        {
            dialog.setNote( tr( "The file was changed outside the formation editor."
                                " Its contents are kept in the history before they are overwritten." ) );
        }
        else if ( preview.history_is_new_ )
        {
            dialog.setNote( tr( "The history of this file starts in %1" )
                            .arg( QDir::toNativeSeparators( preview.history_dir_ ) ) );
        }
        dialog.setSummary( preview.summary_ );
        dialog.setChange( preview.can_continue_, preview.continue_by_default_,
                          preview.change_summary_, preview.change_memos_ );
        dialog.setMemo( memo_prefill );

        if ( dialog.exec() != QDialog::Accepted )
        {
            return SaveResult::Cancelled;
        }

        memo = dialog.memo();
        continues = dialog.isContinuingChange();
        if ( memo_out )
        {
            *memo_out = memo;
        }
    }

    // (3) before the file is written: the contents on the disk are kept if
    // they are not in the history
    QString error;
    if ( ! M_revision_tracker.recordBeforeSave( &error ) )
    {
        const QMessageBox::StandardButton answer
            = QMessageBox::warning( this,
                                    tr( "Revision History" ),
                                    tr( "Could not keep the contents of the file in the history"
                                        " before overwriting it:\n%1\n\nSave anyway?" ).arg( error ),
                                    QMessageBox::Yes | QMessageBox::No,
                                    QMessageBox::No );
        if ( answer != QMessageBox::Yes )
        {
            return SaveResult::Cancelled;
        }
    }

    if ( ! ptr->saveConfAs( filepath.toStdString() ) )
    {
        // the external revision may have been recorded
        updateRevisionView();
        return SaveResult::Failed;
    }

    // (4) after the file is written: the revision of the save. The formation
    // is saved even if the revision is not recorded
    QString status = tr( "Saved %1" ).arg( filepath );
    error.clear();
    if ( ! M_revision_tracker.recordAfterSave( memo, continues, &error ) )
    {
        QMessageBox::warning( this,
                              tr( "Revision History" ),
                              tr( "Saved the formation, but could not record the revision in the history:\n%1" )
                              .arg( error ) );
    }
    else if ( preview.needs_recording_ )
    {
        status += tr( ". Recorded the revision %1" ).arg( M_revision_tracker.baseId() );
    }
    else
    {
        status += tr( ". The contents are not changed: no revision is recorded" );
    }

    updateRevisionView();

    this->statusBar()->showMessage( status, 5000 );
    return SaveResult::Saved;
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::updateRevisionView()
{
    M_revision_view->setFile( M_revision_tracker.confPath(),
                              M_revision_tracker.baseId() );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::handleRevisionsRemoved( const QStringList & ids )
{
    // the base revision may have been removed (S17)
    M_revision_tracker.forgetRevisions( ids );

    // the revision removed is not compared any more (S16)
    if ( ids.contains( M_compared_revision ) )
    {
        if ( std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData() )
        {
            ptr->clearComparedConf();
        }
        M_compared_revision.clear();
        updateLayerDisplay();
        emit editorUpdated();
    }

    updateRevisionView();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::handleBackupsImported()
{
    // the file may have the contents of a backup imported: its revision
    // becomes the base revision, without recording anything
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    const std::optional< FormationContents > saved = ( ptr ? ptr->savedContents() : std::nullopt );
    if ( saved
         && M_revision_tracker.findBaseRevision( *saved ) )
    {
        updateRevisionView();
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::forgetLayers()
{
    M_background_file.clear();
    M_compared_revision.clear();
    updateLayerDisplay();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::updateLayerDisplay()
{
    M_revision_view->setComparedRevision( M_compared_revision );
    M_close_background_conf_act->setEnabled( ! M_background_file.isEmpty() );

    // the status bar, and the title (D18, D20)
    const QString background = makeBackgroundText();
    M_background_label->setText( background );
    M_background_label->setToolTip( QDir::toNativeSeparators( M_background_file ) );
    M_background_label->setVisible( ! background.isEmpty() );

    const QString compared = makeComparedText();
    M_compared_label->setText( compared );
    M_compared_label->setToolTip( tr( "The revision %1 in the revision history, shown by Compare" )
                                  .arg( M_compared_revision ) );
    M_compared_label->setVisible( ! compared.isEmpty() );

    updateWindowTitle();
}

/*-------------------------------------------------------------------*/
QString
FormationEditorWindow::makeBackgroundText() const
{
    if ( M_background_file.isEmpty() )
    {
        return QString();
    }

    return tr( "Background: %1" ).arg( QFileInfo( M_background_file ).fileName() );
}

/*-------------------------------------------------------------------*/
QString
FormationEditorWindow::makeComparedText() const
{
    if ( M_compared_revision.isEmpty() )
    {
        return QString();
    }

    // the local time of the revision, as in the revision history
    const FormationRevisionStore store( FormationRevisionStore::make_default_root( M_revision_tracker.confPath() ) );
    const std::optional< FormationRevision > rev = store.find( M_compared_revision );
    return tr( "Compared: revision %1" )
        .arg( rev
              ? rev->created_at_.toLocalTime().toString( QStringLiteral( "yyyy-MM-dd HH:mm" ) )
              : M_compared_revision );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::updateWindowTitle()
{
    QString title = tr( "Formation Editor" );
    if ( ! M_title_file.isEmpty() )
    {
        title += tr( " - " ) + M_title_file + tr( " -" );
    }

    QStringList layers;
    for ( const QString & text : { makeBackgroundText(), makeComparedText() } )
    {
        if ( ! text.isEmpty() )
        {
            layers << text;
        }
    }
    if ( ! layers.isEmpty() )
    {
        title += QStringLiteral( " [" ) + layers.join( QStringLiteral( ", " ) ) + QStringLiteral( "]" );
    }

    this->setWindowTitle( title );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::closeBackgroundConf()
{
    if ( std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData() )
    {
        ptr->clearBackgroundConf();
    }

    // the revision compared is kept (D20)
    M_background_file.clear();
    updateLayerDisplay();
    this->statusBar()->showMessage( tr( "Removed the background formation" ), 5000 );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::compareRevision( const QString & id )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formation()
         || M_revision_tracker.confPath().isEmpty() )
    {
        M_revision_view->setComparedRevision( M_compared_revision );
        return;
    }

    if ( id == M_compared_revision )
    {
        // the second click removes it
        ptr->clearComparedConf();
        M_compared_revision.clear();
        updateLayerDisplay();
        this->statusBar()->showMessage( tr( "Removed the formation of the revision %1 compared" ).arg( id ), 5000 );
    }
    else
    {
        // the formation file of the revision over the background, under the
        // formation edited. The background formation is kept (S16, D20)
        const FormationRevisionStore store( FormationRevisionStore::make_default_root( M_revision_tracker.confPath() ) );
        if ( ! ptr->openComparedConf( QFile::encodeName( store.confPath( id ) ).toStdString() ) )
        {
            QMessageBox::warning( this,
                                  tr( "Revision History" ),
                                  tr( "Could not read the formation file of the revision %1." ).arg( id ) );
            M_revision_view->setComparedRevision( M_compared_revision );
            return;
        }

        M_compared_revision = id;
        updateLayerDisplay();
        this->statusBar()->showMessage( tr( "Comparing with the revision %1" ).arg( id ), 5000 );
    }

    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::restoreRevision( const QString & id )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formation()
         || M_revision_tracker.confPath().isEmpty() )
    {
        return;
    }

    // not while a value of the data list is edited, nor while dragging on the
    // field (docs/plan/2026-11-28-01_formation-editor-undo.md S11)
    if ( M_tree_view->isEditing() )
    {
        this->statusBar()->showMessage( tr( "Finish editing the data list to restore a revision." ), 5000 );
        return;
    }
    if ( ptr->isRecording() )
    {
        this->statusBar()->showMessage( tr( "Finish the operation on the field to restore a revision." ), 5000 );
        return;
    }

    const FormationRevisionStore store( FormationRevisionStore::make_default_root( M_revision_tracker.confPath() ) );
    const std::optional< FormationContents > contents = store.readContents( id );
    if ( ! contents )
    {
        QMessageBox::warning( this,
                              tr( "Revision History" ),
                              tr( "Could not read the formation file of the revision %1." ).arg( id ) );
        return;
    }

    const std::optional< FormationContents > current = ptr->contents();
    if ( current
         && current->hasSameContents( *contents ) )
    {
        this->statusBar()->showMessage( tr( "The contents are the same as the revision %1" ).arg( id ), 5000 );
        return;
    }

    // one step of Undo (S15). The file is changed when it is saved
    const std::string error = ptr->restoreContents( *contents, id.toStdString() );
    if ( ! error.empty() )
    {
        QMessageBox::warning( this,
                              tr( "Revision History" ),
                              tr( "Could not restore the revision %1:\n%2" ).arg( id, QString::fromStdString( error ) ) );
        return;
    }

    updateViewsAfterEdit();
    this->statusBar()->showMessage( tr( "Restored the revision %1. Save the formation to change the file" ).arg( id ), 5000 );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::openData()
{
    QString filter( tr( "Formation data file (*.dat);;"
                        "All files (*)" ) );
    QString filepath = QFileDialog::getOpenFileName( this,
                                                     tr( "Open Training Data" ),
                                                     tr( "" ),
                                                     filter );
    if ( filepath.isEmpty() )
    {
        return;
    }

    openDataFile( filepath );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::saveDataAs()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    QString filter( tr( "Formation data file (*.dat);;"
                        "All files (*)" ) );
    QString filepath = QFileDialog::getSaveFileName( this,
                                                     tr( "Save Training Data" ),
                                                     tr( "" ),
                                                     filter );

    if ( filepath.isEmpty() )
    {
        return;
    }

    if ( filepath.length() <= 4
         || filepath.right( 4 ) != tr( ".dat" ) )
    {
        filepath += tr( ".dat" );
    }

    if ( ptr->saveDataAs( filepath.toStdString() ) )
    {
        this->statusBar()->showMessage( tr( "Saved %1" ).arg( filepath ), 2000 );
    }
    else
    {
        QMessageBox::critical( this,
                               tr( "Error" ),
                               tr( "Failed to save the file " ) + filepath,
                               QMessageBox::Ok,
                               QMessageBox::NoButton );
    }
}

/*-------------------------------------------------------------------*/
// void
// FormationEditorWindow::setPlayerAutoMove( bool onoff )
// {
//     Options::instance().setFeditPlayerAutoMove( onoff );
// }

/*-------------------------------------------------------------------*/
// void
// FormationEditorWindow::setDataAutoSelect( bool on )
// {
//     Options::instance().setDataAutoSelect( on );
// }

/*-------------------------------------------------------------------*/
// void
// FormationEditorWindow::setPairMode( bool on )
// {
//     Options::instance().setPairMode( on );
// }

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::undo()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    // not while a value of the data list is edited: the editor would write
    // its old value later (docs/plan/2026-11-28-01_formation-editor-undo.md S11)
    if ( M_tree_view->isEditing() )
    {
        this->statusBar()->showMessage( tr( "Finish editing the data list to undo." ), 2000 );
        return;
    }

    // not while dragging on the field (S11)
    if ( ptr->isRecording() )
    {
        this->statusBar()->showMessage( tr( "Finish the operation on the field to undo." ), 2000 );
        return;
    }

    const QString name = QString::fromStdString( ptr->undoName() );
    if ( ! ptr->undo() )
    {
        return;
    }

    this->statusBar()->showMessage( tr( "Undo %1" ).arg( name ), 2000 );
    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::redo()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr )
    {
        return;
    }

    if ( M_tree_view->isEditing() )
    {
        this->statusBar()->showMessage( tr( "Finish editing the data list to redo." ), 2000 );
        return;
    }

    if ( ptr->isRecording() )
    {
        this->statusBar()->showMessage( tr( "Finish the operation on the field to redo." ), 2000 );
        return;
    }

    const QString name = QString::fromStdString( ptr->redoName() );
    if ( ! ptr->redo() )
    {
        return;
    }

    this->statusBar()->showMessage( tr( "Redo %1" ).arg( name ), 2000 );
    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::setGridSize( double value )
{
    Options::instance().setFeditGridSize( std::min( std::max( 0.1, value ), 2.0 ) );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::addData()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    std::cerr << "(FormationEditorWindow::addData)" << std::endl;

    const std::string err = ptr->addData();
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::insertData()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    int index = M_index_spin_box->value() - 1;
    if ( index == -1 ) index = 0;

    std::cerr << "(FormationEditorWindow::insertData) at " << index << std::endl;

    const std::string err  = ptr->insertData( index );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::replaceCurrentData()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    const int index = M_index_spin_box->value() - 1;

    std::cerr << "(FormationEditorWindow::replaceCurrentData) index=" << index << std::endl;

    const std::string err = ptr->replaceData( index );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::deleteCurrentData()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    const int index = ptr->currentIndex();
    if ( index < 0 )
    {
        QMessageBox::warning( this,
                              tr( "Warning" ),
                              tr( "No selected data." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return;
    }

    std::cerr << "(FormationEditorWindow::deleteCurrentData) index=" << index << std::endl;

    const std::string err = ptr->deleteData( index );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::changeDataIndex( int old_shown_index,
                                        int new_shown_index )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    std::cerr << "(FormaitonEditorWindow::changeDataIndex)"
              << " old=" << old_shown_index
              << " new=" << new_shown_index << std::endl;

    std::string err = ptr->changeDataIndex( old_shown_index - 1,
                                            new_shown_index - 1 );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::reverseY()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    std::cerr << "(FormationEditorWindow::reverseY)" << std::endl;

    // one step "ReverseY" (S14)
    ptr->reverseY();
    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::fitModel()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    std::cerr << "(FormationEditorWindow::fitModel)" << std::endl;

    // not recorded: the contents are not changed (S8)
    ptr->fitModel();

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::deleteData( int index )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    std::cerr << "(MainWindow::deleteData) index=" << index << std::endl;

    const std::string err = ptr->deleteData( index );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::replaceBall( int index,
                                    double x,
                                    double y )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    std::cerr << "(FormationEditorWindow::replaceBall) index=" << index
              << " (" << x << " , " << y << ")" << std::endl;

    const std::string err  = ptr->replaceBall( index, x, y );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::replacePlayer( int index,
                                      int unum,
                                      double x,
                                      double y )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    std::cerr << "(FormationEditorWindow::replacePlayer) index=" << index
              << " unum=" << unum
              << " (" << x << " , " << y << ")" << std::endl;

    const std::string err = ptr->replacePlayer( index, unum, x, y );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showIndex( bool onoff )
{
    Options::instance().setFeditShowIndex( onoff );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showFreeKickCircle( bool onoff )
{
    Options::instance().setFeditShowFreeKickCircle( onoff );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showTriangulation( bool onoff )
{
    Options::instance().setFeditShowTriangulation( onoff );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showCircumcircle( bool onoff )
{
    Options::instance().setFeditShowCircumcircle( onoff );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showShootLines( bool onoff )
{
    Options::instance().setFeditShowShootLines( onoff );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showGoalieMovableArea( bool onoff )
{
    Options::instance().setFeditShowGoalieMovableArea( onoff );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::showBackgroundData( bool onoff )
{
    Options::instance().setFeditShowBackgroundData( onoff );
    emit editorUpdated();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::validateBallCoordinate()
{
    QLineEdit * editor = qobject_cast< QLineEdit * >( sender() );
    bool ok = false;
    double value = editor->text().toDouble( &ok );
    if ( ok )
    {
        if ( value != 0.0
             && std::fabs( value ) < 0.5 )
        {
            value = rint( value * 2.0 ) * 0.5;
            editor->setText( QString::number( value, 'f', 2 ) );
        }
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::applyToField()
{
    if ( ! checkConsistency() )
    {
        QMessageBox::warning( this,
                              tr( "Error" ),
                              tr( "Inconsistency detected." ),
                              QMessageBox::Ok,
                              QMessageBox::NoButton );
        return;
    }

    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();

    if ( ! ptr
         || ! ptr->formation() )
    {
        std::cerr << "(FormationEditorWindow::applyToField) no data" << std::endl;
        return;
    }

    // The roles and the positions are set at once as one step "Apply", and
    // the pairs are set by Formation::setPositionPairs(), so that pairs can
    // be exchanged (docs/plan/2026-11-28-01_formation-editor-undo.md S5, S8).
    // The positions are kept if the values are not numbers.
    const rcsc::FormationData::Data & state = ptr->currentState();

    std::array< std::string, 11 > role_names;
    std::array< rcsc::RoleType, 11 > role_types;
    std::array< int, 11 > position_pairs;
    rcsc::Vector2D ball = state.ball_;
    std::vector< rcsc::Vector2D > players = state.players_;

    {
        bool ok_x = false;
        bool ok_y = false;
        const double x = M_ball_x->text().toDouble( &ok_x );
        const double y = M_ball_y->text().toDouble( &ok_y );
        if ( ok_x && ok_y )
        {
            ball.assign( x, y );
        }
    }

    for ( int i = 0; i < 11; ++i )
    {
        // checked by checkConsistency()
        position_pairs[i] = M_paired_number[i]->text().toInt();
        role_names[i] = M_role_name[i]->text().toStdString();

        const int side_index = M_role_side[i]->currentIndex();
        role_types[i] = rcsc::RoleType( static_cast< rcsc::RoleType::Type >( M_role_type[i]->currentIndex() ),
                                        side_index == 1 ? rcsc::RoleType::Left
                                        : side_index == 2 ? rcsc::RoleType::Right
                                        : rcsc::RoleType::Center );

        bool ok_x = false;
        bool ok_y = false;
        const double x = M_player_x[i]->text().toDouble( &ok_x );
        const double y = M_player_y[i]->text().toDouble( &ok_y );
        if ( ok_x && ok_y
             && static_cast< size_t >( i ) < players.size() )
        {
            players[i].assign( x, y );
        }
    }

    const std::string err = ptr->applyRolesAndPositions( role_names,
                                                         role_types,
                                                         position_pairs,
                                                         ball,
                                                         players );
    if ( ! err.empty() )
    {
        showWarningMessage( err );
        return;
    }

    updateViewsAfterEdit();
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::resetPanelChanges()
{
    updatePanel();
}

/*-------------------------------------------------------------------*/
// void
// FormationEditorWindow::editMenuAboutToShow()
// {
// }

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::selectData( int index )
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();
    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    if ( ptr->currentIndex() != index
         && ptr->setCurrentIndex( index ) )
    {
        updateDataIndex();
        updatePanel();
        emit editorUpdated();
    }
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::slotIndexChanged( int value )
{
    selectData( value - 1 );
}

/*-------------------------------------------------------------------*/
void
FormationEditorWindow::updateDataIndex()
{
    std::shared_ptr< FormationEditData > ptr = M_main_data.formationEditData();

    if ( ! ptr
         || ! ptr->formationData() )
    {
        return;
    }

    const int index = ptr->currentIndex();

    if ( 0 <= index )
    {
        M_index_spin_box->setValue( index + 1 );
        M_tree_view->selectData( index );
    }
    else
    {
        M_index_spin_box->setValue( 0 );
        M_tree_view->unselectData();
    }
}
