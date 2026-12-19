// -*-c++-*-

/*!
  \file formation_editor_window.h
  \brief formation editor window class Header File.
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

#ifndef SOCCERWINDOW2_FORMATION_EDITOR_WINDOW_H
#define SOCCERWINDOW2_FORMATION_EDITOR_WINDOW_H

#include "formation_revision_tracker.h"

#include <QMainWindow>

#include <memory>

class QComboBox;
class QDockWidget;
class QDoubleSpinBox;
class QFrame;
class QLabel;
class QLineEdit;
class QSpinBox;
class QSplitter;
class QWidget;

class FormationDataView;
class FormationRevisionView;
class MainData;

class FormationEditorWindow
    : public QMainWindow {

    Q_OBJECT

private:

    static const QString ROLE_CENTER;
    static const QString ROLE_LEFT;
    static const QString ROLE_RIGHT;

    MainData & M_main_data;

    QToolBar * M_tool_bar;

    QDoubleSpinBox * M_grid_size_spin_box;
    QSpinBox * M_index_spin_box;

    QFrame * M_input_panel;
    //QDialog * M_data_list_dialog;
    FormationDataView * M_tree_view;

    QLineEdit * M_method_name; //! formation method type

    QLineEdit * M_ball_x;
    QLineEdit * M_ball_y;

    QLineEdit * M_paired_number[11];
    QComboBox * M_role_type[11];
    QComboBox * M_role_side[11];
    QLineEdit * M_role_name[11];

    QLineEdit * M_player_x[11];
    QLineEdit * M_player_y[11];

    //
    // actions
    //

    // file
    QAction * M_new_file_act;
    QAction * M_clear_act;
    QAction * M_open_conf_act;
    QAction * M_open_background_conf_act;
    QAction * M_close_background_conf_act; //!< remove the background formation (D19)
    QAction * M_open_data_act;
    QAction * M_save_act;
    QAction * M_save_as_act;
    QAction * M_save_data_as_act;

    // edit
    QAction * M_undo_act;
    QAction * M_redo_act;

    QAction * M_toggle_ball_sync_move_act;
    QAction * M_toggle_player_auto_move_act;
    QAction * M_toggle_data_auto_select_act;
    QAction * M_toggle_pair_mode_act;
    QAction * M_toggle_snap_mode_act;

    QAction * M_add_data_act;
    QAction * M_insert_data_act;
    QAction * M_replace_data_act;
    QAction * M_delete_data_act;
    QAction * M_reverse_y_act;
    QAction * M_fit_model_act;

    // view
    QAction * M_show_tool_bar_act;
    //QAction * M_show_data_list_act;
    QAction * M_show_revision_history_act; //!< the action of the revision history dock

    QAction * M_show_background_data_act;
    QAction * M_show_index_act;
    QAction * M_show_free_kick_circle_act;
    QAction * M_show_triangulation_act;
    QAction * M_show_circumcircle_act;
    QAction * M_show_shoot_lines_act;
    QAction * M_show_goalie_movable_area_act;

    //
    QString M_last_filepath;

    //! the revision of the file opened, and the revisions to record at the saves
    //! (docs/plan/2026-11-30-00_formation-revision-history.md S11)
    FormationRevisionTracker M_revision_tracker;

    //! the dock of the revision history, hidden at first (S14, D15)
    QDockWidget * M_revision_dock;
    FormationRevisionView * M_revision_view;

    //
    // the formations drawn behind the formation edited (D20): the background
    // formation opened by Open background formation (or --fedit-background-file),
    // and the revision compared by Compare (S16) over it. They are shown in
    // the status bar and the title, and the revision compared in the revision
    // history (D18)
    //
    QString M_background_file; //!< the file opened as the background formation, or empty
    QString M_compared_revision; //!< the revision compared, or empty
    QLabel * M_background_label; //!< the background formation, in the status bar
    QLabel * M_compared_label; //!< the revision compared, in the status bar

    //! the file name in the title, "New Formation", or empty
    QString M_title_file;

    //! the result of saveConfTo()
    enum class SaveResult {
        Saved, //!< saved
        Cancelled, //!< cancelled by the user (the memo dialog)
        Failed, //!< the file could not be written
    };

public:

    FormationEditorWindow() = delete;
    FormationEditorWindow( const FormationEditorWindow & ) = delete;
    FormationEditorWindow & operator=( const FormationEditorWindow & ) = delete;

    FormationEditorWindow( MainData & main_data,
                           QWidget * parent );
    ~FormationEditorWindow();

private:

    void readSettings();
    void saveSettings();

    void createActions();
    void createActionsFile();
    void createActionsEdit();
    void createActionsView();

    void createMenus();
    void createMenuFile();
    void createMenuEdit();
    void createMenuOptions();
    void createMenuView();

    void createWidgets();
    QWidget * createInputPanel();
    QWidget * createTreeView();

    void addToolBarActions();

    void showWarningMessage( const std::string & err );

    void updateViewsAfterEdit();

    bool checkConsistency();

public:
    bool saveChanges();

private:
    /*!
      \brief save the formation to a file and record the revision: the memo
      dialog, the external revision of the contents on the disk, the save,
      and the revision of the save (S11)
      \param filepath the file to save
      \param memo_prefill the memo shown at first in the memo dialog
      \param memo the memo written, if not null (kept for Save As when the
      file could not be written)
      \return the result
    */
    SaveResult saveConfTo( const QString & filepath,
                           const QString & memo_prefill,
                           QString * memo );

    //! Save As with the memo shown at first in the memo dialog
    bool saveConfAsWithMemo( const QString & memo_prefill );

    bool openConfFile( const QString & filepath );
    bool openBackgroundConfFile( const QString & filepath );

    //! show the history of the file and the base revision of the tracker
    void updateRevisionView();

    //! forget the background formation and the revision compared: the edit data was made again
    void forgetLayers();

    /*!
      \brief show the background formation and the revision compared in the
      status bar, the title, and the revision history (D18, D20)
    */
    void updateLayerDisplay();

    //! the text of the background formation, e.g. "Background: other.conf", or empty
    QString makeBackgroundText() const;

    //! the text of the revision compared, e.g. "Compared: revision 2026-11-28 10:45", or empty
    QString makeComparedText() const;

    //! the title with the file and the background formation
    void updateWindowTitle();
    bool openDataFile( const QString & filepath );

public:
    bool openFilesByOption();

protected:
    void showEvent( QShowEvent * event ) override;
    void hideEvent( QHideEvent * event ) override;
    void closeEvent( QCloseEvent * event ) override;

public slots:
    void updatePanel();
    void updateUndoActions();

private slots:

    // file
    void newFile();
    void clearAll();
    void openConf();
    void openBackgroundConf();
    //! remove the background formation (D19)
    void closeBackgroundConf();
    //! \return true if the formation is saved (S16)
    bool saveConf();
    //! \return true if the formation is saved, false if failed or cancelled (S16)
    bool saveConfAs();
    void openData();
    void saveDataAs();

    //! forget the revisions deleted in the revision history (S17)
    void handleRevisionsRemoved( const QStringList & ids );

    //! show the formation of a revision to compare, or remove it if it is shown (S16, D20)
    void compareRevision( const QString & id );

    //! restore the contents of a revision as one step (S15)
    void restoreRevision( const QString & id );

    //! find the base revision among the old backups imported (S19)
    void handleBackupsImported();

    // edit
    void undo();
    void redo();

    // void setPlayerAutoMove( bool onoff );
    // void setDataAutoSelect( bool on );
    // void setPairMode( bool on );

    void setGridSize( double value );

    void addData();
    void insertData();
    void replaceCurrentData();
    void deleteCurrentData();
    void changeDataIndex( int old_visual_index,
                          int new_visual_index );
    void reverseY();
    void fitModel();

    void deleteData( int index );
    void replaceBall( int index,
                      double x,
                      double y );
    void replacePlayer( int index,
                        int unum,
                        double x,
                        double y );


    // view
    void showIndex( bool on );
    void showFreeKickCircle( bool on );
    void showTriangulation( bool on );
    void showCircumcircle( bool on );
    void showShootLines( bool on );
    void showGoalieMovableArea( bool on );
    void showBackgroundData( bool on );

    //
    //

    void validateBallCoordinate();
    void applyToField();
    void resetPanelChanges();

    //void editMenuAboutToShow();


    void selectData( int index );
    void slotIndexChanged( int value );

    void updateDataIndex();


signals:
    void editorUpdated();

};

#endif
